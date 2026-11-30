#include "scene_hierarchy_panel.h"
#include <QTreeView>
#include <QStandardItemModel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QHeaderView>
#include <QLineEdit>
#include <QToolButton>
#include <QMenu>
#include <QAction>
#include <QShortcut>
#include <QPainter>
#include <QPolygonF>

namespace ruby::panels {

class SceneHierarchyTreeView : public QTreeView {
public:
    using QTreeView::QTreeView;

protected:
    void drawBranches(QPainter* painter, const QRect& rect, const QModelIndex& index) const override {
        if (!model()) return;
        if (model()->hasChildren(index)) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            const bool expanded = isExpanded(index);
            const int ind = indentation();
            const int cx = rect.right() - ind / 2;
            const int cy = rect.center().y();

            const QColor arrow_color = expanded ? QColor("#4D9DE0") : QColor("#9DA5B4");
            painter->setBrush(arrow_color);
            painter->setPen(Qt::NoPen);

            if (expanded) {
                // Downward pointing arrow ▼ (width 8, height 5)
                const QPointF pts[3] = {
                    QPointF(cx - 4.5f, cy - 2.5f),
                    QPointF(cx + 4.5f, cy - 2.5f),
                    QPointF(cx, cy + 3.0f)
                };
                painter->drawPolygon(pts, 3);
            } else {
                // Rightward pointing arrow ▶ (width 5, height 8)
                const QPointF pts[3] = {
                    QPointF(cx - 2.5f, cy - 4.5f),
                    QPointF(cx + 3.5f, cy),
                    QPointF(cx - 2.5f, cy + 4.5f)
                };
                painter->drawPolygon(pts, 3);
            }
            painter->restore();
        }
    }
};

SceneHierarchyPanel::SceneHierarchyPanel(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // ── SwordigoEditor 1:1 Panel Title Bar (.panel-title) ──
    auto* header_widget = new QWidget(this);
    header_widget->setObjectName("objectsHeader");
    header_widget->setFixedHeight(26);
    header_widget->setStyleSheet(
        "QWidget#objectsHeader { background: #262a33; border-bottom: 1px solid #3a404d; }"
    );

    auto* header_layout = new QHBoxLayout(header_widget);
    header_layout->setContentsMargins(8, 2, 8, 2);
    header_layout->setSpacing(6);

    auto* label = new QLabel("OBJECTS", header_widget);
    label->setStyleSheet("font-weight: 600; color: #8a909c; font-size: 11px; letter-spacing: 0.5px;");
    header_layout->addWidget(label);

    // Add Object button with dropdown
    auto* add_btn = new QToolButton(header_widget);
    add_btn->setText("+ Add");
    add_btn->setToolTip("Add Scene Object (Ctrl+N)");
    add_btn->setPopupMode(QToolButton::InstantPopup);
    add_btn->setFixedHeight(20);
    add_btn->setStyleSheet(
        "QToolButton { background: #2f343f; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 6px; color: #d7dae0; font-size: 11px; }"
        "QToolButton:hover { background: #3a404d; color: #ffffff; border-color: #4d9de0; }"
    );
    auto* add_menu = new QMenu(add_btn);
    add_menu->addAction("✨ Create New Object... (Ctrl+N)", this, [this]() { emit templateAddRequested(); });
    add_menu->addSeparator();
    add_menu->addAction("Empty Object", this, [this]() { emit objectCreated("Empty"); });
    add_menu->addAction("Model Object", this, [this]() { emit objectCreated("Model"); });
    add_menu->addAction("Spawn Point", this, [this]() { emit objectCreated("Spawn"); });
    add_menu->addAction("Portal", this, [this]() { emit objectCreated("Portal"); });
    add_menu->addSeparator();
    add_menu->addAction("Camera Bounds (Fit to Level)", this, [this]() { emit cameraBoundsFitRequested(); });
    add_btn->setMenu(add_menu);
    header_layout->addWidget(add_btn);

    // Add Component button with dropdown (SwordigoEditor parity: add components from Explorer)
    auto* add_comp_btn = new QToolButton(header_widget);
    add_comp_btn->setText("+ Comp");
    add_comp_btn->setToolTip("Add Component to selected object");
    add_comp_btn->setPopupMode(QToolButton::InstantPopup);
    add_comp_btn->setFixedHeight(20);
    add_comp_btn->setStyleSheet(
        "QToolButton { background: #2f343f; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 6px; color: #4d9de0; font-size: 11px; font-weight: 600; }"
        "QToolButton:hover { background: #3a404d; color: #ffffff; border-color: #4d9de0; }"
    );
    auto* add_comp_menu = new QMenu(add_comp_btn);
    connect(add_comp_menu, &QMenu::aboutToShow, this, [this, add_comp_menu]() {
        add_comp_menu->clear();
        if (m_selected_index < 0) {
            auto* act = add_comp_menu->addAction("(Select an object first)");
            act->setEnabled(false);
            return;
        }
        const auto comp_types = av::scene_component_types();
        for (const auto& ct : comp_types) {
            QString type_name = QString::fromStdString(ct);
            add_comp_menu->addAction(QString("⬡ %1").arg(type_name), this, [this, type_name]() {
                if (m_selected_index >= 0) {
                    emit componentAddRequested(m_selected_index, type_name);
                }
            });
        }
    });
    add_comp_btn->setMenu(add_comp_menu);
    header_layout->addWidget(add_comp_btn);

    // Delete button
    auto* del_btn = new QToolButton(header_widget);
    del_btn->setText("✕");
    del_btn->setToolTip("Delete selected object (Del)");
    del_btn->setFixedHeight(20);
    del_btn->setStyleSheet(
        "QToolButton { background: #2f343f; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 6px; color: #d7dae0; font-size: 11px; }"
        "QToolButton:hover { background: #7f1d1d; border-color: #ef4444; color: #ffffff; }"
    );
    connect(del_btn, &QToolButton::clicked, this, [this]() {
        if (m_selected_index >= 0) emit objectDeleted(m_selected_index);
    });
    header_layout->addWidget(del_btn);

    header_layout->addStretch();

    m_search = new QLineEdit(this);
    m_search->setPlaceholderText("Search...");
    m_search->setClearButtonEnabled(true);
    m_search->setFixedHeight(20);
    m_search->setStyleSheet(
        "QLineEdit { background: #16181d; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; color: #d7dae0; font-size: 11px; }"
        "QLineEdit:focus { border-color: #4d9de0; outline: none; }"
        "QLineEdit::placeholder { color: #8a909c; }"
    );
    connect(m_search, &QLineEdit::textChanged, this, &SceneHierarchyPanel::filter_tree);
    connect(m_search, &QLineEdit::returnPressed, this, [this]() {
        for (int r = 0; r < m_model->rowCount(); ++r) {
            if (!m_tree->isRowHidden(r, QModelIndex())) {
                auto* item = m_model->item(r, 0);
                if (!item) continue;
                int obj_idx = item->data(Qt::UserRole).toInt();
                if (obj_idx < 0) continue;
                int selected_comp = -1;
                for (int cr = 0; cr < item->rowCount(); ++cr) {
                    if (!m_tree->isRowHidden(cr, item->index())) {
                        auto* child = item->child(cr);
                        if (child) {
                            selected_comp = child->data(Qt::UserRole + 1).toInt();
                            break;
                        }
                    }
                }
                if (selected_comp >= 0) {
                    select_component(obj_idx, selected_comp);
                    emit componentSelected(obj_idx, selected_comp);
                } else {
                    select_object(obj_idx);
                    emit objectSelected(obj_idx);
                }
                m_tree->setFocus();
                break;
            }
        }
    });
    layout->addWidget(header_widget);
    auto* searchRow = new QHBoxLayout;
    searchRow->setContentsMargins(6, 4, 6, 4);
    searchRow->addWidget(m_search);
    layout->addLayout(searchRow);

    // ── Tree View & Model (.panel-body .tree-row) ──
    m_model = new QStandardItemModel(this);
    m_tree = new SceneHierarchyTreeView(this);
    m_tree->setModel(m_model);
    m_tree->setHeaderHidden(true);
    m_tree->setAlternatingRowColors(false);
    m_tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    m_tree->setRootIsDecorated(true);
    m_tree->setItemsExpandable(true);
    m_tree->setExpandsOnDoubleClick(false); // Double-click is reserved for viewport framing (F)
    m_tree->setIndentation(18);
    m_tree->setStyleSheet(
        "QTreeView { background: #1e2128; border: none; color: #d7dae0; font-size: 11px; outline: none; }"
        "QTreeView::item { height: 21px; padding: 1px 4px; border-radius: 2px; }"
        "QTreeView::item:hover { background: #2a3040; }"
        "QTreeView::item:selected { background: #31465e; color: #ffffff; }"
        "QScrollBar:vertical { background: #16181d; width: 8px; border: none; }"
        "QScrollBar::handle:vertical { background: #2f343f; border-radius: 4px; min-height: 20px; }"
        "QScrollBar::handle:vertical:hover { background: #3a404d; }"
    );
    layout->addWidget(m_tree, 1);

    auto handle_item_clicked = [this](const QModelIndex& i) {
        if (!i.isValid() || m_updating_selection) return;
        auto selected_rows = m_tree->selectionModel() ? m_tree->selectionModel()->selectedRows() : QModelIndexList();
        if (selected_rows.size() > 1) {
            std::vector<int> picked;
            for (const auto& mi : selected_rows) {
                int oidx = mi.data(Qt::UserRole).toInt();
                int cidx = mi.data(Qt::UserRole + 1).isValid() ? mi.data(Qt::UserRole + 1).toInt() : -1;
                if (oidx >= 0 && cidx < 0) {
                    if (std::find(picked.begin(), picked.end(), oidx) == picked.end()) {
                        picked.push_back(oidx);
                    }
                }
            }
            if (picked.size() > 1) {
                m_selected_index = picked.front();
                emit objectsSelected(picked);
                return;
            }
        }
        int obj_idx = i.data(Qt::UserRole).toInt();
        int comp_idx = i.data(Qt::UserRole + 1).isValid() ? i.data(Qt::UserRole + 1).toInt() : -1;
        if (obj_idx < 0) return;
        m_selected_index = obj_idx;
        if (comp_idx >= 0) {
            emit componentSelected(obj_idx, comp_idx);
        } else {
            emit objectSelected(obj_idx);
        }
    };

    if (m_tree->selectionModel()) {
        connect(m_tree->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this]() {
            if (m_updating_selection) return;
            auto selected_rows = m_tree->selectionModel()->selectedRows();
            if (selected_rows.size() > 1) {
                std::vector<int> picked;
                for (const auto& mi : selected_rows) {
                    int oidx = mi.data(Qt::UserRole).toInt();
                    int cidx = mi.data(Qt::UserRole + 1).isValid() ? mi.data(Qt::UserRole + 1).toInt() : -1;
                    if (oidx >= 0 && cidx < 0) {
                        if (std::find(picked.begin(), picked.end(), oidx) == picked.end()) {
                            picked.push_back(oidx);
                        }
                    }
                }
                if (picked.size() > 1) {
                    m_selected_index = picked.front();
                    emit objectsSelected(picked);
                }
            }
        });
    }

    connect(m_tree, &QTreeView::activated, this, handle_item_clicked);
    connect(m_tree, &QTreeView::clicked, this, handle_item_clicked);
    connect(m_tree, &QTreeView::doubleClicked, this, [this](const QModelIndex& i) {
        if (!i.isValid()) return;
        int obj_idx = i.data(Qt::UserRole).toInt();
        if (obj_idx >= 0) emit objectFocusRequested(obj_idx);
    });
    connect(m_tree, &QTreeView::customContextMenuRequested, this, &SceneHierarchyPanel::show_context_menu);
    connect(m_model, &QStandardItemModel::itemChanged, this, &SceneHierarchyPanel::on_item_changed);
    connect(m_tree, &QTreeView::expanded, this, [this](const QModelIndex& mi) {
        int obj_idx = mi.data(Qt::UserRole).toInt();
        int comp_idx = mi.data(Qt::UserRole + 1).isValid() ? mi.data(Qt::UserRole + 1).toInt() : -1;
        if (obj_idx >= 0 && comp_idx < 0) {
            m_expanded_objects.insert(obj_idx);
        }
    });
    connect(m_tree, &QTreeView::collapsed, this, [this](const QModelIndex& mi) {
        int obj_idx = mi.data(Qt::UserRole).toInt();
        int comp_idx = mi.data(Qt::UserRole + 1).isValid() ? mi.data(Qt::UserRole + 1).toInt() : -1;
        if (obj_idx >= 0 && comp_idx < 0) {
            m_expanded_objects.erase(obj_idx);
        }
    });

    // ── Keyboard shortcuts (ImGui asset_viewer parity) ──
    auto* copy_sc = new QShortcut(QKeySequence::Copy, this);
    copy_sc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(copy_sc, &QShortcut::activated, this, [this]() {
        QModelIndex cur = m_tree->currentIndex();
        if (cur.isValid()) {
            int obj_idx = cur.data(Qt::UserRole).toInt();
            int comp_idx = cur.data(Qt::UserRole + 1).toInt();
            if (obj_idx >= 0 && comp_idx >= 0) {
                emit componentCopyRequested(obj_idx, comp_idx);
                return;
            }
        }
        emit copyRequested();
    });

    auto* cut_sc = new QShortcut(QKeySequence::Cut, this);
    cut_sc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(cut_sc, &QShortcut::activated, this, [this]() {
        QModelIndex cur = m_tree->currentIndex();
        if (cur.isValid()) {
            int obj_idx = cur.data(Qt::UserRole).toInt();
            int comp_idx = cur.data(Qt::UserRole + 1).toInt();
            if (obj_idx >= 0 && comp_idx >= 0) {
                emit componentCopyRequested(obj_idx, comp_idx);
                emit componentDeleteRequested(obj_idx, comp_idx);
                return;
            }
        }
        emit cutRequested();
    });

    auto* paste_sc = new QShortcut(QKeySequence::Paste, this);
    paste_sc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(paste_sc, &QShortcut::activated, this, &SceneHierarchyPanel::pasteRequested);

    auto* dup_sc = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_D), this);
    dup_sc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(dup_sc, &QShortcut::activated, this, &SceneHierarchyPanel::duplicateRequested);

    auto* del_sc = new QShortcut(QKeySequence::Delete, this);
    del_sc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(del_sc, &QShortcut::activated, this, [this]() {
        QModelIndex cur = m_tree->currentIndex();
        if (cur.isValid()) {
            int obj_idx = cur.data(Qt::UserRole).toInt();
            int comp_idx = cur.data(Qt::UserRole + 1).toInt();
            if (obj_idx >= 0 && comp_idx >= 0) {
                emit componentDeleteRequested(obj_idx, comp_idx);
                return;
            }
        }
        emit deleteRequested();
    });

    auto* bspace_sc = new QShortcut(QKeySequence(Qt::Key_Backspace), this);
    bspace_sc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(bspace_sc, &QShortcut::activated, this, [this]() {
        QModelIndex cur = m_tree->currentIndex();
        if (cur.isValid()) {
            int obj_idx = cur.data(Qt::UserRole).toInt();
            int comp_idx = cur.data(Qt::UserRole + 1).toInt();
            if (obj_idx >= 0 && comp_idx >= 0) {
                emit componentDeleteRequested(obj_idx, comp_idx);
                return;
            }
        }
        emit deleteRequested();
    });

    auto* up_sc = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_Up), this);
    up_sc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(up_sc, &QShortcut::activated, this, [this]() { emit moveRequested(-1); });

    auto* down_sc = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_Down), this);
    down_sc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(down_sc, &QShortcut::activated, this, [this]() { emit moveRequested(1); });

    auto* find_sc = new QShortcut(QKeySequence::Find, this);
    find_sc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(find_sc, &QShortcut::activated, this, &SceneHierarchyPanel::focus_search);
}

void SceneHierarchyPanel::focus_search() {
    if (m_search) {
        m_search->setFocus();
        m_search->selectAll();
    }
}

void SceneHierarchyPanel::set_scene(const av::SceneData& scene) {
    const bool was_updating = m_updating_selection;
    m_updating_selection = true;
    m_last_scene = scene;
    m_has_last_scene = true;
    m_model->removeRows(0, m_model->rowCount());
    m_selected_index = -1;

    // ── 1. External & Modular Scene Libraries ──
    if (!scene.imported_library_names.empty() || !scene.missing_libraries.empty()) {
        auto* lib_category = new QStandardItem(QString("📚 Libraries (%1)").arg(scene.imported_library_names.size()));
        lib_category->setData(-1, Qt::UserRole);
        lib_category->setData(-1, Qt::UserRole + 1);
        lib_category->setEditable(false);

        for (size_t li = 0; li < scene.imported_library_names.size(); ++li) {
            const auto& lname = scene.imported_library_names[li];
            QString lpath = li < scene.imported_library_paths.size() ? QString::fromStdString(scene.imported_library_paths[li]) : "";
            auto* litem = new QStandardItem(QString::fromStdString(lname + ".scl"));
            litem->setData(-1, Qt::UserRole);
            litem->setData(-1, Qt::UserRole + 1);
            litem->setToolTip(lpath);
            litem->setEditable(false);
            litem->setForeground(QBrush(QColor(74, 222, 128)));
            lib_category->appendRow(litem);
        }
        for (const auto& mname : scene.missing_libraries) {
            auto* mitem = new QStandardItem(QString("[Missing] %1.scl").arg(QString::fromStdString(mname)));
            mitem->setData(-1, Qt::UserRole);
            mitem->setData(-1, Qt::UserRole + 1);
            mitem->setToolTip(QString("Could not find %1.scl in search path").arg(QString::fromStdString(mname)));
            mitem->setForeground(QBrush(QColor(248, 113, 113)));
            mitem->setEditable(false);
            lib_category->appendRow(mitem);
        }
        m_model->appendRow(lib_category);
        m_tree->expand(lib_category->index());
    }

    // ── 2. Scene Objects with Emojis & Component Child Rows (.comp-row) ──
    for (int index = 0; index < static_cast<int>(scene.objects.size()); ++index) {
        const auto& object = scene.objects[index];
        QString raw_name = QString::fromStdString(object.name.empty() ? object.template_name : object.name);
        if (raw_name.isEmpty()) raw_name = QString("Object #%1").arg(index);

        // Determine object emoji based on user specifications:
        // GroundMesh/GroundPolygon -> ⛰️
        // CollisionShape -> 🟦
        // Portal -> 🌀
        // Model -> 👷‍♀️
        QString emoji = "📦 ";
        if (!object.ground_meshes.empty()) {
            emoji = "⛰️ ";
        } else if (object.is_portal || raw_name.toLower().contains("portal") ||
                   QString::fromStdString(object.template_name).toLower().contains("portal")) {
            emoji = "🌀 ";
        } else if (object.is_spawn_point || raw_name.toLower().contains("spawn")) {
            emoji = "🚩 ";
        } else if (object.is_dimension_object) {
            emoji = "✨ ";
        } else {
            bool has_collision = false;
            bool has_model = !object.mesh_name.empty();
            const auto& comps = object.resolved_components.empty() ? object.components : object.resolved_components;
            for (const auto& c : comps) {
                if (c.type_name.find("Collision") != std::string::npos ||
                    c.type_name.find("Shape") != std::string::npos ||
                    c.payload_field == 120 || c.payload_field == 121) {
                    has_collision = true;
                    break;
                }
                if (c.type_name.find("Mesh") != std::string::npos ||
                    c.type_name.find("Model") != std::string::npos ||
                    c.payload_field == 101) {
                    has_model = true;
                }
            }
            if (has_collision) {
                emoji = "🟦 ";
            } else if (has_model) {
                emoji = "👷‍♀️ ";
            }
        }

        const bool is_unregistered = !object.template_name.empty() && !av::scene_has_template(scene, object.template_name);
        QString disp_name = emoji + raw_name;
        if (is_unregistered) {
            disp_name += " (unregistered)";
        }
        auto* obj_item = new QStandardItem(disp_name);
        if (is_unregistered) {
            obj_item->setForeground(QBrush(QColor(245, 158, 11)));
            obj_item->setToolTip(QString("Template '%1' is not registered in this scene or imported libraries.")
                                     .arg(QString::fromStdString(object.template_name)));
        }
        obj_item->setData(index, Qt::UserRole);
        obj_item->setData(-1, Qt::UserRole + 1);
        obj_item->setData(QString::fromStdString(object.template_name), Qt::UserRole + 2);
        obj_item->setCheckable(true);
        obj_item->setCheckState(object.hidden ? Qt::Unchecked : Qt::Checked);

        // Component child rows (expandable via twisty arrow)
        const bool is_linked = !object.template_name.empty();
        const bool has_local_comps = !object.components.empty();
        const auto& comp_list = has_local_comps ? object.components : object.resolved_components;
        const bool components_are_inherited = is_linked && !has_local_comps;

        for (int ci = 0; ci < static_cast<int>(comp_list.size()); ++ci) {
            const auto& comp = comp_list[ci];
            QString cname = QString::fromStdString(comp.type_name.empty() ? ("Component #" + std::to_string(ci)) : comp.type_name);
            auto* comp_item = new QStandardItem(QString("  ⬡ %1%2").arg(cname).arg(components_are_inherited ? " (inherited)" : ""));
            comp_item->setData(index, Qt::UserRole);
            comp_item->setData(ci, Qt::UserRole + 1);
            comp_item->setData(components_are_inherited, Qt::UserRole + 3);
            comp_item->setEditable(false);
            comp_item->setForeground(QBrush(components_are_inherited ? QColor(0x8a, 0x90, 0x9c) : QColor(0x4D, 0x9D, 0xE0))); // Swordigo accent #4d9de0
            obj_item->appendRow(comp_item);
        }

        m_model->appendRow(obj_item);
        if (m_expanded_objects.count(index)) {
            m_tree->expand(obj_item->index());
        }
    }

    if (m_search && !m_search->text().isEmpty()) {
        filter_tree(m_search->text());
    }
    m_updating_selection = was_updating;
}

void SceneHierarchyPanel::update_object_visibility(int index, bool visible) {
    if (index < 0) return;
    m_updating_selection = true;
    for (int r = 0; r < m_model->rowCount(); ++r) {
        auto* item = m_model->item(r, 0);
        if (item && item->data(Qt::UserRole).toInt() == index &&
            item->data(Qt::UserRole + 1).toInt() == -1) {
            item->setCheckState(visible ? Qt::Checked : Qt::Unchecked);
            break;
        }
    }
    m_updating_selection = false;
}

void SceneHierarchyPanel::select_object(int index) {
    if (m_updating_selection) return;
    m_updating_selection = true;
    m_selected_index = index;

    if (index < 0) {
        m_tree->clearSelection();
        m_updating_selection = false;
        return;
    }

    for (int r = 0; r < m_model->rowCount(); ++r) {
        auto* item = m_model->item(r, 0);
        if (item && item->data(Qt::UserRole).toInt() == index &&
            item->data(Qt::UserRole + 1).toInt() == -1) {
            QModelIndex mi = m_model->indexFromItem(item);
            m_tree->setCurrentIndex(mi);
            if (m_tree->selectionModel()) {
                m_tree->selectionModel()->select(mi, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
            }
            m_expanded_objects.insert(index);
            m_tree->expand(mi);
            m_tree->scrollTo(mi, QAbstractItemView::PositionAtCenter);
            break;
        }
    }
    m_updating_selection = false;
}

void SceneHierarchyPanel::select_objects(const std::vector<int>& indices) {
    if (m_updating_selection) return;
    m_updating_selection = true;
    m_tree->clearSelection();
    if (indices.empty()) {
        m_selected_index = -1;
        m_updating_selection = false;
        return;
    }
    m_selected_index = indices.front();
    std::unordered_set<int> idx_set(indices.begin(), indices.end());
    QModelIndex first_mi;
    for (int r = 0; r < m_model->rowCount(); ++r) {
        auto* item = m_model->item(r, 0);
        if (item && idx_set.count(item->data(Qt::UserRole).toInt()) &&
            item->data(Qt::UserRole + 1).toInt() == -1) {
            QModelIndex mi = m_model->indexFromItem(item);
            if (!first_mi.isValid()) first_mi = mi;
            if (m_tree->selectionModel()) {
                m_tree->selectionModel()->select(mi, QItemSelectionModel::Select | QItemSelectionModel::Rows);
            }
        }
    }
    if (first_mi.isValid()) {
        m_tree->setCurrentIndex(first_mi);
        m_tree->scrollTo(first_mi, QAbstractItemView::PositionAtCenter);
    }
    m_updating_selection = false;
}

void SceneHierarchyPanel::select_component(int object_index, int component_index) {
    if (m_updating_selection) return;
    m_updating_selection = true;
    m_selected_index = object_index;
    m_expanded_objects.insert(object_index);

    for (int r = 0; r < m_model->rowCount(); ++r) {
        auto* item = m_model->item(r, 0);
        if (item && item->data(Qt::UserRole).toInt() == object_index &&
            item->data(Qt::UserRole + 1).toInt() == -1) {
            m_tree->expand(item->index());
            for (int cr = 0; cr < item->rowCount(); ++cr) {
                auto* child = item->child(cr);
                if (child && child->data(Qt::UserRole + 1).toInt() == component_index) {
                    QModelIndex mi = m_model->indexFromItem(child);
                    m_tree->setCurrentIndex(mi);
                    if (m_tree->selectionModel()) {
                        m_tree->selectionModel()->select(mi, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
                    }
                    m_tree->scrollTo(mi, QAbstractItemView::EnsureVisible);
                    break;
                }
            }
            break;
        }
    }
    m_updating_selection = false;
}

void SceneHierarchyPanel::expand_object(int index) {
    if (index < 0) return;
    m_expanded_objects.insert(index);
    for (int r = 0; r < m_model->rowCount(); ++r) {
        auto* item = m_model->item(r, 0);
        if (item && item->data(Qt::UserRole).toInt() == index &&
            item->data(Qt::UserRole + 1).toInt() == -1) {
            m_tree->expand(item->index());
            break;
        }
    }
}

void SceneHierarchyPanel::on_item_changed(QStandardItem* item) {
    if (!item) return;
    int obj_idx = item->data(Qt::UserRole).toInt();
    int comp_idx = item->data(Qt::UserRole + 1).toInt();
    if (obj_idx < 0 || comp_idx >= 0) return;
    bool visible = (item->checkState() == Qt::Checked);
    emit objectVisibilityChanged(obj_idx, visible);
}

void SceneHierarchyPanel::show_context_menu(const QPoint& pos) {
    QModelIndex index = m_tree->indexAt(pos);
    if (!index.isValid() || index.data(Qt::UserRole).toInt() < 0) {
        QMenu menu(this);
        QAction* imports_act = menu.addAction("📚 Scene Library Imports…");
        QAction* chosen = menu.exec(m_tree->viewport()->mapToGlobal(pos));
        if (chosen == imports_act) {
            emit sceneManageImportsRequested();
        }
        return;
    }

    int obj_idx = index.data(Qt::UserRole).toInt();
    int comp_idx = index.data(Qt::UserRole + 1).isValid() ? index.data(Qt::UserRole + 1).toInt() : -1;

    QMenu menu(this);

    if (comp_idx >= 0) {
        bool is_inherited = index.data(Qt::UserRole + 3).toBool();
        if (is_inherited) {
            QAction* unlink_act = menu.addAction("Unlink Template to Edit");
            QAction* chosen = menu.exec(m_tree->viewport()->mapToGlobal(pos));
            if (chosen == unlink_act) {
                emit unlinkTemplateRequested(obj_idx);
            }
            return;
        }

        // Check component type for specific actions
        QAction* on_col_act = nullptr;
        QAction* off_col_act = nullptr;
        QAction* gm_color_act = nullptr;
        QAction* gm_top_tex_act = nullptr;
        QAction* gm_side_tex_act = nullptr;

        if (m_has_last_scene && obj_idx < static_cast<int>(m_last_scene.objects.size())) {
            const auto& obj = m_last_scene.objects[obj_idx];
            const auto& comps = obj.components.empty() ? obj.resolved_components : obj.components;
            if (comp_idx < static_cast<int>(comps.size())) {
                const auto& comp = comps[comp_idx];
                std::string cname = comp.type_name.empty() ? av::scene_component_class_name(comp) : comp.type_name;
                if (cname == "CollisionShapeComponent" || cname == "CollisionShape" || comp.payload_field == 121 || comp.type_id == 102) {
                    on_col_act = menu.addAction("⚡ Edit / Add Lua: OnCollide");
                    off_col_act = menu.addAction("⚡ Edit / Add Lua: OffCollide (OnCollisionEnd)");
                    menu.addSeparator();
                } else if (cname == "GroundMeshComponent" || comp.payload_field == 111) {
                    gm_color_act = menu.addAction("🎨 GroundMesh RGBA Color...");
                    gm_top_tex_act = menu.addAction("🖼️ Rename Top Mesh Texture...");
                    gm_side_tex_act = menu.addAction("🖼️ Rename Side Mesh Texture...");
                    menu.addSeparator();
                }
            }
        }

        // Component context menu (SwordigoEditor parity)
        QAction* copy_act = menu.addAction("Copy Component (Ctrl+C)");
        menu.addSeparator();
        QAction* del_act = menu.addAction("Delete Component (Del)");

        QAction* chosen = menu.exec(m_tree->viewport()->mapToGlobal(pos));
        if (chosen == on_col_act) {
            emit collisionScriptRequested(obj_idx, comp_idx, true);
        } else if (chosen == off_col_act) {
            emit collisionScriptRequested(obj_idx, comp_idx, false);
        } else if (chosen == gm_color_act) {
            emit groundMeshColorRequested(obj_idx);
        } else if (chosen == gm_top_tex_act) {
            emit groundMeshRenameTextureRequested(obj_idx, true);
        } else if (chosen == gm_side_tex_act) {
            emit groundMeshRenameTextureRequested(obj_idx, false);
        } else if (chosen == copy_act) {
            emit componentCopyRequested(obj_idx, comp_idx);
        } else if (chosen == del_act) {
            emit componentDeleteRequested(obj_idx, comp_idx);
        }
        return;
    }

    // Object context menu (SwordigoEditor parity)
    QString tmpl_name = index.data(Qt::UserRole + 2).toString();

    QAction* focus_act = menu.addAction("Focus in Viewport (F)");
    QAction* scripts_act = menu.addAction("📜 View Scripts...");
    QAction* imports_act = menu.addAction("📚 Scene Library Imports…");
    menu.addSeparator();

    // Check GroundMesh and CollisionShape actions on the object itself
    QAction* obj_gm_color_act = nullptr;
    QAction* obj_gm_top_tex_act = nullptr;
    QAction* obj_gm_side_tex_act = nullptr;
    QAction* obj_on_col_act = nullptr;
    QAction* obj_off_col_act = nullptr;
    int obj_col_comp_idx = -1;

    if (m_has_last_scene && obj_idx < static_cast<int>(m_last_scene.objects.size())) {
        const auto& obj = m_last_scene.objects[obj_idx];
        if (!obj.ground_meshes.empty()) {
            obj_gm_color_act = menu.addAction("🎨 GroundMesh RGBA Color...");
            obj_gm_top_tex_act = menu.addAction("🖼️ Rename Top Mesh Texture...");
            obj_gm_side_tex_act = menu.addAction("🖼️ Rename Side Mesh Texture...");
            menu.addSeparator();
        }

        const auto& comps = obj.components.empty() ? obj.resolved_components : obj.components;
        for (int ci = 0; ci < static_cast<int>(comps.size()); ++ci) {
            std::string cname = comps[ci].type_name.empty() ? av::scene_component_class_name(comps[ci]) : comps[ci].type_name;
            if (cname == "CollisionShapeComponent" || cname == "CollisionShape" || comps[ci].payload_field == 121 || comps[ci].type_id == 102) {
                obj_col_comp_idx = ci;
                break;
            }
        }
        if (obj_col_comp_idx >= 0) {
            obj_on_col_act = menu.addAction("⚡ Edit / Add Lua: OnCollide");
            obj_off_col_act = menu.addAction("⚡ Edit / Add Lua: OffCollide (OnCollisionEnd)");
            menu.addSeparator();
        }
    }

    auto* add_comp_menu = menu.addMenu("➕ Add Component");
    const auto comp_types = av::scene_component_types();
    for (const auto& ct : comp_types) {
        QString type_name = QString::fromStdString(ct);
        add_comp_menu->addAction(QString("⬡ %1").arg(type_name), this, [this, obj_idx, type_name]() {
            emit componentAddRequested(obj_idx, type_name);
        });
    }

    menu.addSeparator();
    QAction* copy_act  = menu.addAction("Copy Object (Ctrl+C)");
    QAction* cut_act   = menu.addAction("Cut Object (Ctrl+X)");
    QAction* paste_act = menu.addAction("Paste Object (Ctrl+V)");
    QAction* paste_comp_act = menu.addAction("Paste Component");
    QAction* dup_act   = menu.addAction("Duplicate (Ctrl+D)");

    QAction* unlink_act = nullptr;
    if (!tmpl_name.isEmpty()) {
        menu.addSeparator();
        unlink_act = menu.addAction(QString("Unlink Template (%1)").arg(tmpl_name));
        unlink_act->setToolTip("Make all inherited components independent and clear template link");
    }

    menu.addSeparator();
    QAction* del_act = menu.addAction("Delete (Del)");

    QAction* chosen = menu.exec(m_tree->viewport()->mapToGlobal(pos));
    if (chosen == focus_act) {
        emit objectFocusRequested(obj_idx);
    } else if (chosen == scripts_act) {
        emit objectViewScriptsRequested(obj_idx);
    } else if (chosen == imports_act) {
        emit sceneManageImportsRequested();
    } else if (obj_gm_color_act && chosen == obj_gm_color_act) {
        emit groundMeshColorRequested(obj_idx);
    } else if (obj_gm_top_tex_act && chosen == obj_gm_top_tex_act) {
        emit groundMeshRenameTextureRequested(obj_idx, true);
    } else if (obj_gm_side_tex_act && chosen == obj_gm_side_tex_act) {
        emit groundMeshRenameTextureRequested(obj_idx, false);
    } else if (obj_on_col_act && chosen == obj_on_col_act) {
        emit collisionScriptRequested(obj_idx, obj_col_comp_idx, true);
    } else if (obj_off_col_act && chosen == obj_off_col_act) {
        emit collisionScriptRequested(obj_idx, obj_col_comp_idx, false);
    } else if (chosen == copy_act) {
        emit objectSelected(obj_idx);
        emit copyRequested();
    } else if (chosen == cut_act) {
        emit objectSelected(obj_idx);
        emit cutRequested();
    } else if (chosen == paste_act) {
        emit pasteRequested();
    } else if (chosen == paste_comp_act) {
        emit componentPasteRequested(obj_idx);
    } else if (chosen == dup_act) {
        emit objectSelected(obj_idx);
        emit duplicateRequested();
    } else if (unlink_act && chosen == unlink_act) {
        emit unlinkTemplateRequested(obj_idx);
    } else if (chosen == del_act) {
        auto sel_rows = m_tree->selectionModel() ? m_tree->selectionModel()->selectedRows() : QModelIndexList();
        bool in_selection = false;
        for (const auto& mi : sel_rows) {
            if (mi.data(Qt::UserRole).toInt() == obj_idx) {
                in_selection = true;
                break;
            }
        }
        if (!in_selection || sel_rows.size() <= 1) {
            emit objectSelected(obj_idx);
        }
        emit deleteRequested();
    }
}

void SceneHierarchyPanel::filter_tree(const QString& text) {
    const QString filter = text.trimmed().toLower();
    if (filter.isEmpty()) {
        for (int r = 0; r < m_model->rowCount(); ++r) {
            m_tree->setRowHidden(r, QModelIndex(), false);
            auto* item = m_model->item(r, 0);
            if (item) {
                for (int cr = 0; cr < item->rowCount(); ++cr) {
                    m_tree->setRowHidden(cr, item->index(), false);
                }
                int obj_idx = item->data(Qt::UserRole).toInt();
                if (m_expanded_objects.count(obj_idx) == 0) {
                    m_tree->collapse(item->index());
                }
            }
        }
        return;
    }

    const QStringList tokens = filter.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    if (tokens.isEmpty()) return;

    int auto_select_obj = -1;
    int auto_select_comp = -1;

    for (int r = 0; r < m_model->rowCount(); ++r) {
        auto* item = m_model->item(r, 0);
        if (!item) continue;
        int obj_idx = item->data(Qt::UserRole).toInt();
        QString obj_name = item->text().toLower();
        QString tmpl_name = item->data(Qt::UserRole + 2).toString().toLower();
        QString obj_full = obj_name + " " + tmpl_name;

        if (obj_idx < 0) {
            // Category header (e.g. Libraries)
            bool any_lib_match = false;
            for (int cr = 0; cr < item->rowCount(); ++cr) {
                auto* child = item->child(cr);
                bool c_match = child && child->text().toLower().contains(tokens[0]);
                m_tree->setRowHidden(cr, item->index(), !c_match);
                if (c_match) any_lib_match = true;
            }
            m_tree->setRowHidden(r, QModelIndex(), !any_lib_match);
            continue;
        }

        if (tokens.size() == 1) {
            const QString& tok = tokens[0];
            bool obj_match = obj_full.contains(tok);
            bool child_match = false;
            int first_matching_comp = -1;

            for (int cr = 0; cr < item->rowCount(); ++cr) {
                auto* child = item->child(cr);
                bool c_hit = child && child->text().toLower().contains(tok);
                if (c_hit) {
                    child_match = true;
                    if (first_matching_comp < 0 && child)
                        first_matching_comp = child->data(Qt::UserRole + 1).toInt();
                }
                m_tree->setRowHidden(cr, item->index(), !c_hit && !obj_match);
            }

            bool show = obj_match || child_match;
            m_tree->setRowHidden(r, QModelIndex(), !show);
            if (child_match) {
                m_tree->expand(item->index());
            }
            if (show && auto_select_obj < 0) {
                auto_select_obj = obj_idx;
                auto_select_comp = first_matching_comp;
            }
        } else {
            // Multi-token fuzzy search (e.g. "deca Mode")
            // Match token across object identifier/template and child components
            int obj_tok_idx = -1;
            for (int ti = 0; ti < tokens.size(); ++ti) {
                if (obj_full.contains(tokens[ti])) {
                    obj_tok_idx = ti;
                    break;
                }
            }

            int matching_comp_idx = -1;
            bool has_comp_match = false;

            for (int cr = 0; cr < item->rowCount(); ++cr) {
                auto* child = item->child(cr);
                if (!child) continue;
                QString ctext = child->text().toLower();
                bool hit = false;
                for (int ti = 0; ti < tokens.size(); ++ti) {
                    if (ti == obj_tok_idx) continue;
                    if (ctext.contains(tokens[ti])) {
                        hit = true;
                        break;
                    }
                }
                m_tree->setRowHidden(cr, item->index(), !hit);
                if (hit) {
                    has_comp_match = true;
                    if (matching_comp_idx < 0) {
                        matching_comp_idx = child->data(Qt::UserRole + 1).toInt();
                    }
                }
            }

            bool show = (obj_tok_idx >= 0 && has_comp_match);
            if (!show) {
                // Check if all tokens match object identifier
                bool all_in_obj = true;
                for (const auto& tok : tokens) {
                    if (!obj_full.contains(tok)) { all_in_obj = false; break; }
                }
                if (all_in_obj) {
                    show = true;
                    for (int cr = 0; cr < item->rowCount(); ++cr) {
                        m_tree->setRowHidden(cr, item->index(), false);
                    }
                }
            }

            m_tree->setRowHidden(r, QModelIndex(), !show);
            if (show && has_comp_match) {
                m_tree->expand(item->index());
            }

            if (show && (auto_select_obj < 0 || (obj_tok_idx >= 0 && has_comp_match))) {
                auto_select_obj = obj_idx;
                auto_select_comp = matching_comp_idx;
            }
        }
    }

    // Auto-select and open in Properties if there is a multi-token match (e.g. "deca Mode")
    if (tokens.size() >= 2 && auto_select_obj >= 0 && auto_select_comp >= 0) {
        select_component(auto_select_obj, auto_select_comp);
        emit componentSelected(auto_select_obj, auto_select_comp);
    }
}

} // namespace ruby::panels
