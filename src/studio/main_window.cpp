// ============================================================================
// main_window.cpp — Swordigo Studio Main Window (Ruby GG + Android Studio IDE)
// ============================================================================

#include "main_window.h"
#include "RubyShellBuildIdentity.h"
#if defined(AEVORA_HAS_RECAVER) && AEVORA_HAS_RECAVER
#include "caver/core/BuildInfo.h"
#endif
#include "studio_theme.h"
#include "project_manager.h"
#include "new_project_wizard.h"
#include "search_everywhere_dialog.h"
#include "project_structure_dialog.h"
#include "adb/adb_manager.h"

#include "panels/toolbar.h"
#include "panels/project_tree_panel.h"
#include "panels/console_panel.h"

#include "scmap/scmap_editor_view.h"
#include "scmap/scmap_inspector.h"
#include "scmap/scmap_codec.h"

#include "ruby/viewport/viewport_3d_widget.h"
#include "ruby/panels/inspector_panel.h"
#include "ruby/panels/scene_hierarchy_panel.h"
#include "ruby/panels/template_palette_panel.h"
#include "ruby/panels/template_inspector_panel.h"
#include "ruby/panels/lighting_panel.h"
#include "ruby/panels/animation_control_bar.h"
#include "ruby/panels/texture_viewer_panel.h"
#include "ruby/tools/ground_mesh_studio.h"
#include "ruby/editor/new_file_dialog.h"
#include "ruby/editor/model_convert_dialog.h"
#include "ruby/editor/options_dialog.h"
#include "ruby/editor/ruby_title_bar.h"
#include "ruby/graph/graphy_canvas.h"
#include "ruby/graph/graphy_scene_builder.h"
#include "editor/code_editor.h"
#include "tools/scene_loader.h"
#include "tools/template_sources.h"

#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QToolBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include <QFileDialog>
#include <QMessageBox>
#include <QFileInfo>
#include <QDir>
#include <QDirIterator>
#include <QShortcut>
#include <QKeySequence>
#include <QMouseEvent>
#include <QSettings>
#include <QCloseEvent>
#include <QApplication>
#include <QScrollArea>
#include <QTemporaryFile>

StudioMainWindow::StudioMainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    // Frameless window styling
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setMinimumSize(1024, 680);
    resize(1366, 820);

    setup_ui();
    setup_docks();
    setup_shortcuts();

    // Connect ADB signals to toolbar
    connect(&AdbManager::instance(), &AdbManager::deviceConnected, this, [this](const QString& serial) {
        m_toolbar->set_device_status(true, serial);
        m_console_panel->append_line(QString("ADB Device connected: %1").arg(serial), "success");
    });
    connect(&AdbManager::instance(), &AdbManager::deviceDisconnected, this, [this]() {
        m_toolbar->set_device_status(false, "");
        m_console_panel->append_line("ADB Device disconnected", "warning");
    });

    // Connect ProjectManager signals
    connect(&ProjectManager::instance(), &ProjectManager::projectOpened, this, [this](const ModProject&) {
        on_project_opened();
    });
    connect(&ProjectManager::instance(), &ProjectManager::projectClosed, this, &StudioMainWindow::on_project_closed);
    connect(&ProjectManager::instance(), &ProjectManager::statusMessage, this, [this](const QString& msg, const QString& level) {
        m_console_panel->append_line(msg, level);
    });

    restore_settings();

    // Initial check for ADB
    if (AdbManager::instance().is_device_connected()) {
        m_toolbar->set_device_status(true, AdbManager::instance().device_serial());
    } else {
        m_toolbar->set_device_status(false, "");
    }
}

StudioMainWindow::~StudioMainWindow() {
    save_settings();
}

QWidget* StudioMainWindow::create_welcome_screen() {
    auto* w = new QWidget(this);
    w->setStyleSheet("background: #0A0D14;");

    auto* root = new QVBoxLayout(w);
    root->setContentsMargins(40, 40, 40, 40);
    root->setAlignment(Qt::AlignCenter);

    auto* logo = new QLabel(w);
    logo->setPixmap(StudioTheme::app_logo(72));
    logo->setAlignment(Qt::AlignCenter);
    root->addWidget(logo);

    auto* title = new QLabel("SWORDIGO STUDIO", w);
    title->setStyleSheet("font-size: 24px; font-weight: 800; letter-spacing: 1.2px; color: #F0F6FC; margin-top: 14px;");
    title->setAlignment(Qt::AlignCenter);
    root->addWidget(title);

    auto* subtitle = new QLabel("Android Modding & Level Design Suite for Swordigo", w);
    subtitle->setStyleSheet("font-size: 13px; color: #8B949E; margin-bottom: 24px;");
    subtitle->setAlignment(Qt::AlignCenter);
    root->addWidget(subtitle);

    auto* btn_box = new QHBoxLayout;
    btn_box->setSpacing(14);
    btn_box->setAlignment(Qt::AlignCenter);

    auto* btn_new = new QPushButton("  New Mod Project", w);
    btn_new->setIcon(StudioTheme::fa_icon("\xef\x81\xa7", QColor(0xFF, 0xFF, 0xFF), 14));
    btn_new->setStyleSheet(
        "QPushButton { "
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #E94560, stop:1 #FF5778); "
        "  color: #FFFFFF; font-weight: bold; border: none; border-radius: 6px; padding: 10px 22px; font-size: 13px; "
        "}"
        "QPushButton:hover { "
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #FF5778, stop:1 #FF7A95); "
        "}"
    );
    connect(btn_new, &QPushButton::clicked, this, &StudioMainWindow::new_project);
    btn_box->addWidget(btn_new);

    auto* btn_open = new QPushButton("  Open Project…", w);
    btn_open->setIcon(StudioTheme::fa_icon("\xef\x81\xbc", QColor(0xF0, 0xF6, 0xFC), 14));
    btn_open->setStyleSheet(
        "QPushButton { "
        "  background: #161D2A; color: #F0F6FC; border: 1px solid #1F2838; "
        "  border-radius: 6px; padding: 10px 22px; font-size: 13px; font-weight: bold; "
        "}"
        "QPushButton:hover { background: #1E2738; border-color: #2E3B50; color: #FFFFFF; }"
    );
    connect(btn_open, &QPushButton::clicked, this, &StudioMainWindow::open_project_dialog);
    btn_box->addWidget(btn_open);

    root->addLayout(btn_box);
    root->addSpacing(28);

    // Recent Projects Header
    auto* rec_title = new QLabel("RECENT PROJECTS", w);
    rec_title->setStyleSheet("font-size: 11px; font-weight: 800; letter-spacing: 0.8px; color: #8B949E; margin-bottom: 8px;");
    root->addWidget(rec_title);

    auto* recent_list = new QListWidget(w);
    recent_list->setMaximumWidth(520);
    recent_list->setFixedHeight(180);
    recent_list->setStyleSheet(
        "QListWidget { background: #101520; color: #F0F6FC; border: 1px solid #1F2838; border-radius: 6px; padding: 4px; }"
        "QListWidget::item { padding: 8px 12px; border-radius: 4px; border-bottom: 1px solid #141A26; }"
        "QListWidget::item:hover { background: #161D2A; }"
        "QListWidget::item:selected { background: #1E283A; color: #FFFFFF; }"
    );

    auto recents = ProjectManager::instance().list_recent_projects();
    for (const auto& p : recents) {
        auto* item = new QListWidgetItem(QString("%1  (%2)").arg(p.name, p.id));
        item->setData(Qt::UserRole, p.local_path);
        recent_list->addItem(item);
    }
    connect(recent_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
        QString p = item->data(Qt::UserRole).toString();
        open_project(p);
    });

    root->addWidget(recent_list);
    return w;
}

void StudioMainWindow::setup_ui() {
    // 1. Top container widget (Ruby Title Bar with embedded Menu Bar + Toolbar)
    auto* top_container = new QWidget(this);
    top_container->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto* top_layout = new QVBoxLayout(top_container);
    top_layout->setContentsMargins(0, 0, 0, 0);
    top_layout->setSpacing(0);

    auto* mb = new QMenuBar(top_container);
    setup_menus(mb);

    m_title_bar = new ruby::editor::RubyTitleBar(top_container, mb);
    top_layout->addWidget(m_title_bar);

    m_toolbar = new StudioToolbar(top_container);
    connect(m_toolbar, &StudioToolbar::scrcpyRequested, this, &StudioMainWindow::launch_on_device);
    connect(m_toolbar, &StudioToolbar::syncRequested, this, &StudioMainWindow::sync_all);
    top_layout->addWidget(m_toolbar);

    auto* top_tb = addToolBar("TopBar");
    top_tb->setObjectName("TopBar");
    top_tb->setMovable(false);
    top_tb->setFloatable(false);
    top_tb->setAllowedAreas(Qt::TopToolBarArea);
    top_tb->setContextMenuPolicy(Qt::PreventContextMenu);
    top_tb->setStyleSheet("QToolBar { background: #0A0D14; border: none; padding: 0; margin: 0; }");
    top_tb->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    top_tb->addWidget(top_container);

    // 2. Center Stack: Welcome Screen (0) vs Editor Tabs (1)
    m_center_stack = new QStackedWidget(this);
    m_welcome_screen = create_welcome_screen();
    m_center_stack->addWidget(m_welcome_screen);

    m_tabs = new QTabWidget(this);
    m_tabs->setTabsClosable(true);
    m_tabs->setMovable(true);
    m_tabs->setDocumentMode(true);
    m_tabs->setStyleSheet(QString(
        "QTabWidget::pane { border: none; background: #0D1117; }"
        "QTabBar::tab { background: #0F131D; color: #8B949E; border: 1px solid #1A212E; border-bottom: 2px solid transparent; padding: 6px 14px 6px 10px; margin-right: 2px; border-top-left-radius: 4px; border-top-right-radius: 4px; font-size: 11px; }"
        "QTabBar::tab:selected { background: #141A26; color: #FFFFFF; border-bottom: 2px solid #E94560; font-weight: bold; }"
        "QTabBar::tab:hover:!selected { background: #18202D; color: #F0F6FC; }"
        "QTabBar::close-button { image: url(%1); subcontrol-position: right; subcontrol-origin: padding; margin-left: 6px; padding: 2px; border-radius: 3px; }"
        "QTabBar::close-button:hover { image: url(%2); background-color: #E81123; }"
    ).arg(StudioTheme::tab_close_icon_path(), StudioTheme::tab_close_hover_icon_path()));
    connect(m_tabs, &QTabWidget::tabCloseRequested, this, &StudioMainWindow::on_tab_close_requested);
    connect(m_tabs, &QTabWidget::currentChanged, this, &StudioMainWindow::on_tab_current_changed);
    m_center_stack->addWidget(m_tabs);

    setCentralWidget(m_center_stack);

    // 3. Search Everywhere & Project Structure Dialogs
    m_search_dialog = new SearchEverywhereDialog(this);
    connect(m_search_dialog, &SearchEverywhereDialog::fileSelected, this, &StudioMainWindow::open_file);

    m_project_structure_dialog = new ProjectStructureDialog(this);
    connect(m_project_structure_dialog, &ProjectStructureDialog::projectUpdated, this, [](const ModProject& p) {
        ProjectManager::instance().update_project_metadata(p);
    });
}

void StudioMainWindow::setup_docks() {
    setDockOptions(QMainWindow::AnimatedDocks | QMainWindow::AllowTabbedDocks | QMainWindow::GroupedDragging);
    setTabPosition(Qt::AllDockWidgetAreas, QTabWidget::South);

    // ── Left Dock Area ─────────────────────────────────────────────────────────
    // 1. Project Tree
    m_project_dock = new QDockWidget("Project", this);
    m_project_dock->setObjectName("ProjectDock");
    m_project_dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_tree_panel = new ProjectTreePanel(m_project_dock);
    m_project_dock->setWidget(m_tree_panel);
    addDockWidget(Qt::LeftDockWidgetArea, m_project_dock);
    connect(m_tree_panel, &ProjectTreePanel::fileActivated, this, &StudioMainWindow::open_file);
    connect(m_tree_panel, &ProjectTreePanel::openNodeGraphRequested, this, &StudioMainWindow::open_node_graph);
    connect(m_tree_panel, &ProjectTreePanel::pushFileRequested, this, [this](const QString& path) {
        ProjectManager::instance().push_resource(path);
        m_console_panel->append_line(QString("Pushed %1 to device.").arg(QFileInfo(path).fileName()), "success");
    });

    // 2. Scene Outliner (Hierarchy)
    m_scene_dock = new QDockWidget("Scene Outliner", this);
    m_scene_dock->setObjectName("SceneOutlinerDock");
    m_scene_dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_scene_hierarchy = new ruby::panels::SceneHierarchyPanel(m_scene_dock);
    m_scene_dock->setWidget(m_scene_hierarchy);
    addDockWidget(Qt::LeftDockWidgetArea, m_scene_dock);
    tabifyDockWidget(m_project_dock, m_scene_dock);

    // 3. Template Palette
    m_template_palette_dock = new QDockWidget("Template Palette", this);
    m_template_palette_dock->setObjectName("TemplatePaletteDock");
    m_template_palette_dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_template_palette = new ruby::panels::TemplatePalettePanel(m_template_palette_dock);
    m_template_palette_dock->setWidget(m_template_palette);
    addDockWidget(Qt::LeftDockWidgetArea, m_template_palette_dock);
    tabifyDockWidget(m_scene_dock, m_template_palette_dock);

    connect(m_template_palette, &ruby::panels::TemplatePalettePanel::addTemplateRequested,
            this, &StudioMainWindow::on_template_add_requested);
    connect(m_template_palette, &ruby::panels::TemplatePalettePanel::addModelRequested,
            this, &StudioMainWindow::on_model_add_requested);

    // ── Right Dock Area ────────────────────────────────────────────────────────
    // 1. Properties Inspector
    m_inspector_dock = new QDockWidget("Inspector", this);
    m_inspector_dock->setObjectName("InspectorDock");
    m_inspector_dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_inspector_dock->setMinimumWidth(280);

    m_inspector_stack = new QStackedWidget(m_inspector_dock);

    // Stack 0: Placeholder
    auto* empty_inspector = new QLabel("No selection to inspect.", m_inspector_stack);
    empty_inspector->setAlignment(Qt::AlignCenter);
    empty_inspector->setStyleSheet("color: #6E7681; font-size: 11px;");
    m_inspector_stack->addWidget(empty_inspector);

    // Stack 1: Scmap Inspector
    m_scmap_inspector = new ScmapInspector(m_inspector_stack);
    m_inspector_stack->addWidget(m_scmap_inspector);

    // Stack 2: Scene 3D Object Inspector
    m_scene_inspector = new ruby::panels::InspectorPanel(m_inspector_stack);
    auto* insp_scroll = new QScrollArea(m_inspector_stack);
    insp_scroll->setWidgetResizable(true);
    insp_scroll->setFrameShape(QFrame::NoFrame);
    insp_scroll->setWidget(m_scene_inspector);
    m_inspector_stack->addWidget(insp_scroll);

    m_inspector_dock->setWidget(m_inspector_stack);
    addDockWidget(Qt::RightDockWidgetArea, m_inspector_dock);

    // 2. Lighting Rig Dock
    m_lighting_dock = new QDockWidget("Lighting", this);
    m_lighting_dock->setObjectName("LightingDock");
    m_lighting_dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_lighting_panel = new ruby::panels::LightingPanel(m_lighting_dock);
    auto* light_scroll = new QScrollArea(m_lighting_dock);
    light_scroll->setWidgetResizable(true);
    light_scroll->setFrameShape(QFrame::NoFrame);
    light_scroll->setWidget(m_lighting_panel);
    m_lighting_dock->setWidget(light_scroll);
    addDockWidget(Qt::RightDockWidgetArea, m_lighting_dock);
    tabifyDockWidget(m_inspector_dock, m_lighting_dock);

    connect(m_lighting_panel, &ruby::panels::LightingPanel::lightingChanged, this, [this]() {
        if (auto* vp = active_viewport()) {
            vp->set_lighting(m_lighting_panel->lighting());
        }
    });

    // 3. Template Inspector Dock
    m_template_inspector_dock = new QDockWidget("Template", this);
    m_template_inspector_dock->setObjectName("TemplateInspectorDock");
    m_template_inspector_dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_template_inspector = new ruby::panels::TemplateInspectorPanel(m_template_inspector_dock);
    m_template_inspector_dock->setWidget(m_template_inspector);
    addDockWidget(Qt::RightDockWidgetArea, m_template_inspector_dock);
    tabifyDockWidget(m_lighting_dock, m_template_inspector_dock);

    connect(m_template_inspector, &ruby::panels::TemplateInspectorPanel::templateChanged, this, [this](int idx, const QString& t) {
        if (auto* vp = active_viewport()) vp->set_scene_object_template(idx, t);
    });
    connect(m_template_inspector, &ruby::panels::TemplateInspectorPanel::materializeRequested, this, [this](int idx) {
        if (auto* vp = active_viewport()) vp->materialize_scene_object_template(idx);
    });
    connect(m_template_inspector, &ruby::panels::TemplateInspectorPanel::resetToTemplateRequested, this, [this](int idx) {
        if (auto* vp = active_viewport()) vp->reset_scene_object_to_template(idx);
    });
    connect(m_template_inspector, &ruby::panels::TemplateInspectorPanel::overrideComponentRequested, this, [this](int idx, const QString& c) {
        if (auto* vp = active_viewport()) vp->override_inherited_component(idx, c);
    });

    // ── Bottom Dock Area ───────────────────────────────────────────────────────
    // 1. Console / ADB Logcat
    m_console_dock = new QDockWidget("Console / ADB Logcat", this);
    m_console_dock->setObjectName("ConsoleDock");
    m_console_dock->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);
    m_console_panel = new ConsolePanel(m_console_dock);
    m_console_panel->setMinimumHeight(120);
    m_console_dock->setWidget(m_console_panel);
    addDockWidget(Qt::BottomDockWidgetArea, m_console_dock);

    // 2. Animation Timeline
    m_animation_dock = new QDockWidget("Animation Timeline", this);
    m_animation_dock->setObjectName("AnimationDock");
    m_animation_dock->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);
    m_animation_controls = new ruby::panels::AnimationControlBar(m_animation_dock);
    m_animation_dock->setWidget(m_animation_controls);
    addDockWidget(Qt::BottomDockWidgetArea, m_animation_dock);
    tabifyDockWidget(m_console_dock, m_animation_dock);
    m_animation_dock->hide();

    connect(m_animation_controls, &ruby::panels::AnimationControlBar::frameChanged, this, [this](float f) {
        if (auto* vp = active_viewport()) vp->set_frame(f);
    });
    connect(m_animation_controls, &ruby::panels::AnimationControlBar::clipChanged, this, [this](int c) {
        if (auto* vp = active_viewport()) {
            vp->set_animation_clip(c);
            m_animation_controls->set_frame_count(vp->frame_count());
        }
    });

    // Start with docks hidden on welcome screen
    m_project_dock->hide();
    m_scene_dock->hide();
    m_template_palette_dock->hide();
    m_inspector_dock->hide();
    m_lighting_dock->hide();
    m_template_inspector_dock->hide();
    m_console_dock->hide();
    m_animation_dock->hide();
}

void StudioMainWindow::setup_menus(QMenuBar* mb) {
    if (!mb) return;

    // File Menu
    auto* m_file = mb->addMenu("&File");
    m_file->addAction("New Project…", QKeySequence::New, this, &StudioMainWindow::new_project);
    m_file->addAction("Open Project…", QKeySequence::Open, this, &StudioMainWindow::open_project_dialog);
    m_file->addAction("New File…", QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_N), this, &StudioMainWindow::open_new_file_dialog);
    m_file->addAction("Project Structure…", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S), this, &StudioMainWindow::open_project_structure);
    m_file->addAction("Close Project", this, &StudioMainWindow::close_project);
    m_file->addSeparator();
    m_file->addAction("Convert 3D Model to POD…", this, [this]() { open_model_convert_dialog(); });
    m_file->addSeparator();
    m_file->addAction("Save and Push to Device", QKeySequence::Save, this, &StudioMainWindow::save_active_document);
    m_file->addAction("Export Mod as .zip…", this, &StudioMainWindow::export_mod_zip);
    m_file->addSeparator();
    m_file->addAction("Exit", QKeySequence::Quit, this, &QWidget::close);

    // Edit Menu
    auto* m_edit = mb->addMenu("&Edit");
    m_edit->addAction("Undo", QKeySequence::Undo, this, [this]() {
        int cur = m_tabs->currentIndex();
        if (cur < 0) return;
        auto* w = m_tabs->widget(cur);
        if (auto* scm = qobject_cast<ScmapEditorView*>(w)) scm->undo();
        else if (auto* vp = qobject_cast<ruby::viewport::Viewport3DWidget*>(w)) vp->undo();
    });
    m_edit->addAction("Redo", QKeySequence::Redo, this, [this]() {
        int cur = m_tabs->currentIndex();
        if (cur < 0) return;
        auto* w = m_tabs->widget(cur);
        if (auto* scm = qobject_cast<ScmapEditorView*>(w)) scm->redo();
        else if (auto* vp = qobject_cast<ruby::viewport::Viewport3DWidget*>(w)) vp->redo();
    });
    m_edit->addSeparator();
    m_edit->addAction("Duplicate", QKeySequence(Qt::CTRL | Qt::Key_D), this, [this]() {
        if (auto* vp = active_viewport()) vp->duplicate_scene_selection();
    });
    m_edit->addAction("Delete", QKeySequence::Delete, this, [this]() {
        int cur = m_tabs->currentIndex();
        if (cur < 0) return;
        auto* w = m_tabs->widget(cur);
        if (auto* scm = qobject_cast<ScmapEditorView*>(w)) scm->delete_selected();
        else if (auto* vp = qobject_cast<ruby::viewport::Viewport3DWidget*>(w)) vp->delete_scene_selection();
    });

    // Navigate Menu (Android Studio parity)
    auto* m_nav = mb->addMenu("&Navigate");
    m_nav->addAction("Search Everywhere / Go to File…", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N), this, &StudioMainWindow::open_search_everywhere);

    // View Menu
    auto* m_view = mb->addMenu("&View");
    m_view->addAction("Project Tree", this, [this]() { m_project_dock->setVisible(!m_project_dock->isVisible()); });
    m_view->addAction("Scene Outliner", this, [this]() { m_scene_dock->setVisible(!m_scene_dock->isVisible()); });
    m_view->addAction("Template Palette", this, [this]() { m_template_palette_dock->setVisible(!m_template_palette_dock->isVisible()); });
    m_view->addAction("Properties Inspector", this, [this]() { m_inspector_dock->setVisible(!m_inspector_dock->isVisible()); });
    m_view->addAction("Lighting Rig", this, [this]() { m_lighting_dock->setVisible(!m_lighting_dock->isVisible()); });
    m_view->addAction("Template Inspector", this, [this]() { m_template_inspector_dock->setVisible(!m_template_inspector_dock->isVisible()); });
    m_view->addAction("Console / Logcat", this, [this]() { m_console_dock->setVisible(!m_console_dock->isVisible()); });
    m_view->addAction("Animation Timeline", this, [this]() { m_animation_dock->setVisible(!m_animation_dock->isVisible()); });

    // Tools Menu
    auto* m_tools = mb->addMenu("&Tools");
    m_tools->addAction("Ground Mesh Studio", this, &StudioMainWindow::open_ground_mesh_studio);
    m_tools->addAction("Visual Scripting / Node Graph…", this, [this]() { open_node_graph(); });
    m_tools->addAction("Convert 3D Model to POD…", this, [this]() { open_model_convert_dialog(); });
    m_tools->addAction("Desktop Integration & File Types…", this, &StudioMainWindow::open_desktop_integration);
    m_tools->addSeparator();
    m_tools->addAction("Sync All to Device", QKeySequence(Qt::Key_F6), this, &StudioMainWindow::sync_all);
    m_tools->addAction("Pull Crash Log", this, [this]() {
        if (m_console_panel) m_console_panel->pull_crash_log();
    });

    // Run Menu
    auto* m_run = mb->addMenu("&Run");
    m_run->addAction("Launch on Device", QKeySequence(Qt::Key_F5), this, &StudioMainWindow::launch_on_device);

    // Help Menu
    auto* m_help = mb->addMenu("&Help");
    m_help->addAction("Documentation & Guides…", QKeySequence::HelpContents, this, &StudioMainWindow::open_doc_viewer);
    m_help->addAction("About Ruby Studio", this, [this]() {
        QString runtimeDesc =
#if defined(AEVORA_HAS_RECAVER) && AEVORA_HAS_RECAVER
            QString::fromUtf8(Caver::BuildInfo::Description());
#else
            QStringLiteral("Legacy Qt viewport");
#endif
        QMessageBox::about(this, "About Ruby Studio",
            QStringLiteral(
                "<b>RubyShell / Ruby Studio 2.0</b><br>"
                "%1<br>"
                "<i>%2</i><br><br>"
                "<b>Shell:</b> %3<br>"
                "<b>Runtime:</b> %4<br><br>"
                "Developed by Aevora Labs / Quantum Creeper.<br>"
                "Built with C++17, Qt 6, and OpenGL.")
                .arg(QString::fromUtf8(RUBYSHELL_RUNTIME_BANNER),
                     QString::fromUtf8(RUBYSHELL_EDITION_STR),
                     QString::fromUtf8(RUBYSHELL_BUILD_IDENTITY),
                     runtimeDesc));
    });
}

void StudioMainWindow::setup_shortcuts() {
    // Search Everywhere / Find File: Ctrl+Shift+N
    auto* se_sc = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N), this);
    connect(se_sc, &QShortcut::activated, this, &StudioMainWindow::open_search_everywhere);

    // Project Structure: Ctrl+Shift+S
    auto* ps_sc = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S), this);
    connect(ps_sc, &QShortcut::activated, this, &StudioMainWindow::open_project_structure);

    // F: Fit map / Focus selected 3D object
    auto* fit_sc = new QShortcut(QKeySequence(Qt::Key_F), this);
    connect(fit_sc, &QShortcut::activated, this, [this]() {
        int cur = m_tabs->currentIndex();
        if (cur < 0) return;
        auto* w = m_tabs->widget(cur);
        if (auto* scm = qobject_cast<ScmapEditorView*>(w)) {
            scm->fit_view();
        } else if (auto* vp = qobject_cast<ruby::viewport::Viewport3DWidget*>(w)) {
            if (vp->selected_object() >= 0) {
                vp->focus_object(vp->selected_object());
            }
        }
    });

    // Del: Delete selected node / object
    auto* del_sc = new QShortcut(QKeySequence(Qt::Key_Delete), this);
    connect(del_sc, &QShortcut::activated, this, [this]() {
        int cur = m_tabs->currentIndex();
        if (cur < 0) return;
        auto* w = m_tabs->widget(cur);
        if (auto* scm = qobject_cast<ScmapEditorView*>(w)) {
            scm->delete_selected();
        } else if (auto* vp = qobject_cast<ruby::viewport::Viewport3DWidget*>(w)) {
            vp->delete_scene_selection();
        }
    });

    // Ctrl+D: Duplicate scene object
    auto* dup_sc = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_D), this);
    connect(dup_sc, &QShortcut::activated, this, [this]() {
        if (auto* vp = active_viewport()) {
            vp->duplicate_scene_selection();
        }
    });

    // W, E, R: Gizmo modes (Translate, Rotate, Scale)
    auto* w_sc = new QShortcut(QKeySequence(Qt::Key_W), this);
    connect(w_sc, &QShortcut::activated, this, [this]() {
        if (auto* vp = active_viewport()) vp->set_gizmo_mode(0); // Translate
    });
    auto* e_sc = new QShortcut(QKeySequence(Qt::Key_E), this);
    connect(e_sc, &QShortcut::activated, this, [this]() {
        if (auto* vp = active_viewport()) vp->set_gizmo_mode(1); // Rotate
    });
    auto* r_sc = new QShortcut(QKeySequence(Qt::Key_R), this);
    connect(r_sc, &QShortcut::activated, this, [this]() {
        if (auto* vp = active_viewport()) vp->set_gizmo_mode(2); // Scale
    });
}

void StudioMainWindow::changeEvent(QEvent* event) {
    QMainWindow::changeEvent(event);
}

void StudioMainWindow::closeEvent(QCloseEvent* event) {
    save_settings();
    event->accept();
}

void StudioMainWindow::new_project() {
    QString reason;
    if (!ProjectManager::instance().can_create_new_project(&reason)) {
        QMessageBox::critical(this, "Cannot Create New Project", reason);
        return;
    }

    NewProjectWizard wizard(this);
    if (wizard.exec() == QDialog::Accepted) {
        ModProject proj = wizard.get_project();
        QString err;
        if (!ProjectManager::instance().create_project(proj, &err)) {
            QMessageBox::critical(this, "Failed to Create Project", err);
        }
    }
}

void StudioMainWindow::open_project_dialog() {
    QString dir = QFileDialog::getExistingDirectory(
        this, "Open Mod Project",
        ProjectManager::instance().projects_base_dir()
    );
    if (!dir.isEmpty()) {
        open_project(dir);
    }
}

void StudioMainWindow::open_project(const QString& path) {
    if (!ProjectManager::instance().open_project(path)) {
        QMessageBox::warning(this, "Failed to Open Project", "Could not open project at " + path);
    }
}

void StudioMainWindow::close_project() {
    ProjectManager::instance().close_project();
}

void StudioMainWindow::on_project_opened() {
    auto proj = ProjectManager::instance().current_project();
    m_toolbar->set_project_info(proj.id, proj.name);
    m_tree_panel->set_root_path(proj.local_path);
    m_center_stack->setCurrentIndex(1);

    // Show left and bottom docks
    m_project_dock->show();
    m_project_dock->raise();
    m_console_dock->show();
    m_console_dock->raise();

    // Auto-open .scmap if present in project resources
    QString res_dir = proj.local_path + "resources/";
    QDir d(res_dir);
    for (const QString& f : d.entryList(QStringList() << "*.scmap", QDir::Files)) {
        open_file(res_dir + f);
        break;
    }
}

void StudioMainWindow::on_project_closed() {
    m_toolbar->clear_project_info();
    m_tree_panel->set_root_path(QString());
    m_center_stack->setCurrentIndex(0);

    // Hide all tool docks on welcome screen
    m_project_dock->hide();
    m_scene_dock->hide();
    m_template_palette_dock->hide();
    m_inspector_dock->hide();
    m_lighting_dock->hide();
    m_template_inspector_dock->hide();
    m_console_dock->hide();
    m_animation_dock->hide();
}

ruby::viewport::Viewport3DWidget* StudioMainWindow::active_viewport() const {
    int cur = m_tabs->currentIndex();
    if (cur < 0) return nullptr;
    return qobject_cast<ruby::viewport::Viewport3DWidget*>(m_tabs->widget(cur));
}

void StudioMainWindow::open_search_everywhere() {
    if (!ProjectManager::instance().has_project()) {
        m_console_panel->append_line("Open a project to search files.", "warning");
        return;
    }
    m_search_dialog->refresh_files(ProjectManager::instance().current_project().local_path);
    m_search_dialog->exec();
}

void StudioMainWindow::open_project_structure() {
    if (!ProjectManager::instance().has_project()) {
        m_console_panel->append_line("Open a project to view project structure.", "warning");
        return;
    }
    m_project_structure_dialog->load_project(ProjectManager::instance().current_project());
    m_project_structure_dialog->exec();
}

void StudioMainWindow::open_ground_mesh_studio() {
    auto* gm = new ruby::tools::GroundMeshStudio(m_tabs);
    gm->setProperty("filePath", "ground_mesh_studio.swdm");
    connect(gm, &ruby::tools::GroundMeshStudio::groundMeshAddToScene,
            this, &StudioMainWindow::on_ground_mesh_add_to_scene);

    int idx = m_tabs->addTab(gm, StudioTheme::fa_icon("\xef\x97\xbe", QColor(0xE5, 0xA4, 0x3A), 13), "Ground Mesh Studio");
    m_tabs->setCurrentIndex(idx);
    update_right_inspector();
}

void StudioMainWindow::open_new_file_dialog() {
    QString initial_dir = ProjectManager::instance().has_project()
        ? ProjectManager::instance().current_project().local_path + "resources"
        : QDir::homePath();
    ruby::editor::NewFileDialog dlg(this, initial_dir);
    if (dlg.exec() == QDialog::Accepted) {
        QString path = dlg.created_file_path();
        if (!path.isEmpty() && QFile::exists(path)) {
            m_tree_panel->refresh_now();
            open_file(path);
        }
    }
}

void StudioMainWindow::open_model_convert_dialog(const QString& source) {
    auto* dlg = new ruby::editor::ModelConvertDialog(this, source);
    connect(dlg, &ruby::editor::ModelConvertDialog::conversionSucceeded, this, [this](const QString& out_pod) {
        m_tree_panel->refresh_now();
        ProjectManager::instance().push_resource(out_pod);
        m_console_panel->append_line(QString("Model converted and saved to %1").arg(out_pod), "success");
    });
    dlg->exec();
}

void StudioMainWindow::open_doc_viewer() {
    auto* dialog = findChild<ruby::editor::OptionsDialog*>(QString(), Qt::FindDirectChildrenOnly);
    if (!dialog) dialog = new ruby::editor::OptionsDialog(this);
    dialog->openPage(ruby::editor::OptionsPage::EngineDocs);
}

void StudioMainWindow::open_desktop_integration() {
    auto* dialog = findChild<ruby::editor::OptionsDialog*>(QString(), Qt::FindDirectChildrenOnly);
    if (!dialog) dialog = new ruby::editor::OptionsDialog(this);
    dialog->openPage(ruby::editor::OptionsPage::Desktop);
}

void StudioMainWindow::open_node_graph(const QString& file_path) {
    QString path = file_path;
    if (path.isEmpty()) {
        int cur = m_tabs->currentIndex();
        if (cur >= 0) {
            path = m_tabs->widget(cur)->property("filePath").toString();
        }
    }
    if (path.isEmpty() || !ruby::graph::is_graphable_document(path.toStdString())) {
        m_console_panel->append_line("Select or open a .scene or .scl file to view as a node graph.", "warning");
        return;
    }

    auto* canvas = new ruby::graph::GraphyCanvas(m_tabs);
    canvas->setProperty("filePath", path + ".graph");

    const ruby::graph::GraphBuildStyle style{canvas->metrics(), canvas->text_measure()};
    auto g = ruby::graph::build_graph_from_file(path.toStdString(), {}, style);
    if (!g || g->nodes().empty()) {
        m_console_panel->append_line(QString("No graphable entities found in %1").arg(QFileInfo(path).fileName()), "warning");
        delete canvas;
        return;
    }

    canvas->set_graph(g);
    canvas->frame_all();

    QString title = QFileInfo(path).fileName() + " (Graph)";
    int idx = m_tabs->addTab(canvas, StudioTheme::fa_icon("\xef\x84\xa6", QColor(0x00, 0xD2, 0xFF), 13), title);
    m_tabs->setCurrentIndex(idx);
    update_right_inspector();
    m_console_panel->append_line(QString("Opened %1 in Visual Node Graph Editor.").arg(title), "info");
}

void StudioMainWindow::on_template_add_requested(const QString& template_name, const QString& scl_path) {
    Q_UNUSED(scl_path)
    auto* vp = active_viewport();
    if (!vp || !vp->has_scene()) {
        m_console_panel->append_line("Open a .scene in the viewport before adding a template.", "warning");
        return;
    }
    int new_idx = vp->add_template_object(template_name);
    if (new_idx >= 0) {
        m_scene_hierarchy->set_scene(vp->scene());
        m_scene_hierarchy->select_object(new_idx);
        m_scene_inspector->inspect_scene_object(vp->scene(), new_idx);
        m_console_panel->append_line(QString("Spawned template '%1' into scene.").arg(template_name), "success");
    }
}

void StudioMainWindow::on_model_add_requested(const QString& pod_path, const QString& display_name) {
    auto* vp = active_viewport();
    if (!vp || !vp->has_scene()) {
        m_console_panel->append_line("Open a .scene in the viewport before adding a model.", "warning");
        return;
    }
    int new_idx = vp->add_model_object(pod_path, display_name);
    if (new_idx >= 0) {
        m_scene_hierarchy->set_scene(vp->scene());
        m_scene_hierarchy->select_object(new_idx);
        m_scene_inspector->inspect_scene_object(vp->scene(), new_idx);
        m_console_panel->append_line(QString("Spawned model '%1' into scene.").arg(display_name), "success");
    }
}

void StudioMainWindow::on_ground_mesh_add_to_scene(const QString& identifier,
                                                   const QByteArray& scene_bytes,
                                                   double pos_x, double pos_y, double depth) {
    Q_UNUSED(pos_x)
    Q_UNUSED(pos_y)
    Q_UNUSED(depth)

    auto* vp = active_viewport();
    if (!vp) {
        for (int i = 0; i < m_tabs->count(); ++i) {
            if (auto* v = qobject_cast<ruby::viewport::Viewport3DWidget*>(m_tabs->widget(i))) {
                vp = v;
                m_tabs->setCurrentIndex(i);
                break;
            }
        }
    }

    if (!vp || !vp->has_scene()) {
        m_console_panel->append_line("Open a .scene in 3D viewport first, then add the ground mesh.", "warning");
        return;
    }

    av::SceneObject obj;
    {
        QTemporaryFile tmp;
        if (tmp.open()) {
            tmp.write(scene_bytes);
            tmp.flush();
            av::SceneData sd;
            try { sd = av::scene_load(tmp.fileName().toStdString()); } catch (...) {}
            if (!sd.objects.empty()) {
                obj = std::move(sd.objects.front());
            }
        }
    }

    if (obj.components.empty()) {
        m_console_panel->append_line("Ground mesh could not be decoded — generator output invalid.", "error");
        return;
    }

    QString name = identifier.trimmed();
    if (name.isEmpty()) name = "ground_mesh";
    bool taken = false;
    for (const auto& o : vp->scene().objects) {
        if (o.name == name.toStdString()) { taken = true; break; }
    }
    int suffix = 1;
    while (taken) {
        QString cand = QString("%1_%2").arg(name).arg(suffix++);
        taken = false;
        for (const auto& o : vp->scene().objects) {
            if (o.name == cand.toStdString()) { taken = true; break; }
        }
        if (!taken) name = cand;
    }
    obj.name = name.toStdString();

    const auto cam = vp->camera_state();
    obj.pos_x = cam.target[0];
    obj.pos_y = cam.target[1];
    obj.pos_z = 0.0f;

    int new_idx = vp->add_ground_mesh_object(std::move(obj));
    if (new_idx >= 0) {
        m_scene_hierarchy->set_scene(vp->scene());
        m_scene_hierarchy->select_object(new_idx);
        m_scene_inspector->inspect_scene_object(vp->scene(), new_idx);
        m_scene_dock->show();
        m_scene_dock->raise();
        m_inspector_dock->show();
        m_inspector_dock->raise();
        m_console_panel->append_line(QString("Ground mesh '%1' spawned at camera focus in open scene.").arg(name), "success");
    }
}

void StudioMainWindow::open_file(const QString& file_path) {
    // Check if already open
    for (int i = 0; i < m_tabs->count(); ++i) {
        if (m_tabs->widget(i)->property("filePath").toString() == file_path) {
            m_tabs->setCurrentIndex(i);
            return;
        }
    }

    QFileInfo info(file_path);
    QString ext = info.suffix().toLower();
    QString title = info.fileName();

    if (ext == "scmap") {
        QFile f(file_path);
        if (!f.open(QIODevice::ReadOnly)) {
            m_console_panel->append_line(QString("Failed to read %1").arg(file_path), "error");
            return;
        }
        QByteArray data = f.readAll();
        f.close();

        auto* editor = new ScmapEditorView(m_tabs);
        editor->setProperty("filePath", file_path);
        editor->load_bytes(data);
        editor->fit_view();

        int idx = m_tabs->addTab(editor, StudioTheme::fa_icon("\xef\x89\xb9", QColor(0x4F, 0xC3, 0xF7), 13), title);
        m_tabs->setCurrentIndex(idx);

        // Connect editor to inspector
        connect(editor, &ScmapEditorView::nodeSelected, m_scmap_inspector, &ScmapInspector::show_node);
        connect(m_scmap_inspector, &ScmapInspector::nodeChanged, editor, [editor]() {
            editor->update();
        });
        connect(editor, &ScmapEditorView::nodeDoubleClicked, this, [this](const QString& level_name) {
            if (ProjectManager::instance().has_project()) {
                QString proj_res = ProjectManager::instance().current_project().local_path + "resources/";
                QString direct = proj_res + level_name + ".scene";
                if (QFile::exists(direct)) {
                    open_file(direct);
                    return;
                }
                QDirIterator it(proj_res, QStringList() << (level_name + ".scene"), QDir::Files, QDirIterator::Subdirectories);
                if (it.hasNext()) {
                    open_file(it.next());
                    return;
                }
            }
            m_console_panel->append_line(QString("Scene '%1.scene' not found in project resources.").arg(level_name), "warning");
        });

        m_scmap_inspector->set_map(&editor->map());
        update_right_inspector();
        m_console_panel->append_line(QString("Opened %1 in Scmap Editor.").arg(title), "info");
    }
    else if (ext == "scene") {
        auto* vp = new ruby::viewport::Viewport3DWidget(m_tabs);
        vp->setProperty("filePath", file_path);
        vp->load_scene(file_path.toStdString());

        int idx = m_tabs->addTab(vp, StudioTheme::fa_icon("\xef\x86\xb2", QColor(0x5C, 0x9E, 0x5C), 13), title);
        m_tabs->setCurrentIndex(idx);

        // Sync lighting
        vp->set_lighting(m_lighting_panel->lighting());

        // When scene finishes loading
        connect(vp, &ruby::viewport::Viewport3DWidget::sceneLoaded, this, [this, vp](const av::SceneData& sc) {
            m_scene_hierarchy->set_scene(sc);
            QString proj_res = ProjectManager::instance().current_project().local_path + "resources";
            m_template_palette->refresh(sc, { proj_res });
            m_scene_dock->show();
            m_scene_dock->raise();
            m_template_palette_dock->show();
            m_lighting_dock->show();
            m_template_inspector_dock->show();
        });

        // Object selection in viewport -> sync hierarchy, inspector, template inspector
        connect(vp, &ruby::viewport::Viewport3DWidget::sceneObjectSelected, this, [this, vp](int obj_idx) {
            m_scene_hierarchy->select_object(obj_idx);
            if (vp->has_scene()) {
                m_scene_inspector->inspect_scene_object(vp->scene(), obj_idx);
                m_template_inspector->set_scene(vp->scene(), obj_idx, {});
            }
        });

        // Hierarchy selection -> sync viewport & inspector
        connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::objectSelected, vp, &ruby::viewport::Viewport3DWidget::set_selected_object);
        connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::objectVisibilityChanged, vp, &ruby::viewport::Viewport3DWidget::set_scene_object_visibility);
        connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::objectFocusRequested, vp, &ruby::viewport::Viewport3DWidget::focus_object);
        connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::objectDuplicated, vp, &ruby::viewport::Viewport3DWidget::duplicate_scene_object);
        connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::objectDeleted, vp, &ruby::viewport::Viewport3DWidget::delete_scene_object);
        connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::copyRequested, vp, &ruby::viewport::Viewport3DWidget::copy_scene_selection);
        connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::pasteRequested, vp, &ruby::viewport::Viewport3DWidget::paste_scene_selection);
        connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::duplicateRequested, vp, &ruby::viewport::Viewport3DWidget::duplicate_scene_selection);
        connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::deleteRequested, vp, &ruby::viewport::Viewport3DWidget::delete_scene_selection);
        connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::moveRequested, vp, &ruby::viewport::Viewport3DWidget::move_scene_object);

        // Real-time gizmo dragging syncs inspector spinboxes
        connect(vp, &ruby::viewport::Viewport3DWidget::sceneObjectTransformed,
                this, [this](int idx, float px, float py, float pz, float rx, float rz, float ry, float sx, float sy, float sz) {
                    if (m_scene_inspector->current_object_index() == idx) {
                        m_scene_inspector->update_transform(px, py, pz, rx, rz, ry, sx, sy, sz);
                    }
                });

        // Inspector transform edits sync back to viewport
        connect(m_scene_inspector, &ruby::panels::InspectorPanel::objectTransformChanged,
                this, [vp](int idx, float px, float py, float pz, float rx, float rz, float ry, float sx, float sy, float sz) {
                    if (!vp->has_scene()) return;
                    auto& sc = vp->editable_scene();
                    if (idx >= 0 && idx < static_cast<int>(sc.objects.size())) {
                        auto& o = sc.objects[idx];
                        o.pos_x = px; o.pos_y = py; o.pos_z = pz;
                        o.rot_x = rx; o.rot_z = rz; o.rot_y = ry;
                        o.scale_x = sx; o.scale_y = sy; o.scale_z = sz;
                        vp->refresh_edited_object();
                        vp->update();
                    }
                });

        // Model animation loaded -> show animation bar
        connect(vp, &ruby::viewport::Viewport3DWidget::modelLoaded, this, [this, vp](const QString&, int, int) {
            if (vp->frame_count() > 1) {
                m_animation_dock->show();
                m_animation_dock->raise();
                m_animation_controls->set_frame_count(vp->frame_count());
            }
        });

        update_right_inspector();
        m_console_panel->append_line(QString("Opened %1 in 3D Scene Viewport.").arg(title), "info");
    }
    else if (ext == "swdm" || ext == "rbm") {
        auto* gm = new ruby::tools::GroundMeshStudio(m_tabs);
        gm->setProperty("filePath", file_path);
        connect(gm, &ruby::tools::GroundMeshStudio::groundMeshAddToScene,
                this, &StudioMainWindow::on_ground_mesh_add_to_scene);

        int idx = m_tabs->addTab(gm, StudioTheme::fa_icon("\xef\x97\xbe", QColor(0xE5, 0xA4, 0x3A), 13), title);
        m_tabs->setCurrentIndex(idx);
        update_right_inspector();
        m_console_panel->append_line(QString("Opened %1 in Ground Mesh Studio.").arg(title), "info");
    }
    else if (ext == "lua" || ext == "toml" || ext == "txt" || ext == "scl" || ext == "properties" || ext == "json") {
        auto* editor = new StudioCodeEditor(m_tabs);
        editor->setProperty("filePath", file_path);
        editor->load_file(file_path);

        connect(editor, &StudioCodeEditor::fileSaved, this, [this](const QString& path) {
            ProjectManager::instance().push_resource(path);
            m_console_panel->append_line(QString("Saved and pushed %1 to device.").arg(QFileInfo(path).fileName()), "success");
        });
        connect(editor, &StudioCodeEditor::pushRequested, this, [this](const QString& path) {
            ProjectManager::instance().push_resource(path);
            m_console_panel->append_line(QString("Pushed %1 to device.").arg(QFileInfo(path).fileName()), "success");
        });

        QColor icon_col(0x8B, 0x94, 0x9E);
        if (ext == "lua") icon_col = QColor(0x00, 0xD2, 0xFF);
        else if (ext == "toml" || ext == "properties") icon_col = QColor(0xE9, 0x45, 0x60);
        else if (ext == "scl") icon_col = QColor(0x3D, 0xB8, 0x4F);

        int idx = m_tabs->addTab(editor, StudioTheme::fa_icon("\xef\x87\x9c", icon_col, 13), title);
        m_tabs->setCurrentIndex(idx);
        update_right_inspector();
        m_console_panel->append_line(QString("Opened %1 in Code Editor.").arg(title), "info");
    }
    else if (ext == "png" || ext == "jpg" || ext == "pvr") {
        auto* tv = new ruby::panels::TextureViewerPanel(m_tabs);
        tv->setProperty("filePath", file_path);
        tv->load_texture(file_path);

        int idx = m_tabs->addTab(tv, StudioTheme::fa_icon("\xef\x80\xbe", QColor(0x00, 0xD2, 0xFF), 13), title);
        m_tabs->setCurrentIndex(idx);
        update_right_inspector();
    }
    else {
        auto* editor = new StudioCodeEditor(m_tabs);
        editor->setProperty("filePath", file_path);
        editor->load_file(file_path);

        connect(editor, &StudioCodeEditor::fileSaved, this, [this](const QString& path) {
            ProjectManager::instance().push_resource(path);
            m_console_panel->append_line(QString("Saved and pushed %1 to device.").arg(QFileInfo(path).fileName()), "success");
        });
        connect(editor, &StudioCodeEditor::pushRequested, this, [this](const QString& path) {
            ProjectManager::instance().push_resource(path);
            m_console_panel->append_line(QString("Pushed %1 to device.").arg(QFileInfo(path).fileName()), "success");
        });

        int idx = m_tabs->addTab(editor, StudioTheme::fa_icon("\xef\x85\x9b", QColor(0x8B, 0x94, 0x9E), 13), title);
        m_tabs->setCurrentIndex(idx);
        update_right_inspector();
    }
}

void StudioMainWindow::on_tab_close_requested(int index) {
    auto* w = m_tabs->widget(index);
    m_tabs->removeTab(index);
    delete w;
    if (m_tabs->count() == 0 && m_center_stack) {
        m_center_stack->setCurrentIndex(0);
    }
    update_right_inspector();
}

void StudioMainWindow::on_tab_current_changed(int index) {
    Q_UNUSED(index)
    update_right_inspector();
}

void StudioMainWindow::update_right_inspector() {
    int cur = m_tabs->currentIndex();
    if (cur < 0) {
        m_inspector_dock->hide();
        m_scene_dock->hide();
        m_template_palette_dock->hide();
        m_lighting_dock->hide();
        m_template_inspector_dock->hide();
        return;
    }

    auto* w = m_tabs->widget(cur);
    if (auto* scm = qobject_cast<ScmapEditorView*>(w)) {
        m_scmap_inspector->set_map(&scm->map());
        m_inspector_stack->setCurrentIndex(1); // Scmap inspector
        m_inspector_dock->show();
        m_inspector_dock->raise();
    }
    else if (auto* vp = qobject_cast<ruby::viewport::Viewport3DWidget*>(w)) {
        if (vp->has_scene()) {
            m_scene_inspector->inspect_scene(vp->scene());
            m_scene_hierarchy->set_scene(vp->scene());
            if (vp->selected_object() >= 0) {
                m_scene_hierarchy->select_object(vp->selected_object());
                m_scene_inspector->inspect_scene_object(vp->scene(), vp->selected_object());
                m_template_inspector->set_scene(vp->scene(), vp->selected_object(), {});
            }
        }
        m_inspector_stack->setCurrentIndex(2); // Scene inspector
        m_scene_dock->show();
        m_template_palette_dock->show();
        m_inspector_dock->show();
        m_lighting_dock->show();
        m_template_inspector_dock->show();
    }
    else {
        m_inspector_stack->setCurrentIndex(0);
    }
}

void StudioMainWindow::save_active_document() {
    int cur = m_tabs->currentIndex();
    if (cur < 0) return;

    auto* w = m_tabs->widget(cur);
    QString path = w->property("filePath").toString();
    if (path.isEmpty()) return;

    if (auto* scm = qobject_cast<ScmapEditorView*>(w)) {
        QByteArray bytes = scmap::encode_bytes(scm->map());
        QFile f(path);
        if (f.open(QIODevice::WriteOnly)) {
            f.write(bytes);
            f.close();
            ProjectManager::instance().push_resource(path);
            m_console_panel->append_line(QString("Saved and pushed %1 to device.").arg(QFileInfo(path).fileName()), "success");
        }
    }
    else if (auto* vp = qobject_cast<ruby::viewport::Viewport3DWidget*>(w)) {
        if (vp->has_scene()) {
            if (av::scene_save(path.toStdString(), vp->scene())) {
                vp->mark_scene_saved(path.toStdString());
                ProjectManager::instance().push_resource(path);
                m_console_panel->append_line(QString("Saved and pushed scene %1 to device.").arg(QFileInfo(path).fileName()), "success");
            }
        }
    }
    else if (auto* code = qobject_cast<StudioCodeEditor*>(w)) {
        if (code->save_file()) {
            ProjectManager::instance().push_resource(path);
            m_console_panel->append_line(QString("Saved and pushed %1 to device.").arg(QFileInfo(path).fileName()), "success");
        }
    }
}

void StudioMainWindow::sync_all() {
    ProjectManager::instance().push_all_resources();
    m_console_panel->append_line("Pushed all modified resources to device.", "success");
}

void StudioMainWindow::export_mod_zip() {
    if (!ProjectManager::instance().has_project()) {
        QMessageBox::warning(this, "No Project", "Open a project first to export it as a .zip mod.");
        return;
    }

    auto proj = ProjectManager::instance().current_project();
    QString default_name = QString("%1_v%2.zip").arg(proj.id, proj.version);
    QString path = QFileDialog::getSaveFileName(this, "Export Mod as .zip", QDir::homePath() + "/" + default_name, "ZIP Archives (*.zip)");
    if (!path.isEmpty()) {
        ProjectManager::instance().export_mod_zip(path);
    }
}

void StudioMainWindow::launch_on_device() {
    AdbManager::instance().launch_scrcpy();
    m_console_panel->append_line("Launching Kiwi Launcher on device...", "info");
}

void StudioMainWindow::restore_settings() {
    QSettings s("Touchfoo", "SwordigoStudio");
    restoreGeometry(s.value("geometry").toByteArray());
    restoreState(s.value("windowState").toByteArray());
}

void StudioMainWindow::save_settings() {
    QSettings s("Touchfoo", "SwordigoStudio");
    s.setValue("geometry", saveGeometry());
    s.setValue("windowState", saveState());
}