// ============================================================================
// scmap_inspector.cpp — Inspector panel for scmap node/zone properties
// ============================================================================

#include "scmap_inspector.h"
#include <QDoubleSpinBox>
#include <cmath>
#include <QGroupBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QMessageBox>

ScmapInspector::ScmapInspector(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Scroll area
    m_scroll = new QScrollArea;
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_content = new QWidget;
    m_content_layout = new QVBoxLayout(m_content);
    m_content_layout->setContentsMargins(10, 10, 10, 10);
    m_content_layout->setSpacing(10);

    // Empty label
    m_empty_label = new QLabel("Select a level node or zone to view and edit properties.");
    m_empty_label->setAlignment(Qt::AlignCenter);
    m_content_layout->addWidget(m_empty_label);

    // ── Node group ──────────────────────────────────────────────────────────
    m_node_group = new QGroupBox("Level");
    m_node_group->setVisible(false);
    auto* node_form = new QFormLayout(m_node_group);
    node_form->setSpacing(8);
    node_form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_level_name = new QLineEdit;
    m_title_edit = new QLineEdit;
    m_zone_combo = new QComboBox;
    m_type_combo = new QComboBox;
    m_type_combo->addItems({"0 — Default Level", "1 — Town / Village", "2 — Waypoint Portal", "3 — Boss Encounter"});
    m_treasures  = new QSpinBox; m_treasures->setRange(0, 9999);
    m_xp_level   = new QSpinBox; m_xp_level->setRange(-1, 9999); m_xp_level->setSpecialValueText("(unset)");
    m_music_edit = new QLineEdit;
    m_has_portal = new QCheckBox("Has travel portal");
    m_hidden     = new QCheckBox("Interior (shares parent’s hex)");
    m_ignore_stats = new QCheckBox("Ignore in statistics");

    node_form->addRow("Level Name:", m_level_name);
    node_form->addRow("Display Title:", m_title_edit);
    node_form->addRow("Zone:",       m_zone_combo);
    node_form->addRow("Node Type:",  m_type_combo);
    node_form->addRow("Treasures:",  m_treasures);
    node_form->addRow("XP Level:",   m_xp_level);
    node_form->addRow("Music Track:", m_music_edit);
    node_form->addRow("",           m_has_portal);
    node_form->addRow("",           m_hidden);
    node_form->addRow("",           m_ignore_stats);

#if defined(RUBY_NATIVE_SCMAP)
    m_placement = new QLabel;
    m_placement->setWordWrap(true);
    node_form->addRow(tr("Placement"), m_placement);
    m_coordinates = new QWidget;
    auto* coordinates = new QVBoxLayout(m_coordinates);
    coordinates->setContentsMargins(0, 0, 0, 0);
    m_use_coordinates = new QCheckBox(tr("Author a position"));
    coordinates->addWidget(m_use_coordinates);
    auto* axes = new QHBoxLayout;
    m_position_x = new QDoubleSpinBox;
    m_position_y = new QDoubleSpinBox;
    m_position_x->setPrefix(QStringLiteral("X "));
    m_position_y->setPrefix(QStringLiteral("Y "));
    for (auto* axis : {m_position_x, m_position_y}) {
        axis->setRange(-1e7, 1e7);
        axis->setDecimals(2);
        axis->setKeyboardTracking(false);
        axes->addWidget(axis);
        connect(axis, &QDoubleSpinBox::valueChanged, this, &ScmapInspector::apply_node_changes);
        connect(m_use_coordinates, &QCheckBox::toggled, axis, &QDoubleSpinBox::setEnabled);
    }
    coordinates->addLayout(axes);
    node_form->addRow(m_coordinates);
    connect(m_use_coordinates, &QCheckBox::toggled, this, &ScmapInspector::apply_node_changes);
#endif

    m_treasures_summary = new QLabel;
    m_treasures_summary->setWordWrap(true);
    m_treasures_summary->setVisible(false);
    node_form->addRow("In-Game:",   m_treasures_summary);

    m_parent_widget = new QWidget;
    auto* parent_l = new QHBoxLayout(m_parent_widget);
    parent_l->setContentsMargins(0, 0, 0, 0);
    parent_l->setSpacing(6);
    m_parent_info = new QLabel(m_parent_widget);
    m_jump_parent_btn = new QPushButton("↗ Jump to Parent", m_parent_widget);
    parent_l->addWidget(m_parent_info);
    parent_l->addWidget(m_jump_parent_btn);
    parent_l->addStretch();
    m_parent_widget->setVisible(false);
    node_form->addRow("Parent:",    m_parent_widget);

    m_delete_node = new QPushButton("Delete Level");
    node_form->addRow("", m_delete_node);
    m_content_layout->addWidget(m_node_group);

    // ── Sub-rooms group ─────────────────────────────────────────────────────
    m_subrooms_group = new QGroupBox("Interiors");
    m_subrooms_group->setVisible(false);
    auto* srg_layout = new QVBoxLayout(m_subrooms_group);
    srg_layout->setSpacing(6);

    m_subrooms_layout = new QVBoxLayout;
    m_subrooms_layout->setSpacing(4);
    srg_layout->addLayout(m_subrooms_layout);

    m_add_subroom_btn = new QPushButton("Add Interior…");
    connect(m_add_subroom_btn, &QPushButton::clicked, this, [this]() {
        if (!m_current_node.isEmpty()) emit addInteriorRequested(m_current_node);
    });
    srg_layout->addWidget(m_add_subroom_btn);
    m_content_layout->addWidget(m_subrooms_group);

    // ── Portals group ───────────────────────────────────────────────────────
    m_portals_group = new QGroupBox("Links");
    m_portals_group->setVisible(false);
    auto* pg_layout = new QVBoxLayout(m_portals_group);
    pg_layout->setSpacing(8);

    m_portals_layout = new QVBoxLayout;
    m_portals_layout->setSpacing(8);
    pg_layout->addLayout(m_portals_layout);

    m_add_portal_btn = new QPushButton("Add Link…");
    pg_layout->addWidget(m_add_portal_btn);
    m_content_layout->addWidget(m_portals_group);

    // ── Zone group ──────────────────────────────────────────────────────────
    m_zone_group = new QGroupBox("Zone");
    m_zone_group->setVisible(false);
    auto* zone_form = new QFormLayout(m_zone_group);
    zone_form->setSpacing(8);
    zone_form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_zone_name  = new QLineEdit;
    m_zone_title = new QLineEdit;
    m_zone_xp    = new QSpinBox; m_zone_xp->setRange(-1, 9999); m_zone_xp->setSpecialValueText("(unset)");
    m_zone_music = new QLineEdit;

    zone_form->addRow("Zone Identifier:", m_zone_name);
    zone_form->addRow("Zone Title:",      m_zone_title);
    zone_form->addRow("XP Level:",        m_zone_xp);
    zone_form->addRow("Music Track:",     m_zone_music);

    m_delete_zone = new QPushButton("Delete Zone");
    zone_form->addRow("", m_delete_zone);
    m_content_layout->addWidget(m_zone_group);
    m_content_layout->addStretch();

    m_scroll->setWidget(m_content);
    root->addWidget(m_scroll, 1);

    // Connect signals
    connect(m_level_name,  &QLineEdit::editingFinished, this, &ScmapInspector::apply_node_changes);
    connect(m_title_edit,  &QLineEdit::editingFinished, this, &ScmapInspector::apply_node_changes);
    connect(m_music_edit,  &QLineEdit::editingFinished, this, &ScmapInspector::apply_node_changes);
    connect(m_zone_combo,  QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ScmapInspector::apply_node_changes);
    connect(m_type_combo,  QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ScmapInspector::apply_node_changes);
    connect(m_treasures,   QOverload<int>::of(&QSpinBox::valueChanged), this, &ScmapInspector::apply_node_changes);
    connect(m_xp_level,    QOverload<int>::of(&QSpinBox::valueChanged), this, &ScmapInspector::apply_node_changes);
    connect(m_has_portal,  &QCheckBox::toggled, this, &ScmapInspector::apply_node_changes);
    connect(m_hidden,      &QCheckBox::toggled, this, &ScmapInspector::apply_node_changes);
    connect(m_ignore_stats,&QCheckBox::toggled, this, &ScmapInspector::apply_node_changes);
    connect(m_delete_node, &QPushButton::clicked, this, &ScmapInspector::on_delete_node);
    connect(m_add_portal_btn, &QPushButton::clicked, this, &ScmapInspector::add_portal);

    connect(m_zone_name,  &QLineEdit::editingFinished, this, &ScmapInspector::apply_zone_changes);
    connect(m_zone_title, &QLineEdit::editingFinished, this, &ScmapInspector::apply_zone_changes);
    connect(m_zone_xp,    QOverload<int>::of(&QSpinBox::valueChanged), this, &ScmapInspector::apply_zone_changes);
    connect(m_zone_music, &QLineEdit::editingFinished, this, &ScmapInspector::apply_zone_changes);
    connect(m_delete_zone, &QPushButton::clicked, this, &ScmapInspector::on_delete_zone);
}

void ScmapInspector::set_map(scmap::ScMap* map) {
    m_map = map;
    clear();
}

void ScmapInspector::clear() {
    m_current_node.clear();
    m_current_zone.clear();
    m_node_group->setVisible(false);
    m_portals_group->setVisible(false);
    m_subrooms_group->setVisible(false);
    m_zone_group->setVisible(false);
    m_empty_label->setVisible(true);
}

void ScmapInspector::set_move_mode(bool enabled) {
    m_move_mode = enabled;
    m_node_group->setEnabled(!enabled);
    m_subrooms_group->setEnabled(!enabled);
    m_portals_group->setEnabled(!enabled);
    m_zone_group->setEnabled(!enabled);
}

scmap::Node* ScmapInspector::find_node(const QString& name) const {
    if (!m_map) return nullptr;
    std::string s = name.toStdString();
    for (auto& z : m_map->zones)
        for (auto& n : z.nodes)
            if (n.level_name == s) return &n;
    return nullptr;
}

scmap::Zone* ScmapInspector::find_zone(const QString& name) const {
    if (!m_map) return nullptr;
    std::string s = name.toStdString();
    for (auto& z : m_map->zones)
        if (z.name == s) return &z;
    return nullptr;
}

scmap::Zone* ScmapInspector::node_zone(const QString& name) const {
    if (!m_map) return nullptr;
    std::string s = name.toStdString();
    for (auto& z : m_map->zones)
        for (auto& n : z.nodes)
            if (n.level_name == s) return &z;
    return nullptr;
}

void ScmapInspector::rebuild_zone_combo() {
    m_zone_combo->clear();
    if (!m_map) return;
    for (const auto& z : m_map->zones)
        m_zone_combo->addItem(QString::fromStdString(z.name));
}

void ScmapInspector::show_node(const QString& level_name) {
    m_current_node = level_name;
    m_current_zone.clear();
    m_updating = true;

    scmap::Node* n = find_node(level_name);
    if (!n) { clear(); return; }

    m_empty_label->setVisible(false);
    m_zone_group->setVisible(false);
    m_node_group->setVisible(true);
    m_portals_group->setVisible(true);

    rebuild_zone_combo();

    m_level_name->setText(QString::fromStdString(n->level_name));
    m_title_edit->setText(QString::fromStdString(n->title));
    m_music_edit->setText(QString::fromStdString(n->music));
    m_treasures->setValue(n->num_treasures);
    m_xp_level->setValue(n->has_experience_level ? n->experience_level : -1);
    m_type_combo->setCurrentIndex(qBound(0, n->type, 3));
    m_has_portal->setChecked(n->has_portal);
    m_hidden->setChecked(n->hidden);
    m_ignore_stats->setChecked(n->ignore_in_statistics);

    // Set zone combo
    scmap::Zone* z = node_zone(level_name);
    if (z) {
        QString zn = QString::fromStdString(z->name);
        m_zone_combo->setCurrentText(zn);
    }

    // Find attached hidden sub-rooms & parent info
    std::vector<std::pair<std::string, int>> subrooms;
    int extra_treasures = 0;
    std::string my_parent;

#if defined(RUBY_NATIVE_SCMAP)
    const auto preview = Caver::MapEditor::BuildPreview(*m_map);
    std::size_t index = 0;
    for (const auto& zone : m_map->zones) {
        for (const auto& node : zone.nodes) {
            const auto& place = preview.nodes[index++];
            if (&node == n) {
                my_parent = place.parent;
                if (!place.reached)
                    m_placement->setText(tr("No positioning path from the first level"));
                else if (!place.parent.empty())
                    m_placement->setText(tr("Shares the hex of %1").arg(QString::fromStdString(place.parent)));
                else if (!place.positionedFrom.empty())
                    m_placement->setText(tr("Linked from %1").arg(QString::fromStdString(place.positionedFrom)));
                else
                    m_placement->setText(tr("First level · map origin"));
                m_coordinates->setVisible(!place.reached);
                m_use_coordinates->setChecked(n->has_position);
                m_position_x->setValue(std::isfinite(n->position_x) ? n->position_x : 0);
                m_position_y->setValue(std::isfinite(n->position_y) ? n->position_y : 0);
                m_position_x->setEnabled(n->has_position);
                m_position_y->setEnabled(n->has_position);
            }
            if (!n->hidden && place.parent == n->level_name) {
                subrooms.push_back({node.level_name, node.num_treasures});
                extra_treasures += node.num_treasures;
            }
        }
    }
#else
    if (m_map) {
        if (n->hidden) {
            for (const auto& az : m_map->zones) {
                for (const auto& an : az.nodes) {
                    if (an.hidden) continue;
                    for (const auto& ap : an.portals) {
                        if (ap.destination_name == n->level_name) {
                            my_parent = an.level_name;
                            break;
                        }
                    }
                    if (!my_parent.empty()) break;
                }
                if (!my_parent.empty()) break;
            }
        } else {
            for (const auto& az : m_map->zones) {
                for (const auto& an : az.nodes) {
                    if (!an.hidden) continue;
                    for (const auto& ap : an.portals) {
                        if (ap.destination_name == n->level_name) {
                            subrooms.push_back({an.level_name, an.num_treasures});
                            extra_treasures += an.num_treasures;
                            break;
                        }
                    }
                }
            }
        }
    }

    #endif

    if (!subrooms.empty()) {
        m_treasures_summary->setText(tr("%1 total · %2 here · %3 across %4 interiors")
                                     .arg(n->num_treasures + extra_treasures)
                                     .arg(n->num_treasures)
                                     .arg(extra_treasures)
                                     .arg(subrooms.size()));
        m_treasures_summary->setVisible(true);

        while (QLayoutItem* item = m_subrooms_layout->takeAt(0)) {
            if (item->widget()) item->widget()->deleteLater();
            delete item;
        }

        for (const auto& sr : subrooms) {
            QString sr_name = QString::fromStdString(sr.first);
            auto* sr_btn = new QPushButton(tr("%1 · %2 treasures").arg(sr_name).arg(sr.second));
            connect(sr_btn, &QPushButton::clicked, this, [this, sr_name]() {
                show_node(sr_name);
                emit nodeSelected(sr_name);
            });
            m_subrooms_layout->addWidget(sr_btn);
        }
        m_subrooms_group->setVisible(true);
    } else {
        m_treasures_summary->setVisible(false);
        m_subrooms_group->setVisible(!n->hidden);
        while (QLayoutItem* item = m_subrooms_layout->takeAt(0)) {
            if (item->widget()) item->widget()->deleteLater();
            delete item;
        }
    }

    if (n->hidden && !my_parent.empty()) {
        QString p_name = QString::fromStdString(my_parent);
        m_parent_info->setText(QString("Shares hex with: <b>%1</b>").arg(p_name));
        m_jump_parent_btn->disconnect();
        connect(m_jump_parent_btn, &QPushButton::clicked, this, [this, p_name]() {
            show_node(p_name);
            emit nodeSelected(p_name);
        });
        m_parent_widget->setVisible(true);
        m_subrooms_group->setVisible(false);
    } else {
        m_parent_widget->setVisible(false);
    }

    rebuild_portal_list();
    m_updating = false;
}

void ScmapInspector::show_zone(const QString& zone_name) {
    m_current_zone = zone_name;
    m_current_node.clear();
    m_updating = true;

    scmap::Zone* z = find_zone(zone_name);
    if (!z) { clear(); return; }

    m_empty_label->setVisible(false);
    m_node_group->setVisible(false);
    m_portals_group->setVisible(false);
    m_zone_group->setVisible(true);

    m_zone_name->setText(QString::fromStdString(z->name));
    m_zone_title->setText(QString::fromStdString(z->title));
    m_zone_xp->setValue(z->has_experience_level ? z->experience_level : -1);
    m_zone_music->setText(QString::fromStdString(z->music));
    m_updating = false;
}

void ScmapInspector::rebuild_portal_list() {
    // Clear old portal widgets
    while (QLayoutItem* item = m_portals_layout->takeAt(0)) {
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    scmap::Node* n = find_node(m_current_node);
    if (!n) return;

    QStringList all_levels;
    if (m_map) {
        for (const auto& z : m_map->zones) {
            for (const auto& nd : z.nodes) {
                QString lnm = QString::fromStdString(nd.level_name);
                if (!all_levels.contains(lnm) && lnm != m_current_node) {
                    all_levels.append(lnm);
                }
            }
        }
    }
    all_levels.sort();

    for (int i = 0; i < (int)n->portals.size(); ++i) {
        scmap::Portal& pt = n->portals[i];

        auto* card = new QWidget;
        auto* cl = new QVBoxLayout(card);
        cl->setSpacing(6);

        auto* dest = new QComboBox;
        dest->setEditable(true);
        dest->addItem(QString::fromStdString(pt.destination_name));
        for (const auto& lvl : all_levels) {
            if (lvl != QString::fromStdString(pt.destination_name)) {
                dest->addItem(lvl);
            }
        }
        dest->setCurrentText(QString::fromStdString(pt.destination_name));

        auto* dir  = new QComboBox;
        static const char* DIR_NAMES[] = { "1 — East (E)", "2 — North-East (NE)", "3 — North (N)", "4 — North-West (NW)", "5 — West (W)", "6 — South-West (SW)", "7 — South (S)", "8 — South-East (SE)" };
        for (int d = 0; d < 8; ++d) dir->addItem(DIR_NAMES[d]);
        if (pt.direction >= 1 && pt.direction <= 8) dir->setCurrentIndex(pt.direction - 1);

        auto* pass = new QComboBox;
        pass->addItems({"(unset)", "0 — Both Ways (Two-way)", "1 — Forwards Only (Exit)", "2 — Backwards Only (Entrance)"});
        pass->setCurrentIndex(pt.pass_direction < 0 ? 0 : pt.pass_direction + 1);

        auto* ignore = new QCheckBox("Ignore in node positioning");
        ignore->setChecked(pt.ignore_in_positioning == 1);

        auto* remove_btn = new QPushButton("Remove Link");
        remove_btn->setFixedWidth(110);

        auto* form = new QFormLayout;
        form->setSpacing(6);
        form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
        form->addRow("Destination:", dest);
        form->addRow("Direction:",   dir);
        form->addRow("Pass Rule:",   pass);
        form->addRow("",             ignore);

        auto* bot = new QHBoxLayout;
        bot->addStretch();
        bot->addWidget(remove_btn);

        cl->addLayout(form);
        cl->addLayout(bot);
        m_portals_layout->addWidget(card);

        int cap_i = i;
        const auto commitDestination = [this, cap_i, dest] {
            if (m_updating || m_move_mode) return;
            auto* node = find_node(m_current_node);
            if (!node || cap_i >= static_cast<int>(node->portals.size())) return;
            auto& portal = node->portals[cap_i];
            const auto name = dest->currentText().trimmed().toStdString();
            if (name == portal.destination_name) return;
            emit aboutToEdit();
            portal.destination_name = name;
            emit nodeChanged(m_current_node);
        };
        connect(dest, &QComboBox::activated, this, commitDestination);
        connect(dest->lineEdit(), &QLineEdit::editingFinished, this, commitDestination);
        connect(dir, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, cap_i](int idx) {
            if (m_updating || m_move_mode) return;
            scmap::Node* nd = find_node(m_current_node);
            if (nd && cap_i < (int)nd->portals.size()) {
                emit aboutToEdit();
                nd->portals[cap_i].direction = idx + 1;
                nd->portals[cap_i].has_direction = true;
            }
            emit nodeChanged(m_current_node);
        });
        connect(pass, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, cap_i](int idx) {
            if (m_updating || m_move_mode) return;
            scmap::Node* nd = find_node(m_current_node);
            if (nd && cap_i < (int)nd->portals.size()) {
                emit aboutToEdit();
                nd->portals[cap_i].pass_direction = (idx == 0) ? -1 : (idx - 1);
                nd->portals[cap_i].has_pass_direction = (idx > 0);
            }
            emit nodeChanged(m_current_node);
        });
        connect(ignore, &QCheckBox::toggled, this, [this, cap_i](bool checked) {
            if (m_updating || m_move_mode) return;
            scmap::Node* nd = find_node(m_current_node);
            if (nd && cap_i < (int)nd->portals.size()) {
                emit aboutToEdit();
                nd->portals[cap_i].ignore_in_positioning = checked ? 1 : 0;
                nd->portals[cap_i].has_ignore_in_positioning = true;
            }
            emit nodeChanged(m_current_node);
        });
        connect(remove_btn, &QPushButton::clicked, this, [this, cap_i]() {
            remove_portal(cap_i);
        });
    }
}

void ScmapInspector::add_portal() {
    scmap::Node* n = find_node(m_current_node);
    if (!n || m_move_mode) return;
    emit aboutToEdit();
    scmap::Portal pt;
    pt.direction = 1;
    n->portals.push_back(pt);
    rebuild_portal_list();
    emit nodeChanged(m_current_node);
}

void ScmapInspector::remove_portal(int index) {
    scmap::Node* n = find_node(m_current_node);
    if (m_move_mode || !n || index < 0 || index >= (int)n->portals.size()) return;
    emit aboutToEdit();
    n->portals.erase(n->portals.begin() + index);
    rebuild_portal_list();
    emit nodeChanged(m_current_node);
}

void ScmapInspector::apply_node_changes() {
    if (m_updating || m_move_mode || !m_map) return;
    auto* node = find_node(m_current_node);
    if (!node) return;

    const auto name = m_level_name->text().trimmed();
    if (name.isEmpty() || (name != m_current_node && find_node(name))) {
        m_level_name->setText(m_current_node);
        return;
    }

    auto updated = *node;
    updated.level_name = name.toStdString();
    if (sender() == m_title_edit) {
        updated.title = m_title_edit->text().toStdString();
        updated.has_title = !updated.title.empty();
    } else if (sender() == m_music_edit) {
        updated.music = m_music_edit->text().toStdString();
        updated.has_music = !updated.music.empty();
    } else if (sender() == m_treasures) {
        updated.num_treasures = m_treasures->value();
        updated.has_num_treasures = true;
    } else if (sender() == m_xp_level) {
        updated.experience_level = m_xp_level->value();
        updated.has_experience_level = updated.experience_level >= 0;
    } else if (sender() == m_type_combo) {
        updated.type = m_type_combo->currentIndex();
        updated.has_type = true;
    } else if (sender() == m_has_portal) {
        updated.has_portal = m_has_portal->isChecked();
        updated.has_has_portal = true;
    } else if (sender() == m_hidden) {
        updated.hidden = m_hidden->isChecked();
        updated.has_hidden = true;
    } else if (sender() == m_ignore_stats) {
        updated.ignore_in_statistics = m_ignore_stats->isChecked();
        updated.has_ignore_in_stats = true;
    }
    bool positionsChanged = false;
#if defined(RUBY_NATIVE_SCMAP)
    if (sender() == m_use_coordinates || sender() == m_position_x || sender() == m_position_y) {
        updated.has_position = m_use_coordinates->isChecked();
        updated.has_position_x = updated.has_position_y = updated.has_position;
        if (updated.has_position) {
            updated.position_x = static_cast<float>(m_position_x->value());
            updated.position_y = static_cast<float>(m_position_y->value());
        }
        positionsChanged = updated.has_position != node->has_position ||
                           updated.position_x != node->position_x || updated.position_y != node->position_y;
    }
#endif

    auto* from = node_zone(m_current_node);
    auto* to = find_zone(m_zone_combo->currentText());
    const bool moved = from && to && from != to;
    const bool renamed = name != m_current_node;
    if (!renamed && !moved && !positionsChanged && updated.title == node->title && updated.music == node->music &&
        updated.num_treasures == node->num_treasures && updated.experience_level == node->experience_level &&
        updated.type == node->type && updated.has_portal == node->has_portal &&
        updated.hidden == node->hidden && updated.ignore_in_statistics == node->ignore_in_statistics) return;

    emit aboutToEdit();
    if (renamed) {
        for (auto& zone : m_map->zones) {
            for (auto& entry : zone.nodes) {
                for (auto& link : entry.portals) {
                    if (link.destination_name == node->level_name)
                        link.destination_name = updated.level_name;
                }
            }
        }
        updated.portals = node->portals;
    }

    if (moved) {
        const auto index = node - from->nodes.data();
        to->nodes.push_back(std::move(updated));
        from->nodes.erase(from->nodes.begin() + index);
    } else {
        *node = std::move(updated);
    }
    m_current_node = name;
    emit nodeChanged(name);
}

void ScmapInspector::apply_zone_changes() {
    if (m_updating || m_move_mode || !m_map) return;
    auto* zone = find_zone(m_current_zone);
    if (!zone) return;
    const auto name = m_zone_name->text().trimmed();
    if (name.isEmpty() || (name != m_current_zone && find_zone(name))) {
        m_zone_name->setText(m_current_zone);
        return;
    }
    auto updated = *zone;
    updated.name = name.toStdString();
    if (sender() == m_zone_title) {
        updated.title = m_zone_title->text().toStdString();
        updated.has_title = !updated.title.empty();
    } else if (sender() == m_zone_music) {
        updated.music = m_zone_music->text().toStdString();
        updated.has_music = !updated.music.empty();
    } else if (sender() == m_zone_xp) {
        updated.experience_level = m_zone_xp->value();
        updated.has_experience_level = updated.experience_level >= 0;
    }
    if (updated.name == zone->name && updated.title == zone->title &&
        updated.music == zone->music && updated.experience_level == zone->experience_level) return;
    emit aboutToEdit();
    *zone = std::move(updated);
    m_current_zone = name;
    emit zoneChanged(name);
}

void ScmapInspector::on_delete_node() {
    if (m_current_node.isEmpty()) return;
    if (QMessageBox::question(this, "Delete Node",
        QString("Delete node '%1' and all portals pointing to it?").arg(m_current_node),
        QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes) return;
    emit deleteNodeRequested(m_current_node);
    clear();
}

void ScmapInspector::on_delete_zone() {
    if (m_current_zone.isEmpty()) return;
    scmap::Zone* z = find_zone(m_current_zone);
    int cnt = z ? (int)z->nodes.size() : 0;
    if (QMessageBox::question(this, "Delete Zone",
        QString("Delete zone '%1' and its %2 nodes?").arg(m_current_zone).arg(cnt),
        QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes) return;
    emit deleteZoneRequested(m_current_zone);
    clear();
}
