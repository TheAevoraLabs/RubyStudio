// ============================================================================
// doc_viewer_dialog.cpp — Remastered Engine Catalog & Documentation Viewer
// ============================================================================

#include "doc_viewer_dialog.h"
#include "../database/engine_catalog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QFile>
#include <QShortcut>
#include <QKeySequence>
#include <QClipboard>
#include <QApplication>
#include <QSet>
#include <unordered_map>

namespace ruby::editor {

DocViewerDialog::DocViewerDialog(QWidget* parent, Qt::WindowFlags flags) : QWidget(parent, flags) {
    setWindowTitle(QStringLiteral("RubyGX Engine Intelligence & Documentation"));
    resize(1180, 780);

    setup_ui();
    populate_filters();
    populate_doc_tree();
    rebuild_lists();

}

void DocViewerDialog::setup_ui() {
    auto* main_layout = new QVBoxLayout(this);
    main_layout->setContentsMargins(8, 8, 8, 8);
    main_layout->setSpacing(6);

    auto* top_bar = new QHBoxLayout();
    m_current_title_label = new QLabel(QStringLiteral("Engine Catalog"), this);
    m_current_title_label->setTextFormat(Qt::PlainText);
    m_current_title_label->setProperty("role", "settingHeading");
    m_current_title_label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    top_bar->addWidget(m_current_title_label, 1);

    m_catalog_stats_label = new QLabel(this);
    m_catalog_stats_label->setProperty("role", "muted");
    const auto& cat = ruby::database::EngineCatalog::instance();
    if (cat.is_loaded()) {
        m_catalog_stats_label->setText(
            QStringLiteral("v%1 | %2 Lua APIs | %3 Events | %4 C++ SDK | %5 Components | %6 Enums")
                .arg(QString::fromStdString(cat.catalog_version()))
                .arg(cat.lua_apis().size())
                .arg(cat.lua_events().size())
                .arg(cat.cpp_plugins().size())
                .arg(cat.components().size())
                .arg(cat.enums().size()));
    } else {
        m_catalog_stats_label->setText(QStringLiteral("Catalog resource unavailable"));
    }
    main_layout->addWidget(m_catalog_stats_label);

    m_copy_example_btn = new QPushButton(QStringLiteral("Copy Example"), this);
    m_copy_example_btn->setAutoDefault(false);
    m_copy_example_btn->setEnabled(false);
    connect(m_copy_example_btn, &QPushButton::clicked, this, &DocViewerDialog::copy_current_example);
    top_bar->addWidget(m_copy_example_btn);

    auto* zoom_out_btn = new QPushButton(QStringLiteral("A-"), this);
    zoom_out_btn->setAutoDefault(false);
    zoom_out_btn->setProperty("role", "compact");
    zoom_out_btn->setAccessibleName(tr("Decrease text size"));
    zoom_out_btn->setToolTip(tr("Decrease text size"));
    connect(zoom_out_btn, &QPushButton::clicked, this, &DocViewerDialog::zoom_out);
    auto* zoom_reset_btn = new QPushButton(QStringLiteral("100%"), this);
    zoom_reset_btn->setAutoDefault(false);
    zoom_reset_btn->setProperty("role", "compact");
    zoom_reset_btn->setAccessibleName(tr("Reset text size"));
    zoom_reset_btn->setToolTip(tr("Reset text size"));
    connect(zoom_reset_btn, &QPushButton::clicked, this, &DocViewerDialog::reset_zoom);
    auto* zoom_in_btn = new QPushButton(QStringLiteral("A+"), this);
    zoom_in_btn->setAutoDefault(false);
    zoom_in_btn->setProperty("role", "compact");
    zoom_in_btn->setAccessibleName(tr("Increase text size"));
    zoom_in_btn->setToolTip(tr("Increase text size"));
    connect(zoom_in_btn, &QPushButton::clicked, this, &DocViewerDialog::zoom_in);

    top_bar->addWidget(zoom_out_btn);
    top_bar->addWidget(zoom_reset_btn);
    top_bar->addWidget(zoom_in_btn);
    main_layout->addLayout(top_bar);

    auto* splitter = new QSplitter(Qt::Horizontal, this);

    // Left Panel: Search + Filters + Tabs
    auto* left_panel = new QWidget(splitter);
    left_panel->setMinimumWidth(290);
    auto* left_layout = new QVBoxLayout(left_panel);
    left_layout->setContentsMargins(0, 0, 0, 0);
    left_layout->setSpacing(6);

    m_search_box = new QLineEdit(left_panel);
    m_search_box->setPlaceholderText(QStringLiteral("Search symbol, description, or alias..."));
    m_search_box->setClearButtonEnabled(true);
    connect(m_search_box, &QLineEdit::textChanged, this, &DocViewerDialog::on_search_text_changed);
    left_layout->addWidget(m_search_box);

    auto* filter_row = new QHBoxLayout();
    m_context_filter = new QComboBox(left_panel);
    m_category_filter = new QComboBox(left_panel);
    connect(m_context_filter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &DocViewerDialog::on_filter_changed);
    connect(m_category_filter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &DocViewerDialog::on_filter_changed);
    filter_row->addWidget(m_context_filter, 1);
    filter_row->addWidget(m_category_filter, 1);
    left_layout->addLayout(filter_row);

    m_tabs = new QTabWidget(left_panel);
    m_lua_list = new QListWidget(m_tabs);
    m_cpp_list = new QListWidget(m_tabs);
    m_comp_list = new QListWidget(m_tabs);
    m_doc_tree = new QTreeWidget(m_tabs);
    m_doc_tree->setHeaderHidden(true);

    m_tabs->addTab(m_lua_list, QStringLiteral("Lua"));
    m_tabs->addTab(m_cpp_list, tr("C++"));
    m_tabs->addTab(m_comp_list, tr("Components"));
    m_tabs->addTab(m_doc_tree, QStringLiteral("Guides"));
    left_layout->addWidget(m_tabs, 1);

    connect(m_tabs, &QTabWidget::currentChanged, this, &DocViewerDialog::on_tab_changed);
    connect(m_lua_list, &QListWidget::currentItemChanged, this, &DocViewerDialog::on_lua_item_selected);
    connect(m_cpp_list, &QListWidget::currentItemChanged, this, &DocViewerDialog::on_cpp_item_selected);
    connect(m_comp_list, &QListWidget::currentItemChanged, this, &DocViewerDialog::on_comp_item_selected);
    connect(m_doc_tree, &QTreeWidget::currentItemChanged, this, &DocViewerDialog::on_guide_item_selected);

    splitter->addWidget(left_panel);

    // Right Panel
    m_markdown_view = new QTextBrowser(splitter);
    m_markdown_view->setOpenExternalLinks(true);
    m_markdown_view->setObjectName(QStringLiteral("EngineDocBody"));
    splitter->addWidget(m_markdown_view);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);
    splitter->setSizes({ 330, 510 });
    main_layout->addWidget(splitter, 1);

    auto* sc_in = new QShortcut(QKeySequence::ZoomIn, this);
    connect(sc_in, &QShortcut::activated, this, &DocViewerDialog::zoom_in);
    sc_in->setContext(Qt::WidgetWithChildrenShortcut);
    auto* sc_out = new QShortcut(QKeySequence::ZoomOut, this);
    connect(sc_out, &QShortcut::activated, this, &DocViewerDialog::zoom_out);
    sc_out->setContext(Qt::WidgetWithChildrenShortcut);
    auto* sc_reset = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_0), this);
    sc_reset->setContext(Qt::WidgetWithChildrenShortcut);
    connect(sc_reset, &QShortcut::activated, this, &DocViewerDialog::reset_zoom);
}

void DocViewerDialog::populate_filters() {
    m_context_filter->clear();
    m_context_filter->addItem(QStringLiteral("All Contexts"), QString());
    m_context_filter->addItem(QStringLiteral("Scene Lua"), QStringLiteral("scene_lua"));
    m_context_filter->addItem(QStringLiteral("Mod Lua"), QStringLiteral("mod_lua"));
    m_context_filter->addItem(QStringLiteral("Shared Mod/Scene"), QStringLiteral("shared_mod_scene"));
    m_context_filter->addItem(QStringLiteral("Console Only"), QStringLiteral("console_only"));

    m_category_filter->clear();
    m_category_filter->addItem(tr("All Categories"), QString());
    const auto& cat = ruby::database::EngineCatalog::instance();
    for (const auto& rec : cat.lua_receivers()) {
        m_category_filter->addItem(QString::fromStdString(rec), QString::fromStdString(rec));
    }
}

void DocViewerDialog::rebuild_lists() {
    const QString query = m_search_box ? m_search_box->text().trimmed() : QString();
    const QString ctxFilter = m_context_filter ? m_context_filter->currentData().toString() : QString();
    const QString catFilter = m_category_filter ? m_category_filter->currentData().toString() : QString();
    const auto& cat = ruby::database::EngineCatalog::instance();

    // 1. Lua APIs
    m_lua_list->clear();
    for (size_t i = 0; i < cat.lua_apis().size(); ++i) {
        const auto& api = cat.lua_apis()[i];
        if (!ctxFilter.isEmpty() && QString::fromStdString(api.context) != ctxFilter) continue;
        if (!catFilter.isEmpty() && QString::fromStdString(api.receiver) != catFilter) continue;
        const QString full = QString::fromStdString(api.full_name);
        const QString desc = QString::fromStdString(api.summary + " " + api.description);
        if (!query.isEmpty() && !full.contains(query, Qt::CaseInsensitive) &&
            !desc.contains(query, Qt::CaseInsensitive)) {
            continue;
        }
        auto* item = new QListWidgetItem(full, m_lua_list);
        item->setData(Qt::UserRole, static_cast<qulonglong>(i));
    }

    // 2. C++ Plugins
    m_cpp_list->clear();
    for (size_t i = 0; i < cat.cpp_plugins().size(); ++i) {
        const auto& cpp = cat.cpp_plugins()[i];
        const QString name = QString::fromStdString(cpp.name);
        const QString ns = QString::fromStdString(cpp.ns);
        const QString desc = QString::fromStdString(cpp.summary + " " + cpp.description + " " + cpp.signature);
        if (!query.isEmpty() && !name.contains(query, Qt::CaseInsensitive) &&
            !ns.contains(query, Qt::CaseInsensitive) && !desc.contains(query, Qt::CaseInsensitive)) {
            continue;
        }
        auto* item = new QListWidgetItem(QStringLiteral("%1 (%2)").arg(name, ns), m_cpp_list);
        item->setData(Qt::UserRole, static_cast<qulonglong>(i));
    }

    // 3. FileRift Components
    m_comp_list->clear();
    for (size_t i = 0; i < cat.components().size(); ++i) {
        const auto& comp = cat.components()[i];
        const QString sname = QString::fromStdString(comp.short_name);
        const QString cname = QString::fromStdString(comp.class_name);
        const QString desc = QString::fromStdString(comp.summary + " " + comp.description);
        bool matches = query.isEmpty() || sname.contains(query, Qt::CaseInsensitive) ||
                       cname.contains(query, Qt::CaseInsensitive) || desc.contains(query, Qt::CaseInsensitive);
        if (!matches) {
            for (const auto& f : comp.fields) {
                if (QString::fromStdString(f.name).contains(query, Qt::CaseInsensitive)) {
                    matches = true;
                    break;
                }
            }
        }
        if (!matches) continue;
        auto* item = new QListWidgetItem(QStringLiteral("%1  (%2)").arg(sname, cname), m_comp_list);
        item->setData(Qt::UserRole, static_cast<qulonglong>(i));
    }
    on_tab_changed(m_tabs->currentIndex());
}

void DocViewerDialog::search_symbol(const QString& query) {
    if (m_search_box) m_search_box->setText(query);
}

void DocViewerDialog::on_search_text_changed(const QString&) {
    rebuild_lists();
}

void DocViewerDialog::on_filter_changed() {
    rebuild_lists();
}

void DocViewerDialog::on_tab_changed(int index) {
    if (index == 3) {
        if (auto* guide = m_doc_tree->currentItem()) on_guide_item_selected(guide, nullptr);
        else show_html_detail(tr("Guides"), tr("Choose a guide to read."), {});
        return;
    }
    QListWidget* list = index == 0 ? m_lua_list : (index == 1 ? m_cpp_list : m_comp_list);
    if (list->count() == 0) {
        show_html_detail(tr("No matches"), tr("Try another search or clear the filters."), {});
    } else if (!list->currentItem()) {
        list->setCurrentRow(0);
    } else if (list == m_lua_list) {
        on_lua_item_selected(list->currentItem(), nullptr);
    } else if (list == m_cpp_list) {
        on_cpp_item_selected(list->currentItem(), nullptr);
    } else {
        on_comp_item_selected(list->currentItem(), nullptr);
    }
}

void DocViewerDialog::show_html_detail(const QString& title, const QString& html, const QString& example) {
    m_current_title_label->setText(title);
    m_current_title_label->setToolTip(title);
    m_current_example = example;
    m_copy_example_btn->setEnabled(!example.isEmpty());

    QString page = QStringLiteral(
        "<html><body style='font-family:sans-serif; font-size:%1pt; line-height:1.5;'>%2</body></html>")
        .arg(m_font_point_size).arg(html);
    m_markdown_view->setHtml(page);
}

void DocViewerDialog::on_lua_item_selected(QListWidgetItem* current, QListWidgetItem*) {
    if (!current || m_tabs->currentIndex() != 0) return;
    const size_t idx = static_cast<size_t>(current->data(Qt::UserRole).toULongLong());
    const auto& cat = ruby::database::EngineCatalog::instance();
    if (idx >= cat.lua_apis().size()) return;
    const auto& api = cat.lua_apis()[idx];
    show_html_detail(QString::fromStdString(api.full_name),
                     QString::fromStdString(cat.format_lua_html(api)),
                     QString::fromStdString(api.example));
}

void DocViewerDialog::on_cpp_item_selected(QListWidgetItem* current, QListWidgetItem*) {
    if (!current || m_tabs->currentIndex() != 1) return;
    const size_t idx = static_cast<size_t>(current->data(Qt::UserRole).toULongLong());
    const auto& cat = ruby::database::EngineCatalog::instance();
    if (idx >= cat.cpp_plugins().size()) return;
    const auto& cpp = cat.cpp_plugins()[idx];
    show_html_detail(QString::fromStdString(cpp.name),
                     QString::fromStdString(cat.format_cpp_html(cpp)),
                     QString::fromStdString(cpp.example));
}

void DocViewerDialog::on_comp_item_selected(QListWidgetItem* current, QListWidgetItem*) {
    if (!current || m_tabs->currentIndex() != 2) return;
    const size_t idx = static_cast<size_t>(current->data(Qt::UserRole).toULongLong());
    const auto& cat = ruby::database::EngineCatalog::instance();
    if (idx >= cat.components().size()) return;
    const auto& comp = cat.components()[idx];

    QString html = QString::fromStdString(cat.format_component_html(comp));
    if (!comp.fields.empty()) {
        html += QStringLiteral("<h3>Protobuf Schema Fields</h3><table border='1' cellspacing='0' cellpadding='4' style='width:100%;'>"
                               "<tr><th>Field</th><th>Tag</th><th>Type</th><th>Wire</th><th>Schema Default</th><th>Runtime Default</th></tr>");
        for (const auto& f : comp.fields) {
            const std::string& t = f.type_name.empty() ? f.proto_type : f.type_name;
            html += QStringLiteral("<tr><td><code>%1</code></td><td>%2</td><td><code>%3</code></td><td>%4</td><td><code>%5</code></td><td><code>%6</code></td></tr>")
                .arg(QString::fromStdString(f.name).toHtmlEscaped())
                .arg(f.tag)
                .arg(QString::fromStdString(t).toHtmlEscaped())
                .arg(QString::fromStdString(f.wire_type).toHtmlEscaped())
                .arg(QString::fromStdString(f.schema_default.empty() ? "-" : f.schema_default).toHtmlEscaped())
                .arg(QString::fromStdString(f.runtime_default.empty() ? "-" : f.runtime_default).toHtmlEscaped());
        }
        html += QStringLiteral("</table>");
    }
    if (!comp.example.empty()) {
        html += QStringLiteral("<h3>Example</h3><pre>%1</pre>")
            .arg(QString::fromStdString(comp.example).toHtmlEscaped());
    }
    show_html_detail(QString::fromStdString(comp.short_name), html, QString::fromStdString(comp.example));
}

void DocViewerDialog::copy_current_example() {
    if (!m_current_example.isEmpty() && QApplication::clipboard()) {
        QApplication::clipboard()->setText(m_current_example);
    }
}

void DocViewerDialog::populate_doc_tree() {
    m_doc_items = {
        { QStringLiteral("Generated Lua API Reference"), QStringLiteral("Generated Catalog"), QStringLiteral(":/catalog/lua_api_reference.md"), QString() },
        { QStringLiteral("Generated C++ Plugins Reference"), QStringLiteral("Generated Catalog"), QStringLiteral(":/catalog/cpp_plugins_reference.md"), QString() },
        { QStringLiteral("Generated FileRift Components Reference"), QStringLiteral("Generated Catalog"), QStringLiteral(":/catalog/filerift_components_reference.md"), QString() },
        { QStringLiteral("Engine Architecture & ECS"), QStringLiteral("Guides"), QStringLiteral(":/docs/engine_architecture.md"), QString() },
        { QStringLiteral("FileRift Asset Format Specification"), QStringLiteral("Guides"), QStringLiteral(":/docs/filerift_format_specification.md"), QString() }
    };

    m_doc_tree->clear();
    std::unordered_map<QString, QTreeWidgetItem*> category_nodes;
    for (const auto& item : m_doc_items) {
        QTreeWidgetItem* parent_node = nullptr;
        auto cat_it = category_nodes.find(item.category);
        if (cat_it == category_nodes.end()) {
            parent_node = new QTreeWidgetItem(m_doc_tree);
            parent_node->setText(0, item.category);
            parent_node->setExpanded(true);
            QFont f = parent_node->font(0);
            f.setBold(true);
            parent_node->setFont(0, f);
            category_nodes[item.category] = parent_node;
        } else {
            parent_node = cat_it->second;
        }
        auto* child = new QTreeWidgetItem(parent_node);
        child->setText(0, item.title);
        child->setData(0, Qt::UserRole, item.qrc_path);
    }
}

void DocViewerDialog::on_guide_item_selected(QTreeWidgetItem* current, QTreeWidgetItem*) {
    if (!current) return;
    const QString qrc = current->data(0, Qt::UserRole).toString();
    if (!qrc.isEmpty()) {
        m_current_title_label->setText(current->text(0));
        load_markdown(qrc);
    }
}

void DocViewerDialog::open_document(const QString& qrc_path) {
    if (m_tabs) m_tabs->setCurrentIndex(3);
    for (int i = 0; i < m_doc_tree->topLevelItemCount(); ++i) {
        auto* group = m_doc_tree->topLevelItem(i);
        for (int j = 0; j < group->childCount(); ++j) {
            auto* child = group->child(j);
            if (child->data(0, Qt::UserRole).toString() == qrc_path) {
                m_doc_tree->setCurrentItem(child);
                return;
            }
        }
    }
    load_markdown(qrc_path);
}

void DocViewerDialog::load_markdown(const QString& qrc_path) {
    QFile file(qrc_path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_markdown_view->setHtml(QStringLiteral("<h2>Failed to load %1</h2>").arg(qrc_path));
        return;
    }
    const QString md = QString::fromUtf8(file.readAll());
    m_current_example.clear();
    m_copy_example_btn->setEnabled(false);
    m_markdown_view->setMarkdown(md);
    QFont f = m_markdown_view->font();
    f.setPointSize(m_font_point_size);
    m_markdown_view->setFont(f);
}

QString DocViewerDialog::build_styled_html(const QString& raw_markdown) {
    return raw_markdown;
}

void DocViewerDialog::zoom_in() {
    if (m_font_point_size < 28) {
        m_font_point_size += 2;
        on_tab_changed(m_tabs ? m_tabs->currentIndex() : 0);
    }
}

void DocViewerDialog::zoom_out() {
    if (m_font_point_size > 8) {
        m_font_point_size -= 2;
        on_tab_changed(m_tabs ? m_tabs->currentIndex() : 0);
    }
}

void DocViewerDialog::reset_zoom() {
    m_font_point_size = 12;
    on_tab_changed(m_tabs ? m_tabs->currentIndex() : 0);
}

} // namespace ruby::editor
