#pragma once
// ============================================================================
// ruby_main_window.h — Ruby GG Main Studio Window
//   Unifies 3D Viewport, Code IDE, Asset Browser, and Properties Inspector
//   into a cohesive Blender/UE5-style dark studio workspace.
//
//   Central layout (IDE style):
//     [ document tabs (one per open file) ]
//     [ 3D Viewport | Script IDE | Texture Viewer | Scene Tools ]
//   Every viewer re-points to the ACTIVE document: a .scene shows in both the
//   viewport and the FileRift-backed Script IDE; a .pvr shows in the Texture
//   Viewer and as a 3D poster; unsupported combos get an explainer page.
// ============================================================================

#include <QMainWindow>
#include <QDockWidget>
#include <QTabWidget>
#include <QTabBar>
#include <QStackedWidget>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QHash>
#include <QSet>
#include <QString>
#include <QVector>
#include <QVector3D>
#include <optional>
#include <QProcess>
#include <vector>
#include <memory>
#include "tools/scene_loader.h"   // av::SclTemplateEntry (template catalog)
#include "ruby/panels/template_palette_panel.h"
#include "ruby/panels/template_inspector_panel.h"

class RecaverViewport;
class RecaverModelViewport;
class ModelSketchPanel;
class QLabel;
class QPushButton;
class QCheckBox;
namespace ruby::editor { class StudioIdleWidget; class ApkSessionPanel; }

namespace ruby::viewport { class Viewport3DWidget; }
namespace ruby::editor   { class ScriptIDEWidget; class OptionsDialog; enum class OptionsPage; class ModelConvertDialog; class RubyTitleBar; }
namespace ruby::panels   { class AssetBrowserPanel; class InspectorPanel; class AnimationControlBar; class TextureViewerPanel; class AudioViewerPanel; class SceneHierarchyPanel; class ConsolePanel; class LightingPanel; class LocalHistoryPanel; }
class ScmapEditorView;
class ScmapInspector;
class GameDataEditorWidget;
class ProjectStructureDialog;
class SearchEverywhereDialog;
namespace ruby::tools { class RubyToolsWorkspace; }
namespace ruby::graph { class GraphyCanvas; }

namespace ruby {

class SceneResources;
class RecaverInspector;
class RecaverRuntimePanel;

// One entry in the IDE-style document bar. A document is any file opened from
// the asset browser / File menu; its owning editor (3D viewport, texture
// viewer, script IDE) is resolved from `kind` when the tab is activated.
struct RubyDocEntry {
    QString path;
    QString kind;
    int active_mode_tab = -1;
    bool encode_filerift = true;
    int cursor_position = 0;
    float cam_pitch = 15.0f;
    float cam_yaw   = -45.0f;
    float cam_dist  = 120.0f;
    float cam_target[3] = {0.0f, 20.0f, 0.0f};
    bool has_camera_state = false;
};

class RubyMainWindow : public QMainWindow {
    Q_OBJECT

public:
    enum ModeTab { Tab3D = 0, TabIDE = 1, TabTexture = 2, TabTools = 3,
                   TabAudio = 4, TabGraph = 5, TabScmap = 6, TabGameData = 7 };

    explicit RubyMainWindow(QWidget* parent = nullptr);
    ~RubyMainWindow() override;

    // Open an external file (e.g. from CLI argument, file manager association, or drag & drop)
    // Automatically pivots Asset Browser root and opens document
    void open_external_file(const QString& file_path);
    void open_folder_workspace(const QString& folder);

    bool should_return_to_welcome() const { return m_return_to_welcome; }
    ruby::viewport::Viewport3DWidget* viewport_3d() const { return m_viewport_3d; }
    GameDataEditorWidget* gamedata_editor() const { return m_gamedata_editor; }
    ScmapEditorView* scmap_view() const { return m_scmap_view; }
    int  document_count() const { return m_docs.size(); }
    int  active_mode_tab() const { return m_mode_tabs ? m_mode_tabs->currentIndex() : -1; }
    QTabWidget* mode_tabs() const { return m_mode_tabs; }
    void open_document(const QString& path);       // add or focus a document tab
    void close_document(int index, bool persist_session = true); // close tab (asks to save edits)

    // Wayland-only: Qt moves floating QDockWidgets with QWidget::move(), a
    // no-op for toplevels on Wayland — so floating dock title bars cannot be
    // dragged there. This filter routes title-strip presses through the
    // interactive move protocol instead (see eventFilter()).
    bool eventFilter(QObject* watched, QEvent* event) override;

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    bool check_and_handle_filename_collision(const QString& clean_path);

public slots:
    void onNewFile(const QString& target_dir = QString());
    void onOpenProject();
    void onOpenFolder();
    void onAddFolderProject();
    void onOpenFile();
    void onImportResources(const QString& target_folder = QString());
    void save_project_session();
    void load_project_session();
    void onUndo();
    void onRedo();
    void onCut();
    void onCopy();
    void onPaste();
    void onDuplicate();
    void onDelete();
    void onSelectAll();
    void onImportApk();    // File ▸ Import APK… (master TODO 4.1a)
    void onExportApk();    // File ▸ Export as APK… (gated; repack lands in 4.1b)
    void onSaveFile();
    void onFileSelectedInBrowser(const QString& file_path);
    void onModelLoaded(const QString& name, int meshCount, int vertCount);
    void onConvertModel(const QString& source_path = QString());
    void openModelInBlender(const QString& path);
#if AEVORA_HAS_RECAVER
    void optimizeModelForRuntime(const QString& path);
#endif
    void onOpenTools();
    void onOpenDesktopIntegration();
    void onOpenDocumentation();
    void openOptions(ruby::editor::OptionsPage page);
    void onNewProject();
    void onCloseProject();
    void onDeleteModProject();
    void onOpenRecentProject(const QString& local_path);
    void onOpenProjectStructure();
    void onSearchEverywhere();
    void onJumpToObject();
    void onAddObject();
    void onScmapLevelDoubleClicked(const QString& level_name);
    void onLaunchGame();
    void onLaunchReCaverStandalone();
    void onStopReCaver();
    void onConfigureReCaverPath();
    QString get_recaver_executable() const;
    void on_viewport_scene_edited();  // gizmo/mesh commit → mark doc dirty, sync text
    void flush_pending_scene_sync();  // debounced heavy sync after edits settle

    // Template palette + template hierarchy (master TODO 2.3/2.4).
    void on_template_add_requested(const QString& template_name, const QString& scl_path);
    void on_model_add_requested(const QString& pod_path, const QString& display_name);
    void on_template_changed(int object_index, const QString& template_name);
    void on_template_materialize(int object_index);
    void on_template_reset(int object_index);
    void on_template_override(int object_index, const QString& class_name);

    void open_ground_mesh_color_dialog(int object_index);
    void rename_ground_mesh_texture(int object_index, bool is_top);
    void set_ground_mesh_texture(int object_index, bool is_top, const QString& new_texture);
    void edit_collision_script(int object_index, int component_index, bool is_on_collide);
    void open_scene_imports_dialog();
    void import_scene_library(const QString& library_stem);

private:
#if AEVORA_HAS_RECAVER
    struct NativeSceneTab {
        std::shared_ptr<SceneResources> resources;
        RecaverViewport* viewport;
        RecaverInspector* inspector;
        QString previewedMarkup;
        bool edited = false;
        bool refreshAssets = false;
    };
    QHash<QString, NativeSceneTab> m_native_scenes;
    QStackedWidget* m_inspector_stack = nullptr;
    QStackedWidget* m_outliner_stack = nullptr;
    QStackedWidget* m_world_mesh_stack = nullptr;
    RecaverRuntimePanel* m_runtime_panel = nullptr;
    RecaverViewport* active_native_viewport() const;
    void open_native_scene(const QString& path);
    bool save_native_scene(const QString& path);
    bool native_scene_editable() const;
    void copy_native_selection(bool cut = false);
    void paste_native_selection(bool duplicate = false);
    void delete_native_selection();
    void show_native_object_menu(int index, const QPoint& globalPosition);
    QString native_object_glb(int index) const;
    void edit_native_model(const QString& path);
    void open_native_object_picker();
    void add_native_model(const QString& path, const QString& displayName,
                          std::optional<QVector3D> placement = {});
    void onAddModel();
    void onAddModelCollision();
    void refresh_native_template_palette();
    void add_native_template(const QString& name, std::optional<QVector3D> placement = {});
    std::weak_ptr<SceneResources> m_native_template_resources;
    QByteArray m_native_template_library;
    QAction* m_add_model_act = nullptr;
    QAction* m_add_model_collision_act = nullptr;
#endif
    std::shared_ptr<SceneResources> resources_for_scene(const QString& path, bool requireGameResources, QString& error) const;
    void start_game(const QString& scenePath);
    void read_game_console();
    void setup_menus(QMenuBar* menu_bar);
    void setup_workspace_navigation(QMenu* viewMenu);
    void set_workspace_focused(bool focused);
    void refresh_workspace_context();
    QString workspace_root() const;
    void setup_dock_panels();
    void build_panels_menu(QMenu* view_menu);  // per-dock respawn toggles
    void show_default_panels();
    void reset_panel_layout();        // re-dock everything to the default layout

    // ── IDE-style multi-document layer ──
    bool close_all_documents(bool persistSession);
    void activate_document(int index);             // route active doc to every viewer
    void snapshot_active_script();                 // keep unsaved IDE text per file
    void load_doc_into_ide(int index);             // (re)load a doc's text into the IDE
    QString kind_of_file(const QString& path) const;
    void refresh_tab_labels();                     // dirty-marker tab titles
    int  find_document(const QString& path) const;

    // Floating-dock Wayland drag workaround state.
    bool m_wayland_drag_filter = false;

    // Structured (3D viewport) scene editing — see todo_scene_editor.md.
    void save_scene_doc_structured(int index);
    void finish_scene_save(const QString& path, const QByteArray& bytes); // scene_save from the viewport RAM scene
    void sync_scene_text_buffer(const QString& path, bool from_disk);
    // App-wide Ctrl+Z / Ctrl+Y routing (scene undo unless the Script IDE has
    // focus, where Qt text undo must win). Returns true when handled.
    bool route_undo_shortcut(QKeyEvent* event);
    // Bridge: refresh the inspector panel for the currently selected object.
    // Called after undo/redo, component field changes, visibility toggles,
    // template mutations, and ground-mesh edits to keep the inspector in sync
    // with the live viewport scene data.
    void sync_inspector_from_viewport();
    // Refresh the Template Palette + Template Inspector from the live scene:
    // roots = scene dir + imported libraries + project + home asset dirs; the
    // catalog (every known template) is shared by both panels. rescan=true
    // re-walks the filesystem for .scl/.pod (scene load + edits); false only
    // re-renders the inspector with the cached catalog (selection changes).
    void refresh_scene_templates(bool rescan = true);
    bool scene_has_user_text_edits(const QString& path) const;
    // Re-encode a scene's unsaved FileRift markup in memory and show it in the
    // 3D viewport WITHOUT saving to disk (structure-preserving edits swap in
    // place; structural changes take the async in-memory load path).
    bool apply_unsaved_scene_text_to_viewport(const QString& path);
    // Tools → Ground Mesh Studio "Add to Scene…": paste a generated ground-mesh
    // object (binary, Scene field 1 = one Object) into the open scene's RAM.
    void on_ground_mesh_add_to_scene(const QString& identifier,
                                     const QByteArray& scene_bytes,
                                     double pos_x, double pos_y, double depth);
    QSet<QString> m_scene_struct_dirty;   // docs with in-RAM 3D-viewport edits
    QSet<QString> m_scene_text_synced;    // docs whose text-dirty came from our sync
    // Debounced structured-edit sync: every gizmo commit / inspector change
    // used to run a full scene re-encode + FileRift decode + editor reload +
    // hierarchy rebuild synchronously (seconds of freeze per change). Edits
    // now mark the doc dirty immediately and coalesce the expensive resync
    // into one pass ~250 ms after the last change. The undo entry for a
    // spinbox burst is pushed when the burst settles.
    QTimer* m_scene_sync_timer = nullptr;
    QString m_scene_sync_pending_path;
    std::string m_scene_sync_undo_before;   // snapshot captured at burst start
    bool m_scene_sync_undo_armed = false;
    QString m_scene_sync_undo_path;         // scene the armed snapshot belongs to
    // Inspector ↔ 3D viewport bridge: QMetaObject::Connection to the active
    // scene's QUndoStack::indexChanged, re-wired on each scene load so the
    // inspector refreshes after every undo/redo step.
    QMetaObject::Connection m_undo_stack_conn;
    // Push the coalesced spinbox-burst undo entry (guarded against doc switches
    // mid-burst: it must land on the SAME scene's undo stack or be dropped).
    void commit_pending_scene_undo();
    // Scene→FileRift-text sync is dispatched to a worker thread (the decode of
    // a multi-MB scene took ~600 ms on the UI thread per edit/save). The
    // generation counter drops stale results (newer sync, save, or doc close).
    uint64_t m_scene_text_sync_seq = 0;
    void apply_scene_text_sync_result(uint64_t seq, const QString& path,
                                      const QString& content, bool from_disk);
    // Docs where the user typed in the Script IDE and then left the tab. The
    // snapshot preserved their text in m_script_buffers, but the IDE's own
    // virtual streaming also touches the document-modified flag — so the only
    // reliable "user edited" signals are (a) text differing from the cached
    // buffer while the IDE shows the doc, or (b) this explicit marker.
    QSet<QString> m_user_text_paths;

    // Per-kind viewer capability model: which mode pages can show this file,
    // which mode is the default, and what to say when a combo is unsupported.
    struct ViewerCaps {
        bool viewport = false;
        bool ide = false;
        bool texture = false;
        bool audio = false;
        int default_tab = 0; // 0 viewport, 1 IDE, 2 texture, 3 tools, 4 audio
    };
    ViewerCaps caps_for(const QString& kind) const;
    void update_document_modes(RubyDocEntry& doc, const ViewerCaps& caps);
    QString notice_for(const QString& kind, int mode_tab) const;
    void sync_views();               // push notices / show viewers for active doc
    void update_filerift_toggle_ui(); // update FileRift encode checkbox state

    // Mode-tab indices are declared in public: enum ModeTab above.

    // Build the Node Graph for the active .scene / .scl document and hand it to
    // the canvas. Reads from the in-memory editor buffer when the user has
    // unsaved FileRift edits, so the graph tracks what they see in the IDE.
    // Cheap when nothing changed (same document + same buffer revision).
    void refresh_graph_view();
    // Drop the cached graph so the next refresh rebuilds it. Called from the
    // choke points that already know a document's content changed (IDE typing,
    // IDE tab exit, viewport structured edits) rather than from every edit path.
    void invalidate_graph_view();
    // Show `text` on the Node Graph notice page and switch the page to it.
    void show_graph_notice(const QString& text);

    // Document tab bar (above the viewing-mode tabs) + per-document state.
    QTabBar* m_doc_tabs = nullptr;
    QVector<RubyDocEntry> m_docs;
    QHash<QString, QString> m_script_buffers;  // path -> decoded editor text
    QHash<QString, QString> m_script_types;    // path -> filerift schema (scl, scene…)
    QSet<QString> m_dirty_scripts;             // paths whose buffer differs from disk
    int m_active_doc = -1;
    int m_loading_doc = 0;

    // Central widget: document tab bar stacked over the viewing-mode tabs.
    QWidget* m_central = nullptr;
    QStackedWidget* m_central_stack = nullptr;
    QTabWidget* m_mode_tabs = nullptr;

    // Mode pages: each hosts a stack whose "notice" page explains why the
    // current document can't open there (e.g. SCL in the 3D viewport).
    QStackedWidget* m_3d_stack = nullptr;
    QWidget* m_viewport_toolbar = nullptr;
    QWidget* m_terrain_inspector = nullptr;
    std::function<void()> m_sync_viewport_toolbar;
    std::function<void()> m_sync_terrain_inspector;
    QStackedWidget* m_ide_stack = nullptr;
    QStackedWidget* m_tex_stack = nullptr;
    QStackedWidget* m_audio_stack = nullptr;
    QLabel* m_3d_notice = nullptr;
    QLabel* m_ide_notice = nullptr;
    QLabel* m_tex_notice = nullptr;
    QLabel* m_audio_notice = nullptr;
    QLabel* m_ide_status = nullptr;
    QCheckBox* m_filerift_toggle = nullptr;
    enum { StackView = 0, StackNotice = 1 };

    ruby::viewport::Viewport3DWidget* m_viewport_3d = nullptr;
#if AEVORA_HAS_RECAVER
    RecaverModelViewport*             m_recaver_model_viewport = nullptr;
    ModelSketchPanel*                  m_model_sketch = nullptr;
    QPushButton*                       m_model_sketch_button = nullptr;
#endif
    ruby::editor::ScriptIDEWidget*    m_script_ide = nullptr;
    ruby::panels::TextureViewerPanel* m_texture_viewer = nullptr;
    ruby::panels::AudioViewerPanel*   m_audio_viewer = nullptr;
    ruby::graph::GraphyCanvas*        m_graph_canvas = nullptr;
    // Node Graph gets the same view/notice stack every other mode page has, so
    // an ungraphable document explains itself instead of showing a stale graph.
    QStackedWidget* m_graph_stack = nullptr;
    QLabel*         m_graph_notice = nullptr;
    // Identity of the graph the canvas currently holds, so a tab switch that
    // does not change the document never rebuilds a multi-thousand-node graph.
    QString m_graph_built_path;
    quint64 m_graph_built_revision = 0;
    quint64 m_graph_revision = 0;
    ruby::panels::SceneHierarchyPanel* m_scene_hierarchy = nullptr;

    ruby::editor::StudioIdleWidget*   m_idle_widget = nullptr;
    QDockWidget* m_scene_dock = nullptr;
    QDockWidget* m_world_mesh_dock = nullptr;
    QDockWidget* m_runtime_dock = nullptr;

    // Dock panels
    QDockWidget* m_asset_dock = nullptr;
    ruby::panels::AssetBrowserPanel* m_asset_browser = nullptr;

    QDockWidget* m_inspector_dock = nullptr;
    ruby::panels::InspectorPanel* m_inspector = nullptr;
    QDockWidget* m_lighting_dock = nullptr;
    ruby::panels::LightingPanel* m_lighting = nullptr;
    QDockWidget* m_animation_dock = nullptr;
    ruby::panels::AnimationControlBar* m_animation_controls = nullptr;

    // Template palette (add objects) + template hierarchy inspector.
    QDockWidget* m_template_palette_dock = nullptr;
    ruby::panels::TemplatePalettePanel* m_template_palette = nullptr;
    QDockWidget* m_template_inspector_dock = nullptr;
    ruby::panels::TemplateInspectorPanel* m_template_inspector = nullptr;
    // Every known template (scene-embedded + scanned .scl), shared by the
    // palette and the inspector's combo + inherited-component list.
    std::vector<av::SclTemplateEntry> m_template_catalog;
    // Memoization for refresh_scene_templates: the full filesystem template
    // scan (every imported-library dir + home asset dirs) took ~1.3-2.6 s per
    // drag-end flush / save / in-place apply. The source set only changes when
    // the scene identity, library list or object count changes — key on that
    // and skip the walk otherwise (selection-only refresh).
    std::string m_template_scan_key;
    std::vector<av::TemplateSourceEntry> m_template_scan_entries;

    // VS Code-style terminal.
    QDockWidget* m_console_dock = nullptr;
    ruby::panels::ConsolePanel* m_console = nullptr;

    // Git-backed Local History panel.
    QDockWidget* m_history_dock = nullptr;
    ruby::panels::LocalHistoryPanel* m_history = nullptr;

    ruby::tools::RubyToolsWorkspace* m_tools = nullptr;
    ruby::editor::OptionsDialog* m_options = nullptr;

    // Scmap (Level Map) Editor & Inspector
    ScmapEditorView* m_scmap_view = nullptr;
    ScmapInspector*  m_scmap_inspector = nullptr;
    QDockWidget*     m_scmap_inspector_dock = nullptr;

    // Game Data Editor
    GameDataEditorWidget* m_gamedata_editor = nullptr;

    QByteArray m_focused_workspace_state;
    QAction* m_focus_workspace_action = nullptr;
    QLabel* m_workspace_context = nullptr;

    // Workspace dialogs and status
    QLabel* m_status_label = nullptr;
    QTimer* m_status_timer = nullptr;
    bool m_is_mutating_scene_from_inspector = false;
    void set_status_indication(const QString& text, const QString& color_hex = QString(), int timeout_ms = 4000);
    ProjectStructureDialog* m_proj_structure_dialog = nullptr;
    SearchEverywhereDialog* m_search_everywhere_dialog = nullptr;
    QAction* m_search_everywhere_act = nullptr;
    QAction* m_jump_to_object_act = nullptr;
    QAction* m_add_object_act = nullptr;
    void ensure_search_dialog();
    void populate_search_scene_objects();

    // APK session (master TODO 4.1a): status-bar badge + Import handler.
    // The active apk::Session lives inside the panel (single source of truth
    // for 4.1b's Export flow); the menu action below is enabled only while a
    // session is active.
    ruby::editor::ApkSessionPanel* m_apk_session = nullptr;
    QAction* m_export_apk_act = nullptr;

    // 3D Viewport model top bar & conversion
    QWidget* m_model_top_bar = nullptr;
    QLabel*  m_model_name_label = nullptr;
    QLabel*  m_model_format_badge = nullptr;
    QLabel*  m_model_stats_label = nullptr;
    QPushButton* m_model_convert_btn = nullptr;
    QPushButton* m_model_blender_btn = nullptr;
#if AEVORA_HAS_RECAVER
    QPushButton* m_model_optimize_btn = nullptr;
    bool m_runtime_cook_active = false;
#endif
    ruby::editor::ModelConvertDialog* m_convert_dialog = nullptr;

    ruby::editor::RubyTitleBar* m_title_bar = nullptr;
    QProcess* m_recaver_process = nullptr;
    std::shared_ptr<SceneResources> m_launch_resources;
    QByteArray m_game_console_buffer;
    bool m_game_console_ready = false;
    bool m_game_command_pending = false;

    QString m_folder_workspace;
    bool m_return_to_welcome = false;
};

} // namespace ruby
