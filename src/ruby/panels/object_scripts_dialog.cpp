// ============================================================================
// object_scripts_dialog.cpp — View & Edit All Embedded Scripts on an Object
// ============================================================================

#include "object_scripts_dialog.h"
#include "ruby/editor/script_ide_widget.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSplitter>
#include <QListWidget>
#include <QLabel>
#include <QPushButton>
#include <QMenu>
#include <QStackedWidget>
#include <QMessageBox>

namespace ruby::panels {

ObjectScriptsDialog::ObjectScriptsDialog(QWidget* parent, av::SceneObject& object, const std::string& object_display_name)
    : QDialog(parent)
    , m_object(object)
    , m_object_name(object_display_name)
{
    setWindowTitle(QString("Scripts — %1").arg(QString::fromStdString(m_object_name)));
    resize(980, 640);
    setStyleSheet(
        "QDialog { background: #16181d; color: #d7dae0; font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif; }"
        "QSplitter::handle { background: #262a33; width: 2px; }"
    );

    auto* main_lay = new QVBoxLayout(this);
    main_lay->setContentsMargins(12, 12, 12, 12);
    main_lay->setSpacing(10);

    // ── Header info banner ──
    auto* header = new QWidget(this);
    auto* h_lay = new QHBoxLayout(header);
    h_lay->setContentsMargins(0, 0, 0, 0);
    h_lay->setSpacing(10);

    auto* title_lbl = new QLabel(QString("📜 Scripts attached to <b>%1</b>").arg(QString::fromStdString(m_object_name)), header);
    title_lbl->setStyleSheet("font-size: 13px; color: #ffffff;");
    h_lay->addWidget(title_lbl);

    m_count_badge = new QLabel(header);
    m_count_badge->setStyleSheet("background: #2563eb; color: #ffffff; border-radius: 9px; padding: 1px 7px; font-size: 10px; font-weight: 700;");
    h_lay->addWidget(m_count_badge);

    if (!m_object.template_name.empty()) {
        auto* tmpl_lbl = new QLabel(QString("Template: %1").arg(QString::fromStdString(m_object.template_name)), header);
        tmpl_lbl->setStyleSheet("font-size: 11px; color: #8a909c; background: #1e2128; border: 1px solid #2f343f; border-radius: 3px; padding: 2px 6px;");
        h_lay->addWidget(tmpl_lbl);
    }
    h_lay->addStretch();

    // Toolbar buttons in header
    m_attach_btn = new QPushButton("+ Attach Script…", header);
    m_attach_btn->setFixedHeight(24);
    m_attach_btn->setStyleSheet(
        "QPushButton { background: #1e293b; color: #38bdf8; border: 1px solid #0284c7; border-radius: 3px; padding: 2px 10px; font-size: 11px; font-weight: 600; }"
        "QPushButton:hover { background: #0284c7; color: #ffffff; }"
    );
    connect(m_attach_btn, &QPushButton::clicked, this, &ObjectScriptsDialog::on_attach_script_clicked);
    h_lay->addWidget(m_attach_btn);

    m_snippet_btn = new QPushButton("Insert Snippet ▾", header);
    m_snippet_btn->setFixedHeight(24);
    m_snippet_btn->setStyleSheet(
        "QPushButton { background: #1e2128; color: #d7dae0; border: 1px solid #2f343f; border-radius: 3px; padding: 2px 10px; font-size: 11px; }"
        "QPushButton:hover { background: #2f343f; color: #ffffff; }"
    );
    connect(m_snippet_btn, &QPushButton::clicked, this, &ObjectScriptsDialog::on_insert_snippet_clicked);
    h_lay->addWidget(m_snippet_btn);

    m_remove_btn = new QPushButton("✕ Remove", header);
    m_remove_btn->setFixedHeight(24);
    m_remove_btn->setStyleSheet(
        "QPushButton { background: #1e2128; color: #f87171; border: 1px solid #7f1d1d; border-radius: 3px; padding: 2px 10px; font-size: 11px; }"
        "QPushButton:hover { background: #991b1b; color: #ffffff; }"
        "QPushButton:disabled { background: #1a1c23; color: #475569; border-color: #334155; }"
    );
    connect(m_remove_btn, &QPushButton::clicked, this, &ObjectScriptsDialog::on_remove_script_clicked);
    h_lay->addWidget(m_remove_btn);

    main_lay->addWidget(header);

    // ── Center Splitter: List on Left, IDE / Empty on Right ──
    auto* splitter = new QSplitter(Qt::Horizontal, this);

    // Left container
    auto* left_pane = new QWidget(splitter);
    auto* left_lay = new QVBoxLayout(left_pane);
    left_lay->setContentsMargins(0, 0, 0, 0);
    left_lay->setSpacing(6);

    auto* list_header = new QLabel("SCRIPT HOOKS", left_pane);
    list_header->setStyleSheet("color: #8a909c; font-size: 10px; font-weight: 700; letter-spacing: 0.5px; padding-left: 2px;");
    left_lay->addWidget(list_header);

    m_list = new QListWidget(left_pane);
    m_list->setStyleSheet(
        "QListWidget { background: #1a1c23; border: 1px solid #2f343f; border-radius: 4px; padding: 4px; outline: none; }"
        "QListWidget::item { padding: 8px 10px; border-radius: 4px; margin-bottom: 3px; color: #d7dae0; font-size: 11px; }"
        "QListWidget::item:selected { background: #22354c; color: #60a5fa; font-weight: 600; border: 1px solid #1d4ed8; }"
        "QListWidget::item:hover:!selected { background: #222630; }"
    );
    left_lay->addWidget(m_list);
    splitter->addWidget(left_pane);

    // Right container: Stacked widget (Editor view or Empty-state card)
    m_right_stack = new QStackedWidget(splitter);

    // ── Editor Page ──
    m_editor_widget = new QWidget(m_right_stack);
    auto* ed_lay = new QVBoxLayout(m_editor_widget);
    ed_lay->setContentsMargins(0, 0, 0, 0);
    ed_lay->setSpacing(6);

    m_banner_label = new QLabel(m_editor_widget);
    m_banner_label->setStyleSheet(
        "background: #1e2128; border: 1px solid #2f343f; border-radius: 4px; padding: 6px 10px; font-size: 11px; color: #d7dae0;"
    );
    ed_lay->addWidget(m_banner_label);

    m_ide = new ruby::editor::ScriptIDEWidget(m_editor_widget);
    ed_lay->addWidget(m_ide, 1);

    m_right_stack->addWidget(m_editor_widget);

    // ── Empty-State Page ──
    m_empty_widget = new QWidget(m_right_stack);
    auto* emp_lay = new QVBoxLayout(m_empty_widget);
    emp_lay->setContentsMargins(20, 40, 20, 40);
    emp_lay->setAlignment(Qt::AlignCenter);

    auto* emp_box = new QWidget(m_empty_widget);
    emp_box->setStyleSheet("background: #1a1c23; border: 1px dashed #3a404d; border-radius: 8px; padding: 24px;");
    auto* emp_box_lay = new QVBoxLayout(emp_box);
    emp_box_lay->setAlignment(Qt::AlignCenter);
    emp_box_lay->setSpacing(12);

    auto* emp_icon = new QLabel("📜", emp_box);
    emp_icon->setStyleSheet("font-size: 32px;");
    emp_icon->setAlignment(Qt::AlignCenter);
    emp_box_lay->addWidget(emp_icon);

    auto* emp_title = new QLabel("No Lua Scripts Attached Yet", emp_box);
    emp_title->setStyleSheet("font-size: 14px; font-weight: 700; color: #ffffff;");
    emp_title->setAlignment(Qt::AlignCenter);
    emp_box_lay->addWidget(emp_title);

    auto* emp_desc = new QLabel("Attach a Lua trigger hook to run script logic when this object interacts in the scene.", emp_box);
    emp_desc->setStyleSheet("font-size: 11px; color: #8a909c;");
    emp_desc->setAlignment(Qt::AlignCenter);
    emp_box_lay->addWidget(emp_desc);

    auto* emp_btn_lay = new QHBoxLayout();
    emp_btn_lay->setSpacing(8);

    auto* btn_onload = new QPushButton("⚡ Attach OnLoad Script", emp_box);
    btn_onload->setStyleSheet("background: #2563eb; color: #ffffff; font-weight: 600; border: none; border-radius: 4px; padding: 6px 14px; font-size: 11px;");
    connect(btn_onload, &QPushButton::clicked, this, [this]() {
        attach_script_hook(-1, "Object", 10, "OnLoad", "local self = ...;\nprint('OnLoad: ' .. (self and self.identifier or 'unknown'))\n");
    });
    emp_btn_lay->addWidget(btn_onload);

    auto* btn_oncollide = new QPushButton("💥 Attach OnCollide Script", emp_box);
    btn_oncollide->setStyleSheet("background: #1e293b; color: #38bdf8; border: 1px solid #0284c7; border-radius: 4px; padding: 6px 14px; font-size: 11px;");
    connect(btn_oncollide, &QPushButton::clicked, this, [this]() {
        attach_script_hook(-1, "CollisionShape", 9, "OnCollide", "local self, target = ...;\nprint('OnCollide with: ' .. (target and target.identifier or 'unknown'))\n");
    });
    emp_btn_lay->addWidget(btn_oncollide);

    emp_box_lay->addLayout(emp_btn_lay);
    emp_lay->addWidget(emp_box);

    m_right_stack->addWidget(m_empty_widget);

    splitter->addWidget(m_right_stack);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    splitter->setSizes({260, 700});

    main_lay->addWidget(splitter, 1);

    // ── Bottom Action Bar ──
    auto* bottom_bar = new QWidget(this);
    auto* b_lay = new QHBoxLayout(bottom_bar);
    b_lay->setContentsMargins(0, 4, 0, 0);
    b_lay->setSpacing(8);

    m_save_btn = new QPushButton("Save Changes", bottom_bar);
    m_save_btn->setFixedHeight(26);
    m_save_btn->setStyleSheet(
        "QPushButton { background: #2563eb; color: #ffffff; border: 1px solid #1d4ed8; border-radius: 4px; padding: 3px 18px; font-size: 11px; font-weight: 600; }"
        "QPushButton:hover { background: #3b82f6; }"
        "QPushButton:disabled { background: #2a2e39; color: #6b7280; border-color: #374151; }"
    );
    connect(m_save_btn, &QPushButton::clicked, this, &ObjectScriptsDialog::on_save_clicked);
    b_lay->addWidget(m_save_btn);

    auto* close_btn = new QPushButton("Close", bottom_bar);
    close_btn->setFixedHeight(26);
    close_btn->setStyleSheet(
        "QPushButton { background: #2f343f; color: #d7dae0; border: 1px solid #3a404d; border-radius: 4px; padding: 3px 16px; font-size: 11px; }"
        "QPushButton:hover { background: #3a404d; color: #ffffff; }"
    );
    connect(close_btn, &QPushButton::clicked, this, &QDialog::accept);
    b_lay->addWidget(close_btn);

    b_lay->addStretch();
    main_lay->addWidget(bottom_bar);

    connect(m_list, &QListWidget::currentRowChanged, this, &ObjectScriptsDialog::on_script_selected);

    collect_scripts();
    refresh_script_list();
}

void ObjectScriptsDialog::collect_scripts() {
    m_scripts.clear();

    // 1. SceneObject OnLoad script (field 10)
    if (!m_object.onload.empty()) {
        ScriptItemInfo info;
        info.component_index = -1;
        info.component_name = "Object";
        info.field_name = "OnLoad";
        info.field_number = 10;
        info.source = av::scene_program_source(m_object.onload);
        info.is_inherited = false;
        m_scripts.push_back(info);
    }

    // 2. Scripts in local components
    for (size_t ci = 0; ci < m_object.components.size(); ++ci) {
        const auto& comp = m_object.components[ci];
        std::string cname = comp.type_name.empty() ? av::scene_component_class_name(comp) : comp.type_name;
        if (cname.empty()) cname = "Component #" + std::to_string(ci);

        auto fields = av::scene_component_fields(comp);
        for (const auto& f : fields) {
            const bool is_prog = (f.is_message && f.class_name == "Program") ||
                                 !av::scene_program_source(f.bytes_value).empty() ||
                                 (f.wire_type == proto::WIRE_LEN && (f.field_number == 9 || f.field_number == 10 || f.field_number == 12));
            if (is_prog) {
                ScriptItemInfo info;
                info.component_index = static_cast<int>(ci);
                info.component_name = cname;
                info.component_type_id = comp.type_id;
                std::string fname = f.name;
                if (fname.empty() || fname.rfind("Field", 0) == 0) {
                    if (f.field_number == 9) fname = "OnCollide";
                    else if (f.field_number == 10) fname = "OnCollisionEnd";
                    else if (f.field_number == 12) fname = "OnReceiveDamage";
                    else if (f.field_number == 3) fname = "OnCollect";
                    else fname = "Field #" + std::to_string(f.field_number);
                }
                info.field_name = fname;
                info.field_number = f.field_number;
                info.source = av::scene_program_source(f.bytes_value);
                info.is_inherited = false;
                m_scripts.push_back(info);
            }
        }
    }

    // 3. If local components had no scripts, check inherited components
    if (m_object.components.empty() && !m_object.resolved_components.empty()) {
        for (size_t ci = 0; ci < m_object.resolved_components.size(); ++ci) {
            const auto& comp = m_object.resolved_components[ci];
            std::string cname = comp.type_name.empty() ? av::scene_component_class_name(comp) : comp.type_name;
            if (cname.empty()) cname = "Component #" + std::to_string(ci);

            auto fields = av::scene_component_fields(comp);
            for (const auto& f : fields) {
                const bool is_prog = (f.is_message && f.class_name == "Program") ||
                                     !av::scene_program_source(f.bytes_value).empty() ||
                                     (f.wire_type == proto::WIRE_LEN && (f.field_number == 9 || f.field_number == 10 || f.field_number == 12));
                if (is_prog) {
                    ScriptItemInfo info;
                    info.component_index = static_cast<int>(ci);
                    info.component_name = cname;
                    info.component_type_id = comp.type_id;
                    std::string fname = f.name;
                    if (fname.empty() || fname.rfind("Field", 0) == 0) {
                        if (f.field_number == 9) fname = "OnCollide";
                        else if (f.field_number == 10) fname = "OnCollisionEnd";
                        else if (f.field_number == 12) fname = "OnReceiveDamage";
                        else if (f.field_number == 3) fname = "OnCollect";
                        else fname = "Field #" + std::to_string(f.field_number);
                    }
                    info.field_name = fname;
                    info.field_number = f.field_number;
                    info.source = av::scene_program_source(f.bytes_value);
                    info.is_inherited = true;
                    m_scripts.push_back(info);
                }
            }
        }
    }
}

void ObjectScriptsDialog::refresh_script_list() {
    m_list->clear();
    m_count_badge->setText(QString::number(m_scripts.size()));

    for (size_t i = 0; i < m_scripts.size(); ++i) {
        const auto& s = m_scripts[i];
        QString icon = "📜 ";
        if (s.field_name == "OnLoad") icon = "⚡ ";
        else if (s.field_name == "OnCollide") icon = "💥 ";
        else if (s.field_name == "OnCollisionEnd") icon = "🏁 ";
        else if (s.field_name == "OnReceiveDamage") icon = "🛡️ ";
        else if (s.field_name == "OnCollect") icon = "💎 ";

        QString title;
        if (s.component_index == -1) {
            title = icon + "OnLoad (Object)";
        } else {
            title = QString("%1%2 ‣ %3").arg(icon).arg(QString::fromStdString(s.component_name)).arg(QString::fromStdString(s.field_name));
        }
        if (s.is_inherited) title += " [inherited]";

        auto* item = new QListWidgetItem(title, m_list);
        if (s.is_inherited) item->setForeground(QBrush(QColor(0x8a, 0x90, 0x9c)));
        else item->setForeground(QBrush(QColor(0x60, 0xa5, 0xfa)));
    }

    update_empty_state();
}

void ObjectScriptsDialog::update_empty_state() {
    if (m_scripts.empty()) {
        m_right_stack->setCurrentWidget(m_empty_widget);
        m_save_btn->setEnabled(false);
        m_remove_btn->setEnabled(false);
        m_snippet_btn->setEnabled(false);
        m_current_row = -1;
    } else {
        m_right_stack->setCurrentWidget(m_editor_widget);
        m_save_btn->setEnabled(true);
        m_snippet_btn->setEnabled(true);
        if (m_current_row < 0 || m_current_row >= static_cast<int>(m_scripts.size())) {
            m_list->setCurrentRow(0);
        } else {
            m_list->setCurrentRow(m_current_row);
        }
    }
}

void ObjectScriptsDialog::save_current_ide_text() {
    if (m_current_row < 0 || m_current_row >= static_cast<int>(m_scripts.size())) return;
    auto& item = m_scripts[m_current_row];
    if (item.is_inherited) return;

    std::string new_src = m_ide->toPlainText().toStdString();
    if (new_src == item.source) return;

    item.source = new_src;
    item.modified = true;

    if (item.component_index == -1) {
        // Object OnLoad
        std::string err;
        av::scene_set_program_source(m_object.onload, item.source, &err);
        m_modified = true;
    } else if (item.component_index >= 0 && item.component_index < static_cast<int>(m_object.components.size())) {
        auto& comp = m_object.components[item.component_index];
        auto fields = av::scene_component_fields(comp);
        for (auto& f : fields) {
            if (f.field_number == item.field_number) {
                std::string new_bytes = f.bytes_value;
                std::string err;
                av::scene_set_program_source(new_bytes, item.source, &err);
                f.bytes_value = std::move(new_bytes);
                f.is_message = true;
                f.class_name = "Program";
                av::scene_set_component_field(comp, f);
                m_modified = true;
                break;
            }
        }
    }
}

void ObjectScriptsDialog::on_script_selected(int row) {
    if (row < 0 || row >= static_cast<int>(m_scripts.size())) return;

    if (m_current_row >= 0 && m_current_row < static_cast<int>(m_scripts.size())) {
        save_current_ide_text();
    }

    m_current_row = row;
    const auto& s = m_scripts[row];

    QString banner;
    if (s.component_index == -1) {
        banner = QString("<b>Target:</b> Object &nbsp;|&nbsp; <b>Hook:</b> OnLoad &nbsp;|&nbsp; <b>Parameters:</b> (self)");
    } else {
        QString params = "(self)";
        if (s.field_name == "OnCollide" || s.field_name == "OnCollisionEnd") params = "(self, target)";
        else if (s.field_name == "OnReceiveDamage") params = "(self, damage, attacker)";
        else if (s.field_name == "OnCollect") params = "(self, collector)";

        banner = QString("<b>Component:</b> <span style='color: #60a5fa;'>%1</span> &nbsp;|&nbsp; <b>Hook:</b> %2 &nbsp;|&nbsp; <b>Parameters:</b> %3")
                     .arg(QString::fromStdString(s.component_name))
                     .arg(QString::fromStdString(s.field_name))
                     .arg(params);
    }

    if (s.is_inherited) {
        banner += " &nbsp;|&nbsp; <span style='color: #f59e0b;'>⚠️ Inherited from template (Read-Only)</span>";
        m_ide->setReadOnly(true);
        m_save_btn->setEnabled(false);
        m_remove_btn->setEnabled(false);
        m_snippet_btn->setEnabled(false);
    } else {
        m_ide->setReadOnly(false);
        m_save_btn->setEnabled(true);
        m_remove_btn->setEnabled(true);
        m_snippet_btn->setEnabled(true);
    }
    m_banner_label->setText(banner);

    QString buffer_name = QString::fromStdString(s.field_name.empty() ? "script" : s.field_name) + ".lua";
    m_ide->load_buffer(QString::fromStdString(s.source), buffer_name, "lua");
}

void ObjectScriptsDialog::on_save_clicked() {
    save_current_ide_text();
    QMessageBox::information(this, "Scripts Saved", "Script changes saved successfully to object.");
}

void ObjectScriptsDialog::on_attach_script_clicked() {
    QMenu menu(this);
    menu.setStyleSheet("QMenu { background: #1e2128; color: #d7dae0; border: 1px solid #3a404d; } QMenu::item:selected { background: #2563eb; color: #ffffff; }");

    menu.addAction("⚡ Object: OnLoad", this, [this]() {
        attach_script_hook(-1, "Object", 10, "OnLoad", "local self = ...;\nprint('OnLoad: ' .. (self and self.identifier or 'unknown'))\n");
    });

    // Check if CollisionShape exists or add to first one
    int col_idx = -1;
    for (size_t i = 0; i < m_object.components.size(); ++i) {
        if (m_object.components[i].type_name == "CollisionShape") {
            col_idx = static_cast<int>(i);
            break;
        }
    }

    menu.addSeparator();
    auto* col_menu = menu.addMenu("💥 CollisionShape Hooks");
    col_menu->setStyleSheet("QMenu { background: #1e2128; color: #d7dae0; border: 1px solid #3a404d; } QMenu::item:selected { background: #2563eb; color: #ffffff; }");

    col_menu->addAction("OnCollide (Tag 9)", this, [this, col_idx]() {
        attach_script_hook(col_idx, "CollisionShape", 9, "OnCollide", "local self, target = ...;\nprint('OnCollide with: ' .. (target and target.identifier or 'unknown'))\n");
    });
    col_menu->addAction("OnCollisionEnd (Tag 10)", this, [this, col_idx]() {
        attach_script_hook(col_idx, "CollisionShape", 10, "OnCollisionEnd", "local self, target = ...;\nprint('OnCollisionEnd with: ' .. (target and target.identifier or 'unknown'))\n");
    });
    col_menu->addAction("OnReceiveDamage (Tag 12)", this, [this, col_idx]() {
        attach_script_hook(col_idx, "CollisionShape", 12, "OnReceiveDamage", "local self, damage, attacker = ...;\nprint('OnReceiveDamage: ' .. tostring(damage))\n");
    });

    menu.exec(QCursor::pos());
}

void ObjectScriptsDialog::attach_script_hook(int component_idx, const std::string& comp_name, uint32_t field_num,
                                             const std::string& hook_name, const std::string& starter_code) {
    save_current_ide_text();

    if (component_idx == -1 && comp_name == "Object") {
        // Object OnLoad
        std::string err;
        av::scene_set_program_source(m_object.onload, starter_code, &err);
        m_modified = true;
    } else {
        // Component hook (e.g. CollisionShape)
        int target_comp = component_idx;
        if (target_comp < 0) {
            // Find or create CollisionShape component
            for (size_t i = 0; i < m_object.components.size(); ++i) {
                if (m_object.components[i].type_name == comp_name) {
                    target_comp = static_cast<int>(i);
                    break;
                }
            }
            if (target_comp < 0) {
                // Materialize a CollisionShape component
                av::SceneComponent col_comp;
                col_comp.type_name = comp_name;
                col_comp.type_id = 101;
                col_comp.payload_field = 120;
                proto::Writer w;
                w.write_string_field(1, comp_name);
                w.write_varint_field(2, 101);
                proto::Writer payload;
                payload.write_varint_field(1, 0); // shape type
                w.write_nested_field(120, payload);
                col_comp.raw_data = w.to_string();
                m_object.components.push_back(std::move(col_comp));
                target_comp = static_cast<int>(m_object.components.size() - 1);
            }
        }

        std::string prog_bytes;
        std::string err;
        av::scene_set_program_source(prog_bytes, starter_code, &err);

        av::SceneComponentField f;
        f.field_number = field_num;
        f.wire_type = proto::WIRE_LEN;
        f.name = hook_name;
        f.class_name = "Program";
        f.is_message = true;
        f.bytes_value = std::move(prog_bytes);
        f.payload_field = m_object.components[target_comp].payload_field >= 50 ? m_object.components[target_comp].payload_field : 120;

        av::scene_set_component_field(m_object.components[target_comp], f);
        m_modified = true;
    }

    collect_scripts();
    refresh_script_list();

    // Select the new script
    focus_script(hook_name);
}

void ObjectScriptsDialog::on_remove_script_clicked() {
    if (m_current_row < 0 || m_current_row >= static_cast<int>(m_scripts.size())) return;
    const auto& s = m_scripts[m_current_row];
    if (s.is_inherited) return;

    auto ans = QMessageBox::question(this, "Remove Script",
                                     QString("Are you sure you want to remove the '%1' script?").arg(QString::fromStdString(s.field_name)),
                                     QMessageBox::Yes | QMessageBox::No);
    if (ans != QMessageBox::Yes) return;

    if (s.component_index == -1) {
        m_object.onload.clear();
        m_modified = true;
    } else if (s.component_index >= 0 && s.component_index < static_cast<int>(m_object.components.size())) {
        auto& comp = m_object.components[s.component_index];
        // Strip field from payload
        try {
            proto::Reader wr(comp.raw_data);
            std::vector<proto::Field> wfields = wr.read_all();
            for (auto& wf : wfields) {
                if (wf.field_number >= 50 && wf.wire_type == proto::WIRE_LEN) {
                    proto::Reader pr(wf.bytes_val);
                    std::vector<proto::Field> pfields = pr.read_all();
                    std::vector<proto::Field> kept;
                    for (const auto& pf : pfields) {
                        if (pf.field_number != s.field_number) kept.push_back(pf);
                    }
                    proto::Writer pw;
                    for (const auto& k : kept) pw.write_field(k);
                    wf.bytes_val = pw.to_string();
                }
            }
            proto::Writer final_w;
            for (const auto& wf : wfields) final_w.write_field(wf);
            comp.raw_data = final_w.to_string();
            m_modified = true;
        } catch (...) {}
    }

    collect_scripts();
    refresh_script_list();
}

void ObjectScriptsDialog::on_insert_snippet_clicked() {
    QMenu menu(this);
    menu.setStyleSheet("QMenu { background: #1e2128; color: #d7dae0; border: 1px solid #3a404d; } QMenu::item:selected { background: #2563eb; color: #ffffff; }");

    menu.addAction("Log Debug Message", this, [this]() {
        if (m_ide) m_ide->insertPlainText("\nprint('Triggered on: ' .. tostring(self))\n");
    });
    menu.addAction("Damage Target / Player", this, [this]() {
        if (m_ide) m_ide->insertPlainText("\nif target and target.damage then\n    target:damage(1, self)\nend\n");
    });
    menu.addAction("Teleport Player (Portal)", this, [this]() {
        if (m_ide) m_ide->insertPlainText("\nif target and target.is_player then\n    game:load_scene('destination.scene')\nend\n");
    });
    menu.addAction("Play Sound Effect", this, [this]() {
        if (m_ide) m_ide->insertPlainText("\ngame:play_sound('chest_open')\n");
    });
    menu.addAction("Destroy / Despawn Self", this, [this]() {
        if (m_ide) m_ide->insertPlainText("\nif self.destroy then\n    self:destroy()\nend\n");
    });

    menu.exec(QCursor::pos());
}

void ObjectScriptsDialog::focus_script(const std::string& field_name) {
    for (int i = 0; i < static_cast<int>(m_scripts.size()); ++i) {
        if (m_scripts[i].field_name == field_name) {
            if (m_list) {
                m_list->setCurrentRow(i);
            }
            break;
        }
    }
}

void ObjectScriptsDialog::done(int r) {
    if (r == QDialog::Accepted) {
        save_current_ide_text();
    }
    QDialog::done(r);
}

} // namespace ruby::panels
