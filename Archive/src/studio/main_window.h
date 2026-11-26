#pragma once
// ============================================================================
// main_window.h — Swordigo Studio Main Window (Ruby GG + Android Studio IDE)
// ============================================================================

#include <QMainWindow>
#include <QTabWidget>
#include <QDockWidget>
#include <QSplitter>
#include <QStackedWidget>
#include <QPoint>
#include <QMap>

#include "tools/scene_loader.h"

class StudioToolbar;
class ProjectTreePanel;
class ConsolePanel;
class ScmapEditorView;
class ScmapInspector;
class StudioCodeEditor;
class SearchEverywhereDialog;
class ProjectStructureDialog;

namespace ruby::panels {
    class InspectorPanel;
    class SceneHierarchyPanel;
    class TemplatePalettePanel;
    class TemplateInspectorPanel;
    class LightingPanel;
    class AnimationControlBar;
}
namespace ruby::viewport { class Viewport3DWidget; }
namespace ruby::tools { class GroundMeshStudio; }

class StudioMainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit StudioMainWindow(QWidget* parent = nullptr);
    ~StudioMainWindow() override;

public slots:
    void open_file(const QString& file_path);
    void new_project();
    void open_project_dialog();
    void open_project(const QString& path);
    void close_project();
    void export_mod_zip();
    void save_active_document();
    void sync_all();
    void launch_on_device();
    void open_search_everywhere();
    void open_project_structure();
    void open_ground_mesh_studio();
    void open_node_graph(const QString& file_path = QString());
    void open_new_file_dialog();
    void open_model_convert_dialog(const QString& source = QString());
    void open_doc_viewer();
    void open_desktop_integration();

private slots:
    void on_tab_close_requested(int index);
    void on_tab_current_changed(int index);
    void on_project_opened();
    void on_project_closed();
    void on_template_add_requested(const QString& template_name, const QString& scl_path);
    void on_model_add_requested(const QString& pod_path, const QString& display_name);
    void on_ground_mesh_add_to_scene(const QString& identifier,
                                     const QByteArray& scene_bytes,
                                     double pos_x, double pos_y, double depth);

protected:
    void changeEvent(QEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    void setup_ui();
    void setup_docks();
    void setup_menus(QMenuBar* mb);
    void setup_shortcuts();
    QWidget* create_welcome_screen();
    void update_right_inspector();
    void restore_settings();
    void save_settings();
    ruby::viewport::Viewport3DWidget* active_viewport() const;

    // UI Widgets
    QWidget*         m_title_bar       = nullptr;
    StudioToolbar*   m_toolbar         = nullptr;
    QStackedWidget*  m_center_stack    = nullptr; // 0 = welcome, 1 = editor tabs
    QWidget*         m_welcome_screen  = nullptr;
    QTabWidget*      m_tabs            = nullptr;

    // Left Docks
    QDockWidget*     m_project_dock    = nullptr;
    QDockWidget*     m_scene_dock      = nullptr;
    QDockWidget*     m_template_palette_dock = nullptr;
    ProjectTreePanel* m_tree_panel     = nullptr;
    ruby::panels::SceneHierarchyPanel* m_scene_hierarchy = nullptr;
    ruby::panels::TemplatePalettePanel* m_template_palette = nullptr;

    // Right Docks
    QDockWidget*     m_inspector_dock  = nullptr;
    QDockWidget*     m_lighting_dock   = nullptr;
    QDockWidget*     m_template_inspector_dock = nullptr;
    QStackedWidget*  m_inspector_stack = nullptr; // 0 = empty, 1 = scmap, 2 = scene
    ScmapInspector*  m_scmap_inspector = nullptr;
    ruby::panels::InspectorPanel*  m_scene_inspector = nullptr;
    ruby::panels::LightingPanel*   m_lighting_panel = nullptr;
    ruby::panels::TemplateInspectorPanel* m_template_inspector = nullptr;

    // Bottom Docks
    QDockWidget*     m_console_dock    = nullptr;
    QDockWidget*     m_animation_dock  = nullptr;
    ConsolePanel*    m_console_panel   = nullptr;
    ruby::panels::AnimationControlBar* m_animation_controls = nullptr;

    // Dialogs
    SearchEverywhereDialog* m_search_dialog = nullptr;
    ProjectStructureDialog* m_project_structure_dialog = nullptr;

    // Track open files: tab_index -> file_path
    QMap<int, QString> m_tab_paths;
};
