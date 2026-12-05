#pragma once
// ============================================================================
// doc_viewer_dialog.h — Remastered Engine Catalog & Documentation Viewer
//   Backed by EngineCatalog::instance() (same catalog as Hover & Completion).
//   Provides indexed search across symbols, descriptions, and aliases, with
//   tabs for Lua, C++ Plugins, FileRift Components, and Reference Guides.
// ============================================================================

#include <QWidget>
#include <QTabWidget>
#include <QListWidget>
#include <QTreeWidget>
#include <QTextBrowser>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QString>
#include <vector>

namespace ruby::editor {

struct DocItem {
    QString title;
    QString category;
    QString qrc_path;
    QString icon_name;
};

class DocViewerDialog : public QWidget {
    Q_OBJECT

public:
    explicit DocViewerDialog(QWidget* parent = nullptr, Qt::WindowFlags flags = Qt::Window);
    ~DocViewerDialog() override = default;

    void open_document(const QString& qrc_path);
    void search_symbol(const QString& query);

private slots:
    void on_search_text_changed(const QString& text);
    void on_filter_changed();
    void on_tab_changed(int index);
    void on_lua_item_selected(QListWidgetItem* current, QListWidgetItem* previous);
    void on_cpp_item_selected(QListWidgetItem* current, QListWidgetItem* previous);
    void on_comp_item_selected(QListWidgetItem* current, QListWidgetItem* previous);
    void on_guide_item_selected(QTreeWidgetItem* current, QTreeWidgetItem* previous);
    void copy_current_example();
    void zoom_in();
    void zoom_out();
    void reset_zoom();

private:
    void setup_ui();
    void populate_filters();
    void rebuild_lists();
    void populate_doc_tree();
    void load_markdown(const QString& qrc_path);
    void show_html_detail(const QString& title, const QString& html, const QString& example);
    QString build_styled_html(const QString& raw_markdown);

    QLineEdit* m_search_box = nullptr;
    QComboBox* m_context_filter = nullptr;
    QComboBox* m_category_filter = nullptr;
    QTabWidget* m_tabs = nullptr;

    QListWidget* m_lua_list = nullptr;
    QListWidget* m_cpp_list = nullptr;
    QListWidget* m_comp_list = nullptr;
    QTreeWidget* m_doc_tree = nullptr;

    QTextBrowser* m_markdown_view = nullptr;
    QLabel* m_current_title_label = nullptr;
    QLabel* m_catalog_stats_label = nullptr;
    QPushButton* m_copy_example_btn = nullptr;

    QString m_current_example;
    std::vector<DocItem> m_doc_items;
    int m_font_point_size = 12;
};

} // namespace ruby::editor
