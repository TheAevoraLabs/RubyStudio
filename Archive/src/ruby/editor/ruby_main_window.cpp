// ============================================================================
// ruby_main_window.cpp — Main Studio Window Implementation
// ============================================================================

#include "ruby_main_window.h"
#include "ruby/viewport/viewport_3d_widget.h"
#include "ruby/editor/script_ide_widget.h"
#include "ruby/panels/asset_browser_panel.h"
#include "ruby/panels/inspector_panel.h"
#include "ruby/panels/animation_control_bar.h"
#include "ruby/panels/texture_viewer_panel.h"
#include "ruby/panels/audio_viewer_panel.h"
#include "ruby/panels/scene_hierarchy_panel.h"
#include "ruby/panels/template_palette_panel.h"
#include "ruby/panels/template_inspector_panel.h"
#include "ruby/panels/console_panel.h"
#include "ruby/panels/lighting_panel.h"
#include "ruby/panels/local_history_panel.h"
#include "ruby/git/ruby_git.h"
#include "ruby/editor/ruby_title_bar.h"
#include "ruby/core/project_context.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <QCryptographicHash>
#include "ruby/tools/ruby_tools_workspace.h"
#include "ruby/editor/doc_viewer_dialog.h"
#include "ruby/editor/new_file_dialog.h"
#include "ruby/editor/model_convert_dialog.h"
#include "ruby/editor/desktop_integration_dialog.h"
#include "ruby/editor/studio_idle_widget.h"
#include "ruby/theme/ruby_theme.h"
#include <QActionGroup>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include "ruby/editor/apk_session_panel.h"
#include "ruby/panels/object_scripts_dialog.h"
#include "ruby/panels/ground_mesh_color_dialog.h"
#include "ruby/panels/scene_imports_dialog.h"
#include <QInputDialog>
#include "tools/scene_loader.h"      // av::scene_serialize / scene_save (structured edits)
#include "tools/scene_workspace.h"   // swk::recompute_ground_mesh_geometry
#include "tools/filerift.h"          // decode_protobuf — structured RAM → FileRift text
#include "studio/studio_theme.h"
#include "scmap/scmap_editor_view.h"
#include "scmap/scmap_inspector.h"
#include "scmap/scmap_codec.h"
#include "gamedata/gamedata_editor_widget.h"
#include "gamedata/gamedata_codec.h"
#include "adb/adb_manager.h"
#include "studio/project_manager.h"
#include "studio/project_structure_dialog.h"
#include "studio/search_everywhere_dialog.h"
#include "studio/new_project_wizard.h"
#include "studio/delete_mod_dialog.h"
#include <QShortcut>
#include "ruby/graph/graphy_canvas.h"
#include "ruby/graph/graphy_scene_builder.h"   // .scene/.scl binary -> Graph (no Python)
#include <fstream>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QSaveFile>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QSettings>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QApplication>
#include <QGuiApplication>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QWindow>
#include <thread>
#include <QStyle>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QCheckBox>
#include <QScrollArea>
#include <QSplitter>
#include <QPainter>
#include <QPixmap>
#include <QIcon>
#include <QTimer>
#include <QPolygonF>

namespace ruby {

static QString filerift_type_for_path(const QString& path) {
    return QString::fromStdString(::filerift::detect_filetype(path.toStdString()));
}

RubyMainWindow::RubyMainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
    setWindowTitle("Swordigo Studio");
    setWindowIcon(QIcon(StudioTheme::app_logo(128)));
    resize(1440, 900);
    // Rich docking: tabs, nesting, animation and grouped dragging so every
    // panel can be torn off, floated anywhere, and re-docked freely.
    setDockOptions(QMainWindow::AllowNestedDocks | QMainWindow::AllowTabbedDocks |
                   QMainWindow::AnimatedDocks | QMainWindow::GroupedDragging);

    // ── IDE-style hierarchy ────────────────────────────────────────────────
    // Document bar (one tab per open file) sits ABOVE the viewing-mode tabs.
    m_central = new QWidget(this);
    auto* central_layout = new QVBoxLayout(m_central);
    central_layout->setContentsMargins(0, 0, 0, 0);
    central_layout->setSpacing(0);

    m_doc_tabs = new QTabBar(m_central);
    m_doc_tabs->setTabsClosable(true);
    m_doc_tabs->setMovable(true);
    m_doc_tabs->setExpanding(false);
    m_doc_tabs->setDocumentMode(true);
    m_doc_tabs->setUsesScrollButtons(true);
    m_doc_tabs->setVisible(false);
    m_doc_tabs->setStyleSheet(QString(
        "QTabBar::tab { background: #0F131D; color: #8B949E; border: 1px solid #1A212E; border-bottom: 2px solid transparent; padding: 6px 14px 6px 12px; margin-right: 2px; border-top-left-radius: 4px; border-top-right-radius: 4px; font-size: 11px; }"
        "QTabBar::tab:selected { background: #141A26; color: #FFFFFF; border-bottom: 2px solid #4D9DE0; font-weight: bold; }"
        "QTabBar::tab:hover:!selected { background: #18202D; color: #F0F6FC; }"
        "QTabBar::close-button { image: url(%1); subcontrol-position: right; subcontrol-origin: padding; margin-left: 8px; width: 18px; height: 18px; min-width: 18px; min-height: 18px; padding: 2px; border-radius: 4px; }"
        "QTabBar::close-button:hover { image: url(%2); background-color: #E81123; border-radius: 4px; }"
    ).arg(StudioTheme::tab_close_icon_path(), StudioTheme::tab_close_hover_icon_path()));
    central_layout->addWidget(m_doc_tabs);

    m_mode_tabs = new QTabWidget(m_central);
    m_mode_tabs->setTabsClosable(false);
    m_mode_tabs->setMovable(true);
    m_mode_tabs->setDocumentMode(true);

    // Mode pages use small stacks so an "unsupported here" notice can replace
    // the viewer content when the active document can't open in that mode.
    m_viewport_3d = new ruby::viewport::Viewport3DWidget(m_central);
    auto* page_3d = new QWidget(m_central);
    {
        auto* layout = new QVBoxLayout(page_3d);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);

        // ── Model Top Bar (visible when viewing a 3D model/POD in the viewport) ──
        m_model_top_bar = new QWidget(page_3d);
        m_model_top_bar->setObjectName(QStringLiteral("modelTopBar"));
        m_model_top_bar->setStyleSheet(QStringLiteral(
            "QWidget#modelTopBar { background: #16181d; border-bottom: 1px solid #282c34; min-height: 34px; max-height: 34px; }"
            "QLabel { color: #abb2bf; font-size: 11px; }"
            "QPushButton#modelConvertBtn { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #2962ff, stop:1 #00b0ff); "
            "  color: #ffffff; border: none; border-radius: 4px; padding: 4px 12px; font-weight: bold; font-size: 11px; }"
            "QPushButton#modelConvertBtn:hover { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #3d74ff, stop:1 #1ec0ff); }"
            "QPushButton#modelResetCamBtn { background: #282c34; color: #abb2bf; border: 1px solid #3e4451; "
            "  border-radius: 4px; padding: 4px 10px; font-size: 11px; }"
            "QPushButton#modelResetCamBtn:hover { background: #323742; color: #e5e9f0; }"));

        auto* bar_layout = new QHBoxLayout(m_model_top_bar);
        bar_layout->setContentsMargins(12, 3, 12, 3);
        bar_layout->setSpacing(10);

        m_model_name_label = new QLabel(m_model_top_bar);
        m_model_name_label->setStyleSheet(QStringLiteral("font-weight: bold; color: #e5e9f0; font-size: 12px;"));

        m_model_format_badge = new QLabel(m_model_top_bar);
        m_model_format_badge->setStyleSheet(QStringLiteral("background: #282c34; color: #61afef; border-radius: 3px; padding: 1px 6px; font-size: 10px; font-weight: bold;"));

        m_model_stats_label = new QLabel(m_model_top_bar);
        m_model_stats_label->setStyleSheet(QStringLiteral("color: #7d8492; font-size: 11px;"));

        bar_layout->addWidget(m_model_name_label);
        bar_layout->addWidget(m_model_format_badge);
        bar_layout->addWidget(m_model_stats_label);
        bar_layout->addStretch(1);

        auto* reset_cam_btn = new QPushButton(QStringLiteral("⟲ Reset Camera"), m_model_top_bar);
        reset_cam_btn->setObjectName(QStringLiteral("modelResetCamBtn"));
        reset_cam_btn->setCursor(Qt::PointingHandCursor);
        connect(reset_cam_btn, &QPushButton::clicked, m_viewport_3d, &ruby::viewport::Viewport3DWidget::reset_camera);
        bar_layout->addWidget(reset_cam_btn);

        m_model_convert_btn = new QPushButton(QStringLiteral("✦ Convert to Game POD..."), m_model_top_bar);
        m_model_convert_btn->setObjectName(QStringLiteral("modelConvertBtn"));
        m_model_convert_btn->setCursor(Qt::PointingHandCursor);
        m_model_convert_btn->setToolTip(QStringLiteral("Open conversion dialog to scale and export this 3D model with ETC1 compressed PVR textures."));
        connect(m_model_convert_btn, &QPushButton::clicked, this, [this]() {
            QString src_path;
            if (m_active_doc >= 0 && m_active_doc < m_docs.size()) {
                src_path = m_docs[m_active_doc].path;
            }
            onConvertModel(src_path);
        });
        bar_layout->addWidget(m_model_convert_btn);

        m_model_top_bar->setVisible(false);
        layout->addWidget(m_model_top_bar);

        m_3d_stack = new QStackedWidget(page_3d);
        m_3d_notice = new QLabel(page_3d);
        m_3d_notice->setAlignment(Qt::AlignCenter);
        m_3d_notice->setWordWrap(true);
        m_3d_notice->setStyleSheet("QLabel { color:#9aa3b2; font-size:14px; padding:24px; }");
        m_3d_stack->addWidget(m_viewport_3d);   // StackView
        m_3d_stack->addWidget(m_3d_notice);     // StackNotice
        layout->addWidget(m_3d_stack, 1);
    }
    m_mode_tabs->addTab(page_3d, "3D Viewport");

    m_script_ide = new ruby::editor::ScriptIDEWidget(m_central);
    auto* page_ide = new QWidget(m_central);
    {
        auto* layout = new QVBoxLayout(page_ide);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        m_ide_stack = new QStackedWidget(page_ide);
        m_ide_notice = new QLabel(page_ide);
        m_ide_notice->setAlignment(Qt::AlignCenter);
        m_ide_notice->setWordWrap(true);
        m_ide_notice->setStyleSheet("QLabel { color:#9aa3b2; font-size:14px; padding:24px; }");
        m_ide_stack->addWidget(m_script_ide);   // StackView
        m_ide_stack->addWidget(m_ide_notice);   // StackNotice
        layout->addWidget(m_ide_stack, 1);

        auto* bottom_bar = new QWidget(page_ide);
        bottom_bar->setStyleSheet("QWidget { background:#14171d; border-top:1px solid #262b34; }");
        auto* bar_layout = new QHBoxLayout(bottom_bar);
        bar_layout->setContentsMargins(8, 2, 10, 2);
        bar_layout->setSpacing(12);

        m_ide_status = new QLabel("No file open", bottom_bar);
        m_ide_status->setStyleSheet("QLabel { color:#7d8492; border:none; background:transparent; font-size:12px; }");
        bar_layout->addWidget(m_ide_status, 1);

        m_filerift_toggle = new QCheckBox("FileRift: Encode to Binary on Save", bottom_bar);
        m_filerift_toggle->setChecked(true);
        m_filerift_toggle->setCursor(Qt::PointingHandCursor);
        m_filerift_toggle->setStyleSheet(
            "QCheckBox { color:#abb2bf; font-size:12px; spacing:6px; border:none; background:transparent; }"
            "QCheckBox:disabled { color:#5c6370; }"
            "QCheckBox::indicator { width:13px; height:13px; border-radius:3px; border:1px solid #3e4451; background:#1e2227; }"
            "QCheckBox::indicator:checked { background:#61afef; border-color:#61afef; }"
            "QCheckBox::indicator:disabled { background:#181a1f; border-color:#282c34; }"
        );
        connect(m_filerift_toggle, &QCheckBox::toggled, this, [this](bool checked) {
            if (m_active_doc >= 0 && m_active_doc < m_docs.size()) {
                RubyDocEntry& doc = m_docs[m_active_doc];
                doc.encode_filerift = checked;
                m_script_ide->set_filerift_encode_on_save(checked);
                update_filerift_toggle_ui();
                // Binary-format types can never be saved as raw text — warn
                // immediately so the user doesn't discover it at save time.
                if (!checked) {
                    const QString fr_type = filerift_type_for_path(doc.path);
                    const bool binary_format = doc.kind == "scene" || !fr_type.isEmpty() ||
                                               !m_script_types.value(doc.path).isEmpty();
                    if (binary_format) {
                        ruby::core::ProjectContext::instance().set_status(
                            "Warning: Raw Text saves are blocked for " +
                            QFileInfo(doc.path).fileName() +
                            " — it is a binary format the engine must load.");
                    }
                }
            }
        });
        bar_layout->addWidget(m_filerift_toggle);

        layout->addWidget(bottom_bar);
    }
    m_mode_tabs->addTab(page_ide, "Script IDE");

    m_texture_viewer = new ruby::panels::TextureViewerPanel(m_central);
    auto* page_texture = new QWidget(m_central);
    {
        auto* layout = new QVBoxLayout(page_texture);
        layout->setContentsMargins(0, 0, 0, 0);
        m_tex_stack = new QStackedWidget(page_texture);
        m_tex_notice = new QLabel(page_texture);
        m_tex_notice->setAlignment(Qt::AlignCenter);
        m_tex_notice->setWordWrap(true);
        m_tex_notice->setStyleSheet("QLabel { color:#9aa3b2; font-size:14px; padding:24px; }");
        m_tex_stack->addWidget(m_texture_viewer); // StackView
        m_tex_stack->addWidget(m_tex_notice);     // StackNotice
        layout->addWidget(m_tex_stack);
    }
    m_mode_tabs->addTab(page_texture, "Texture Viewer");

    // Authoring tools become a full central page (not a cramped dock).
    m_tools = new ruby::tools::RubyToolsWorkspace(m_central);
    m_mode_tabs->addTab(m_tools, "Scene Tools");

    // Audio Viewer: WAV / MP3 / OGG playback with waveform (ImGui asset
    // viewer parity). Lives at the end so the 3D/IDE/texture/tools indices
    // above never shift.
    m_audio_viewer = new ruby::panels::AudioViewerPanel(m_central);
    auto* page_audio = new QWidget(m_central);
    {
        auto* layout = new QVBoxLayout(page_audio);
        layout->setContentsMargins(0, 0, 0, 0);
        m_audio_stack = new QStackedWidget(page_audio);
        m_audio_notice = new QLabel(page_audio);
        m_audio_notice->setAlignment(Qt::AlignCenter);
        m_audio_notice->setWordWrap(true);
        m_audio_notice->setStyleSheet("QLabel { color:#9aa3b2; font-size:14px; padding:24px; }");
        m_audio_stack->addWidget(m_audio_viewer); // StackView
        m_audio_stack->addWidget(m_audio_notice); // StackNotice
        layout->addWidget(m_audio_stack);
    }
    m_mode_tabs->addTab(page_audio, "Audio Viewer");
    // Decode results feed the status bar / console.
    connect(m_audio_viewer, &ruby::panels::AudioViewerPanel::loadFinished,
            this, [this](const QString& path, bool ok, const QString& detail) {
                const QString msg = ok
                    ? "Loaded audio: " + QFileInfo(path).fileName() +
                      (detail.isEmpty() ? QString() : " \u2014 " + detail)
                    : "Could not load audio: " + QFileInfo(path).fileName() +
                      (detail.isEmpty() ? QString() : " \u2014 " + detail);
                ruby::core::ProjectContext::instance().set_status(msg);
            });

    // Node Graph Editor (Graphy Unreal-style visual node editor). The canvas
    // shows the graph of the ACTIVE document: a .scene becomes a Scene → Entity
    // → Component tree, a .scl becomes a Library → Template → Component tree.
    // Documents with no graph get a notice page instead of a stale demo graph.
    m_graph_canvas = new ruby::graph::GraphyCanvas(m_central);
    auto* page_graph = new QWidget(m_central);
    {
        auto* layout = new QVBoxLayout(page_graph);
        layout->setContentsMargins(0, 0, 0, 0);
        m_graph_stack = new QStackedWidget(page_graph);
        m_graph_notice = new QLabel(page_graph);
        m_graph_notice->setAlignment(Qt::AlignCenter);
        m_graph_notice->setWordWrap(true);
        m_graph_notice->setStyleSheet("QLabel { color:#9aa3b2; font-size:14px; padding:24px; }");
        m_graph_stack->addWidget(m_graph_canvas); // StackView
        m_graph_stack->addWidget(m_graph_notice); // StackNotice
        layout->addWidget(m_graph_stack);
    }
    m_mode_tabs->addTab(page_graph, "Node Graph");

    // Level Map (Scmap Editor)
    m_scmap_view = new ScmapEditorView(m_central);
    m_mode_tabs->addTab(m_scmap_view, "Level Map");
    connect(m_scmap_view, &ScmapEditorView::nodeDoubleClicked,
            this, &RubyMainWindow::onScmapLevelDoubleClicked);
    connect(m_scmap_view, &ScmapEditorView::openSceneRequested,
            this, &RubyMainWindow::onScmapLevelDoubleClicked);
    connect(m_scmap_view, &ScmapEditorView::nodeSelected,
            this, [this](const QString& lvl) {
                if (m_scmap_inspector) {
                    m_scmap_inspector->show_node(lvl);
                    if (m_scmap_inspector_dock) {
                        m_scmap_inspector_dock->show();
                        m_scmap_inspector_dock->raise();
                    }
                }
            });
    connect(m_scmap_view, &ScmapEditorView::mapModified,
            this, [this]() {
                if (m_active_doc >= 0 && m_active_doc < m_docs.size()) {
                    m_dirty_scripts.insert(m_docs[m_active_doc].path);
                    refresh_tab_labels();
                }
            });

    // Game Data Editor (.gdata)
    m_gamedata_editor = new GameDataEditorWidget(m_central);
    m_mode_tabs->addTab(m_gamedata_editor, "Game Data");
    connect(m_gamedata_editor, &GameDataEditorWidget::dataModified, this, [this]() {
        if (m_active_doc >= 0 && m_active_doc < m_docs.size()) {
            m_dirty_scripts.insert(m_docs[m_active_doc].path);
            refresh_tab_labels();
        }
    });
    connect(m_gamedata_editor, &GameDataEditorWidget::saveRequested, this, &RubyMainWindow::onSaveFile);

    // Central stack: displays m_idle_widget when no documents are open, or m_mode_tabs when files are active
    m_central_stack = new QStackedWidget(m_central);
    m_idle_widget = new ruby::editor::StudioIdleWidget(m_central);
    m_central_stack->addWidget(m_idle_widget); // Index 0: Idle / No file open
    m_central_stack->addWidget(m_mode_tabs);   // Index 1: Active document viewers
    m_central_stack->setCurrentIndex(0);

    connect(m_idle_widget, &ruby::editor::StudioIdleWidget::newProjectRequested,
            this, &RubyMainWindow::onNewProject);
    connect(m_idle_widget, &ruby::editor::StudioIdleWidget::openProjectRequested,
            this, &RubyMainWindow::onOpenProject);
    connect(m_idle_widget, &ruby::editor::StudioIdleWidget::searchEverywhereRequested,
            this, &RubyMainWindow::onSearchEverywhere);
    connect(m_idle_widget, &ruby::editor::StudioIdleWidget::openRecentProjectRequested,
            this, &RubyMainWindow::onOpenRecentProject);
    connect(m_idle_widget, &ruby::editor::StudioIdleWidget::deleteModRequested,
            this, [this](const QString& id) {
                DeleteModDialog dlg(this);
                dlg.set_selected_mod(id);
                connect(&dlg, &DeleteModDialog::modDeleted, this, [this](const QString& mod_id) {
                    if (ProjectManager::instance().has_project() && ProjectManager::instance().current_project().id == mod_id) {
                        onCloseProject();
                    }
                    if (m_idle_widget) m_idle_widget->refresh();
                });
                dlg.exec();
            });

    central_layout->addWidget(m_central_stack, 1);
    setCentralWidget(m_central);

    connect(m_doc_tabs, &QTabBar::currentChanged,
            this, [this](int index) { activate_document(index); });
    connect(m_doc_tabs, &QTabBar::tabCloseRequested,
            this, [this](int index) { close_document(index); });
    // Switching modes never shows stale content: re-sync what each mode page
    // displays for the ACTIVE document.
    connect(m_mode_tabs, &QTabWidget::currentChanged,
            this, [this](int tab_idx) {
                if (m_active_doc >= 0 && m_active_doc < m_docs.size()) {
                    m_docs[m_active_doc].active_mode_tab = tab_idx;
                }
                if (tab_idx == 3 && m_viewport_3d && m_viewport_3d->has_scene()) {
                    const auto cam = m_viewport_3d->camera_state();
                    if (m_tools) m_tools->set_scene_camera_focus(cam.target[0], cam.target[1]);
                }
                if (tab_idx == 1 && m_active_doc >= 0 && m_active_doc < m_docs.size()) {
                    load_doc_into_ide(m_active_doc);
                } else if (tab_idx != 1) {
                    snapshot_active_script();
                }
                // SCL scene sync: flipping from FileRift text to the 3D
                // viewport shows unsaved text edits (re-encoded in memory,
                // never saved to disk) so the visual editor never goes stale.
                if (tab_idx == 0 && m_active_doc >= 0 && m_active_doc < m_docs.size() &&
                    m_docs[m_active_doc].kind == "scene") {
                    apply_unsaved_scene_text_to_viewport(m_docs[m_active_doc].path);
                }
                // Audio Viewer: (re)load the active audio document when the
                // tab is entered; leaving it silences playback (hideEvent is
                // a safety net for occluded/minimized windows).
                if (tab_idx == 4 && m_active_doc >= 0 && m_active_doc < m_docs.size() &&
                    m_docs[m_active_doc].kind == "audio") {
                    m_audio_viewer->load_audio(m_docs[m_active_doc].path);
                } else if (tab_idx != 4 && m_audio_viewer) {
                    m_audio_viewer->stop();
                }
                sync_views();
            });
    // Leaving the Script IDE content (notice page shown) preserves unsaved
    // text in the per-document buffer before the editor is re-pointed.
    connect(m_ide_stack, &QStackedWidget::currentChanged,
            this, [this](int) { snapshot_active_script(); });
    // Real-time dirty state tracking for editor tabs
    connect(m_script_ide->document(), &QTextDocument::modificationChanged,
            this, [this](bool modified) {
                if (m_loading_doc) return;
                const QString path = m_script_ide->current_file_path();
                if (path.isEmpty()) return;
                if (modified) {
                    m_dirty_scripts.insert(path);
                } else {
                    m_dirty_scripts.remove(path);
                }
                refresh_tab_labels();
            });
    connect(m_script_ide, &QPlainTextEdit::textChanged,
            this, [this]() {
                if (m_loading_doc) return;
                const QString path = m_script_ide->current_file_path();
                if (path.isEmpty()) return;
                // Typing can change a document's shape (an added Component, a moved
                // object), so the cached Node Graph is no longer trustworthy.
                invalidate_graph_view();
                if (m_script_ide->document()->isModified()) {
                    if (!m_dirty_scripts.contains(path)) {
                        m_dirty_scripts.insert(path);
                        refresh_tab_labels();
                    }
                }
            });
    // File loads are asynchronous (charter rule 1): cache the RAM buffer into
    // the per-document store the moment the widget finishes adopting content.
    connect(m_script_ide, &ruby::editor::ScriptIDEWidget::documentLoaded,
            this, [this](const QString& path) {
                if (path.isEmpty()) return;
                if (!m_script_ide->current_filerift_type().isEmpty() &&
                    m_script_types.value(path).isEmpty()) {
                    m_script_types[path] = m_script_ide->current_filerift_type();
                    update_filerift_toggle_ui();
                }
                if (m_script_buffers.contains(path)) return;  // already cached
                m_script_buffers[path] = m_script_ide->full_text();
            });
    // Cursor position & live FileRift diagnostics feed the IDE status line
    auto update_ide_status = [this]() {
        if (!m_ide_status) return;
        QTextCursor c = m_script_ide->textCursor();
        const QString file = QFileInfo(m_script_ide->current_file_path()).fileName();
        int errors = 0, warnings = 0;
        for (const auto& d : m_script_ide->diagnostics()) {
            if (d.severity == ruby::filerift::Diagnostic::Error) ++errors;
            else if (d.severity == ruby::filerift::Diagnostic::Warning) ++warnings;
        }
        QString diag_str;
        if (errors > 0 || warnings > 0) {
            diag_str = QString("   ·   <span style='color:%1'>%2 Errors</span>, <span style='color:%3'>%4 Warnings</span>")
                .arg(errors > 0 ? "#e06c75" : "#5c6370")
                .arg(errors)
                .arg(warnings > 0 ? "#e5c07b" : "#5c6370")
                .arg(warnings);
        } else {
            diag_str = QStringLiteral("   ·   <span style='color:#98c379'>✓ FileRift Verified</span>");
        }
        if (m_script_ide->has_lua_chunks()) {
            diag_str += QStringLiteral("   ·   <span style='color:#61afef'>$ Lua Chunks</span>");
        }
        m_ide_status->setText(QString("%1   ·   Ln %2, Col %3%4   ·   UTF-8   ·   Ctrl+Space Autocomplete")
            .arg(file.isEmpty() ? "untitled" : file)
            .arg(c.blockNumber() + 1).arg(c.positionInBlock() + 1)
            .arg(diag_str));
    };
    connect(m_script_ide, &QPlainTextEdit::cursorPositionChanged, this, update_ide_status);
    connect(m_script_ide, &ruby::editor::ScriptIDEWidget::analysisCompleted, this, update_ide_status);

    m_search_everywhere_act = new QAction(tr("Search &Everywhere..."), this);
    m_search_everywhere_act->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N));
    m_search_everywhere_act->setShortcutContext(Qt::ApplicationShortcut);
    connect(m_search_everywhere_act, &QAction::triggered, this, &RubyMainWindow::onSearchEverywhere);
    addAction(m_search_everywhere_act);

    m_jump_to_object_act = new QAction(tr("&Jump to Object..."), this);
    m_jump_to_object_act->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_J));
    m_jump_to_object_act->setShortcutContext(Qt::ApplicationShortcut);
    connect(m_jump_to_object_act, &QAction::triggered, this, &RubyMainWindow::onJumpToObject);
    addAction(m_jump_to_object_act);

    m_add_object_act = new QAction(tr("Create &New Object..."), this);
    m_add_object_act->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_N));
    m_add_object_act->setShortcutContext(Qt::ApplicationShortcut);
    connect(m_add_object_act, &QAction::triggered, this, &RubyMainWindow::onAddObject);
    addAction(m_add_object_act);

    auto* se_shortcut_p = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_P), this);
    se_shortcut_p->setContext(Qt::ApplicationShortcut);
    connect(se_shortcut_p, &QShortcut::activated, this, &RubyMainWindow::onSearchEverywhere);

    auto* menu_bar = new QMenuBar(this);
    setup_menus(menu_bar);

    // APK session badge (master TODO 4.1a): sits permanently in the status
    // bar, hidden until an APK is imported. Created before the menus so the
    // File ▸ Import APK… action can hand straight to it.
    m_apk_session = new ruby::editor::ApkSessionPanel(this);
    statusBar()->addPermanentWidget(m_apk_session);
    connect(m_apk_session, &ruby::editor::ApkSessionPanel::sessionChanged,
            this, [this](bool active) {
                if (m_export_apk_act) m_export_apk_act->setEnabled(active);
            });
    connect(m_apk_session, &ruby::editor::ApkSessionPanel::statusMessage,
            this, [this](const QString& msg, int ms) {
                ruby::core::ProjectContext::instance().set_status(msg, ms);
            });

    auto* top_toolbar = addToolBar("TopBar");
    top_toolbar->setObjectName(QStringLiteral("TopBarToolbar"));
    top_toolbar->setMovable(false);
    top_toolbar->setFloatable(false);
    auto* title_bar = new ruby::editor::RubyTitleBar(this, menu_bar);
    connect(title_bar, &ruby::editor::RubyTitleBar::newProjectRequested, this, &RubyMainWindow::onNewProject);
    connect(title_bar, &ruby::editor::RubyTitleBar::openProjectRequested, this, &RubyMainWindow::onOpenProject);
    top_toolbar->addWidget(title_bar);

    m_adb_status_label = new QLabel(this);
    m_adb_status_label->setStyleSheet("QLabel { color: #888; font-size: 11px; padding: 2px 8px; font-weight: bold; }");
    m_adb_status_label->setCursor(Qt::PointingHandCursor);
    statusBar()->addPermanentWidget(m_adb_status_label);
    connect(&AdbManager::instance(), &AdbManager::deviceConnected, this, &RubyMainWindow::update_adb_device_status);
    connect(&AdbManager::instance(), &AdbManager::deviceDisconnected, this, &RubyMainWindow::update_adb_device_status);
    update_adb_device_status();

    // ── Dedicated Left Status Indication (same bar as ADB, left aligned) ──
    m_status_label = new QLabel(this);
    m_status_label->setObjectName("BottomStatusLabel");
    m_status_label->setStyleSheet("QLabel { color: #94a3b8; font-size: 11px; padding: 2px 10px; font-weight: 600; background: transparent; }");
    m_status_label->setText(tr("Ready"));
    statusBar()->addWidget(m_status_label);

    connect(&ProjectManager::instance(), &ProjectManager::statusMessage,
            this, [this](const QString& msg, const QString& level) {
                QString col = "#cbd5e1";
                if (level == "success") col = "#4ade80";
                else if (level == "warning") col = "#fbbf24";
                else if (level == "error") col = "#f87171";
                set_status_indication(msg, col, 4000);
            });

    // ── Global Keybindings ──
    auto* sc_close_tab = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_W), this);
    connect(sc_close_tab, &QShortcut::activated, this, [this]() {
        if (m_active_doc >= 0) close_document(m_active_doc);
    });

    auto* sc_close_all = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_W), this);
    connect(sc_close_all, &QShortcut::activated, this, [this]() {
        while (!m_docs.isEmpty()) close_document(0);
    });

    auto* sc_next_tab = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Tab), this);
    connect(sc_next_tab, &QShortcut::activated, this, [this]() {
        if (m_docs.size() > 1) {
            int next = (m_active_doc + 1) % m_docs.size();
            m_doc_tabs->setCurrentIndex(next);
        }
    });

    auto* sc_prev_tab = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Tab), this);
    connect(sc_prev_tab, &QShortcut::activated, this, [this]() {
        if (m_docs.size() > 1) {
            int prev = (m_active_doc - 1 + m_docs.size()) % m_docs.size();
            m_doc_tabs->setCurrentIndex(prev);
        }
    });

    auto* sc_fullscreen = new QShortcut(QKeySequence(Qt::Key_F11), this);
    connect(sc_fullscreen, &QShortcut::activated, this, [this]() {
        if (isFullScreen()) showNormal(); else showFullScreen();
    });

    auto* sc_hide_docks = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F12), this);
    connect(sc_hide_docks, &QShortcut::activated, this, [this]() {
        static bool s_hidden = false;
        static QByteArray s_state;
        if (!s_hidden) {
            s_state = saveState();
            m_asset_dock->hide();
            m_scene_dock->hide();
            m_inspector_dock->hide();
            m_lighting_dock->hide();
            m_animation_dock->hide();
            m_template_palette_dock->hide();
            m_template_inspector_dock->hide();
            m_console_dock->hide();
            m_history_dock->hide();
            if (m_scmap_inspector_dock) m_scmap_inspector_dock->hide();
            s_hidden = true;
        } else {
            restoreState(s_state);
            s_hidden = false;
        }
    });

    auto* sc_find = new QShortcut(QKeySequence::Find, this);
    connect(sc_find, &QShortcut::activated, this, [this]() {
        if (m_script_ide && m_script_ide->hasFocus()) {
            m_script_ide->toggle_find_bar();
        } else if (m_scene_hierarchy) {
            m_scene_hierarchy->focus_search();
        }
    });

    // Alt+1 .. Alt+7: Switch Viewing Mode
    auto* sc_m1 = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_1), this);
    connect(sc_m1, &QShortcut::activated, this, [this]() { m_mode_tabs->setCurrentIndex(0); });
    auto* sc_m2 = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_2), this);
    connect(sc_m2, &QShortcut::activated, this, [this]() { m_mode_tabs->setCurrentIndex(1); });
    auto* sc_m3 = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_3), this);
    connect(sc_m3, &QShortcut::activated, this, [this]() { m_mode_tabs->setCurrentIndex(2); });
    auto* sc_m4 = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_4), this);
    connect(sc_m4, &QShortcut::activated, this, [this]() { m_mode_tabs->setCurrentIndex(3); });
    auto* sc_m5 = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_5), this);
    connect(sc_m5, &QShortcut::activated, this, [this]() { m_mode_tabs->setCurrentIndex(4); });
    auto* sc_m6 = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_6), this);
    connect(sc_m6, &QShortcut::activated, this, [this]() { m_mode_tabs->setCurrentIndex(5); });
    auto* sc_m7 = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_7), this);
    connect(sc_m7, &QShortcut::activated, this, [this]() { m_mode_tabs->setCurrentIndex(6); });

    // Ctrl+1 .. Ctrl+9: Toggle Dock Panels
    auto* sc_d1 = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_1), this);
    connect(sc_d1, &QShortcut::activated, this, [this]() { m_asset_dock->setVisible(!m_asset_dock->isVisible()); });
    auto* sc_d2 = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_2), this);
    connect(sc_d2, &QShortcut::activated, this, [this]() { m_scene_dock->setVisible(!m_scene_dock->isVisible()); });
    auto* sc_d3 = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_3), this);
    connect(sc_d3, &QShortcut::activated, this, [this]() { m_inspector_dock->setVisible(!m_inspector_dock->isVisible()); });
    auto* sc_d4 = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_4), this);
    connect(sc_d4, &QShortcut::activated, this, [this]() { m_template_palette_dock->setVisible(!m_template_palette_dock->isVisible()); });
    auto* sc_d5 = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_5), this);
    connect(sc_d5, &QShortcut::activated, this, [this]() { m_console_dock->setVisible(!m_console_dock->isVisible()); });
    auto* sc_d6 = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_6), this);
    connect(sc_d6, &QShortcut::activated, this, [this]() { m_animation_dock->setVisible(!m_animation_dock->isVisible()); });
    auto* sc_d7 = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_7), this);
    connect(sc_d7, &QShortcut::activated, this, [this]() { m_lighting_dock->setVisible(!m_lighting_dock->isVisible()); });
    auto* sc_d8 = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_8), this);
    connect(sc_d8, &QShortcut::activated, this, [this]() { m_template_inspector_dock->setVisible(!m_template_inspector_dock->isVisible()); });
    auto* sc_d9 = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_9), this);
    connect(sc_d9, &QShortcut::activated, this, [this]() { m_history_dock->setVisible(!m_history_dock->isVisible()); });

    // Top panel is intentionally kept free (only the slim title bar above the
    // central area). Every action lives on the left vertical rail instead.
    setup_left_rail();
    setup_dock_panels();

    // The 3D viewport must give way when side docks are widened — never the
    // inspector / preview column. Small minimums make Qt shrink the central
    // widget first instead of squeezing the right rail.
    m_central->setMinimumSize(180, 120);
    m_mode_tabs->setMinimumSize(180, 120);

    // View menu is built before the docks exist; attach the Panels section now.
    // Every dock gets a respawn toggle here, so a panel closed by accident can
    // always be brought back (and re-attached) from View > Panels, plus a
    // one-click reset that re-docks everything to the canonical layout.
    if (menu_bar) {
        for (QMenu* m : menu_bar->findChildren<QMenu*>()) {
            if (m->title() != "&View") continue;
            build_panels_menu(m);
            break;
        }
    }

    QSettings settings;
    restoreGeometry(settings.value("ruby_gg/windowGeometry").toByteArray());
    restoreState(settings.value("ruby_gg/dockState").toByteArray());

    setAcceptDrops(true);

    // Connect model loading to inspector
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::modelLoaded,
            this, &RubyMainWindow::onModelLoaded);

    // Debounced structured-edit sync (perf charter rule 1): gizmo commits and
    // inspector changes used to re-encode the whole scene + decode the FileRift
    // text + reload the editor + rebuild the hierarchy synchronously — seconds
    // of freeze per change. The dirty flag is set immediately; the expensive
    // resync coalesces into one pass after the burst settles.
    m_scene_sync_timer = new QTimer(this);
    m_scene_sync_timer->setSingleShot(true);
    m_scene_sync_timer->setInterval(250);
    connect(m_scene_sync_timer, &QTimer::timeout, this, &RubyMainWindow::flush_pending_scene_sync);
    // App-wide Ctrl+Z / Ctrl+Y: scene undo from any panel (inspector, hierarchy,
    // docks) — the viewport-only key handling made undo feel broken everywhere
    // else. The Script IDE keeps its own Qt text undo.
    if (QApplication::instance())
        QApplication::instance()->installEventFilter(this);

    set_status_indication("Swordigo Studio Ready.", "#94a3b8", 4000);
    if (ProjectManager::instance().has_project()) {
        load_project_session();
    }
    sync_views();
}

RubyMainWindow::~RubyMainWindow() {
    disconnect(m_undo_stack_conn);
    save_project_session();
    QSettings settings;
    settings.setValue("ruby_gg/windowGeometry", saveGeometry());
    settings.setValue("ruby_gg/dockState", saveState());
}

void RubyMainWindow::closeEvent(QCloseEvent* event) {
    save_project_session();
    QMainWindow::closeEvent(event);
}

void RubyMainWindow::setup_menus(QMenuBar* menu_bar) {
    if (!menu_bar) return;
    auto* file_menu = menu_bar->addMenu("&File");
    auto* new_proj_act = file_menu->addAction("&New Mod Project...", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_P), this, &RubyMainWindow::onNewProject);
    new_proj_act->setToolTip("Create a new Swordigo mod project (Ctrl+Shift+P)");
    auto* new_file_act = file_menu->addAction("New &File...", QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_N), this, [this]() { onNewFile(); });
    new_file_act->setToolTip("Create a new game asset or script (Ctrl+Alt+N)");
    file_menu->addAction(m_add_object_act);
    file_menu->addAction("&Open Mod Project...", QKeySequence(Qt::CTRL | Qt::Key_O), this, &RubyMainWindow::onOpenProject);
    file_menu->addAction("&Open File...", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_O), this, &RubyMainWindow::onOpenFile);
    file_menu->addAction("&Import Assets/Resources...", QKeySequence(Qt::CTRL | Qt::Key_I), this, [this]() { onImportResources(); });
    file_menu->addAction("&Save Active Document", QKeySequence::Save, this, &RubyMainWindow::onSaveFile);
    file_menu->addSeparator();
    auto* act_proj_struct = file_menu->addAction("Project &Structure & Metadata...", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S), this, &RubyMainWindow::onOpenProjectStructure);
    file_menu->addAction(m_search_everywhere_act);
    file_menu->addAction("&Delete Mod Project...", this, &RubyMainWindow::onDeleteModProject);
    file_menu->addSeparator();

    auto* edit_menu = menu_bar->addMenu("&Edit");
    edit_menu->addAction("&Undo", QKeySequence::Undo, this, &RubyMainWindow::onUndo);
    edit_menu->addAction("&Redo", QKeySequence::Redo, this, &RubyMainWindow::onRedo);
    edit_menu->addSeparator();
    edit_menu->addAction("Cu&t", QKeySequence::Cut, this, &RubyMainWindow::onCut);
    edit_menu->addAction("&Copy", QKeySequence::Copy, this, &RubyMainWindow::onCopy);
    edit_menu->addAction("&Paste", QKeySequence::Paste, this, &RubyMainWindow::onPaste);
    edit_menu->addAction(m_add_object_act);
    edit_menu->addAction("&Duplicate Object", QKeySequence(Qt::CTRL | Qt::Key_D), this, &RubyMainWindow::onDuplicate);
    edit_menu->addAction("&Delete", QKeySequence::Delete, this, &RubyMainWindow::onDelete);
    edit_menu->addSeparator();
    edit_menu->addAction("Scene &Library Imports…", this, &RubyMainWindow::open_scene_imports_dialog);
    edit_menu->addAction(m_jump_to_object_act);
    edit_menu->addAction("Select &All", QKeySequence::SelectAll, this, &RubyMainWindow::onSelectAll);

    auto* proj_menu = menu_bar->addMenu("&Project");
    proj_menu->addAction("&New Mod Project...", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_P), this, &RubyMainWindow::onNewProject);
    proj_menu->addAction("&Open Mod Project...", QKeySequence(Qt::CTRL | Qt::Key_O), this, &RubyMainWindow::onOpenProject);
    proj_menu->addAction("&Import Assets/Resources...", this, [this]() { onImportResources(); });

    auto* recent_menu = proj_menu->addMenu("&Recent Projects");
    connect(recent_menu, &QMenu::aboutToShow, this, [this, recent_menu]() {
        recent_menu->clear();
        auto recents = ProjectManager::instance().list_recent_projects();
        if (recents.isEmpty()) {
            auto* none = recent_menu->addAction("No Recent Projects");
            none->setEnabled(false);
        } else {
            for (const auto& p : recents) {
                QString label = QString("%1 (%2)").arg(p.name, p.id);
                recent_menu->addAction(label, this, [this, path = p.local_path]() {
                    onOpenRecentProject(path);
                });
            }
        }
    });

    proj_menu->addAction("&Close Current Project", this, &RubyMainWindow::onCloseProject);
    proj_menu->addSeparator();
    proj_menu->addAction(act_proj_struct);
    proj_menu->addAction(m_search_everywhere_act);
    proj_menu->addSeparator();
    proj_menu->addAction("&Delete Mod Project...", this, &RubyMainWindow::onDeleteModProject);

    auto* dev_menu = menu_bar->addMenu("&Device");
    dev_menu->addAction("&Launch Mod on Device", QKeySequence(Qt::Key_F5), this, &RubyMainWindow::onLaunchModOnDevice);
    dev_menu->addAction("&Stop Mod on Device", QKeySequence(Qt::SHIFT | Qt::Key_F5), this, &RubyMainWindow::onStopModOnDevice);
    dev_menu->addAction("S&ync All Resources to Device", QKeySequence(Qt::Key_F6), this, &RubyMainWindow::onSyncAllToDevice);
    dev_menu->addSeparator();
    dev_menu->addAction("Reconnect / Refresh &ADB", this, []() { AdbManager::instance().start_device_poll(); });
    file_menu->addSeparator();

    // APK session workflow (master TODO 4.1a): Import extracts the whole APK
    // into ~/.ruby/apk-sessions/<id>/ and points the workspace at it; Export
    // (4.1b repack + 4.1c signer) is only reachable once a session is live.
    file_menu->addAction("&Import APK…", this, &RubyMainWindow::onImportApk);
    m_export_apk_act = file_menu->addAction("Export as &APK…", this, &RubyMainWindow::onExportApk);
    m_export_apk_act->setEnabled(false);
    m_export_apk_act->setToolTip(
        "Repack the active APK session back into an .apk "
        "(available after File ▸ Import APK…)");
    file_menu->addSeparator();
    file_menu->addAction("&Preferences / Desktop Integration...", this, &RubyMainWindow::onOpenDesktopIntegration);
    file_menu->addSeparator();
    file_menu->addAction("&Exit", QKeySequence::Quit, this, &QWidget::close);

    auto* view_menu = menu_bar->addMenu("&View");
    view_menu->addAction("Reset 3D Camera", QKeySequence(Qt::Key_F), m_viewport_3d, &ruby::viewport::Viewport3DWidget::reset_camera);
    auto* act_effects = view_menu->addAction("In-Game Dynamic Effects (Water, Particles, Portals)", QKeySequence(Qt::Key_P), [this]() {
        m_viewport_3d->set_render_effects(!m_viewport_3d->render_effects());
    });
    act_effects->setCheckable(true);
    act_effects->setChecked(m_viewport_3d->render_effects());
    view_menu->addAction("Authoring & Production Tools", this, &RubyMainWindow::onOpenTools);
    view_menu->addAction("Scene &Library Imports…", this, &RubyMainWindow::open_scene_imports_dialog);
    view_menu->addSeparator();

    auto* theme_menu = view_menu->addMenu("&Theme");
    auto* theme_group = new QActionGroup(theme_menu);
    theme_group->setExclusive(true);

    auto* act_dark = theme_menu->addAction("Dark Studio (Default)");
    act_dark->setCheckable(true);
    theme_group->addAction(act_dark);

    auto* act_light = theme_menu->addAction("Universal White (Light Studio)");
    act_light->setCheckable(true);
    theme_group->addAction(act_light);

    ruby::theme::ThemeId cur_theme = ruby::theme::get_current_theme();
    if (cur_theme == ruby::theme::ThemeId::LightStudio) {
        act_light->setChecked(true);
    } else {
        act_dark->setChecked(true);
    }

    connect(act_dark, &QAction::triggered, this, []() {
        ruby::theme::apply_theme(ruby::theme::ThemeId::DarkStudio);
    });
    connect(act_light, &QAction::triggered, this, []() {
        ruby::theme::apply_theme(ruby::theme::ThemeId::LightStudio);
    });

    view_menu->addSeparator();
    if (m_console_dock) view_menu->addAction(m_console_dock->toggleViewAction());

    auto* filerift_menu = menu_bar->addMenu("&FileRift");
    filerift_menu->addAction("Decode Binary Protobuf to Markup", [this]() {
        if (m_script_ide->decode_current_binary()) {
            ruby::core::ProjectContext::instance().set_status("Decoded binary file to FileRift markup.");
        } else {
            ruby::core::ProjectContext::instance().set_status("Failed to decode binary file.");
        }
    });
    filerift_menu->addAction("Recode Markup to Binary Protobuf", [this]() {
        if (m_script_ide->recode_current_markup()) {
            ruby::core::ProjectContext::instance().set_status("Recoded FileRift markup to binary file.");
        } else {
            ruby::core::ProjectContext::instance().set_status("Failed to recode markup.");
        }
    });
    filerift_menu->addSeparator();
    filerift_menu->addAction("Re-run Semantic Diagnostics", [this]() {
        m_script_ide->trigger_analysis();
    });

    auto* tools_menu = menu_bar->addMenu("&Tools");
    tools_menu->addAction("✦ &Convert 3D Model to Game POD...", this, [this]() {
        QString src_path;
        if (m_active_doc >= 0 && m_active_doc < m_docs.size()) {
            if (m_docs[m_active_doc].kind == "model") src_path = m_docs[m_active_doc].path;
        }
        onConvertModel(src_path);
    });
    tools_menu->addAction("Authoring & Production Tools...", this, &RubyMainWindow::onOpenTools);
    tools_menu->addSeparator();
    tools_menu->addAction("&Desktop Integration & File Associations...", this, &RubyMainWindow::onOpenDesktopIntegration);

    auto* help_menu = menu_bar->addMenu("&Help");
    help_menu->addAction("&Engine & FileRift Documentation...", QKeySequence::HelpContents, this, &RubyMainWindow::onOpenDocumentation);
    help_menu->addSeparator();
    help_menu->addAction("&About Ruby Studio", [this]() {
        QMessageBox::about(this, "About Ruby Studio GG",
            "<h3>Ruby Studio (Qt6 Edition)</h3>"
            "<p>Next-generation high-performance editor and IDE for Swordigo reverse-engineering and modding.</p>"
            "<p>Featuring native 3D OpenGL viewport, virtualized code editor, FileRift binary markup, "
            "and a multi-document workspace where every viewer points at the active file.</p>");
    });
}

void RubyMainWindow::setup_left_rail() {
    // Android-Studio-style left rail. The top panel stays free; every studio
    // action (New / Open Project / Save / Frame / Tools / Docs) plus the
    // phone ▶ boot button for the inline engine live here as icon buttons.
    auto* rail = addToolBar("Left Rail");
    rail->setObjectName("StudioLeftRail");
    rail->setMovable(false);
    rail->setOrientation(Qt::Vertical);
    rail->setToolButtonStyle(Qt::ToolButtonIconOnly);
    rail->setIconSize(QSize(18, 18));
    addToolBar(Qt::LeftToolBarArea, rail);

    // ── Phone ▶ button (Launch mod on device via Kiwi Launcher) ──────
    QPixmap pm(22, 22);
    pm.fill(Qt::transparent);
    {
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        QPen pen(QColor(0xe5, 0xe9, 0xf0), 1.6);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(QRectF(4.5, 1.5, 13, 19), 3.0, 3.0);
        p.drawLine(QPointF(9.5, 2.4), QPointF(12.5, 2.4));
        p.drawLine(QPointF(9.0, 17.6), QPointF(13.0, 17.6));
        QColor accent(0x98, 0xc3, 0x79); // Green play
        pen.setColor(accent); pen.setWidthF(1.4);
        p.setPen(pen);
        QPolygonF tri;
        tri << QPointF(9.2, 8.0) << QPointF(9.2, 14.0) << QPointF(14.6, 11.0);
        p.setBrush(accent);
        p.drawPolygon(tri);
    }
    auto* run = rail->addAction(QIcon(pm), "Launch Mod on Device (F5)",
                                this, &RubyMainWindow::onLaunchModOnDevice);
    run->setToolTip("Launch Mod on Android Device (Kiwi Launcher) (F5)");

    auto* sync = rail->addAction(style()->standardIcon(QStyle::SP_BrowserReload),
                                 "Sync All to Device (F6)", this, &RubyMainWindow::onSyncAllToDevice);
    sync->setToolTip("Sync All Modified Resources to Android Device (F6)");
    rail->addSeparator();

    // ── Studio file / view actions ──────────────────────────────────────
    auto* new_btn = rail->addAction(style()->standardIcon(QStyle::SP_FileIcon),
                                    "New Mod Project", this, &RubyMainWindow::onNewProject);
    new_btn->setToolTip("Create New Mod Project (Ctrl+N)");
    auto* open = rail->addAction(style()->standardIcon(QStyle::SP_DirOpenIcon),
                                 "Open Project", this, &RubyMainWindow::onOpenProject);
    open->setToolTip("Open Mod Project Folder (Ctrl+O)");
    auto* save = rail->addAction(style()->standardIcon(QStyle::SP_DialogSaveButton),
                                 "Save & Push", this, &RubyMainWindow::onSaveFile);
    save->setToolTip("Save Document & Push to Device (Ctrl+S)");
    rail->addSeparator();

    auto* search_btn = rail->addAction(style()->standardIcon(QStyle::SP_FileDialogContentsView),
                                       "Search Everywhere", this, &RubyMainWindow::onSearchEverywhere);
    search_btn->setToolTip("Search Everywhere / Go to File (Ctrl+Shift+N)");

    auto* struct_btn = rail->addAction(style()->standardIcon(QStyle::SP_FileDialogListView),
                                       "Project Structure", this, &RubyMainWindow::onOpenProjectStructure);
    struct_btn->setToolTip("Project Structure & Metadata (Ctrl+Shift+S)");
    rail->addSeparator();

    auto* frame = rail->addAction(style()->standardIcon(QStyle::SP_TitleBarNormalButton),
                                  "Frame", m_viewport_3d,
                                  &ruby::viewport::Viewport3DWidget::reset_camera);
    frame->setToolTip("Frame selection / reset camera (F)");
    auto* tools = rail->addAction(style()->standardIcon(QStyle::SP_ComputerIcon),
                                  "Tools", this, &RubyMainWindow::onOpenTools);
    tools->setToolTip("Authoring & production tools");
    auto* docs_btn = rail->addAction(style()->standardIcon(QStyle::SP_MessageBoxInformation),
                                     "Docs", this, &RubyMainWindow::onOpenDocumentation);
    docs_btn->setToolTip("Open Engine & FileRift Documentation (F1)");
}

void RubyMainWindow::setup_dock_panels() {
    // Left: Asset Browser
    m_asset_dock = new QDockWidget("Asset Browser", this);
    m_asset_dock->setObjectName("AssetBrowserDock");
    m_asset_dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_asset_browser = new ruby::panels::AssetBrowserPanel(m_asset_dock);
    m_asset_dock->setWidget(m_asset_browser);
    addDockWidget(Qt::LeftDockWidgetArea, m_asset_dock);

    connect(m_asset_browser, &ruby::panels::AssetBrowserPanel::fileSelected,
            this, &RubyMainWindow::onFileSelectedInBrowser);
    connect(m_asset_browser, &ruby::panels::AssetBrowserPanel::newFileRequested,
            this, &RubyMainWindow::onNewFile);
    connect(m_asset_browser, &ruby::panels::AssetBrowserPanel::importAssetsRequested,
            this, &RubyMainWindow::onImportResources);
    connect(m_asset_browser, &ruby::panels::AssetBrowserPanel::convertModelRequested,
            this, &RubyMainWindow::onConvertModel);
    connect(m_asset_browser, &ruby::panels::AssetBrowserPanel::deleteFileRequested,
            this, [this](const QString& path) {
        if (QMessageBox::question(this, tr("Delete File"),
                                  tr("Are you sure you want to delete '%1'?").arg(QFileInfo(path).fileName()),
                                  QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes) {
            return;
        }

        const int doc_idx = find_document(path);
        if (doc_idx >= 0) {
            close_document(doc_idx);
        }

        if (m_viewport_3d && m_viewport_3d->current_scene_path() == path.toStdString()) {
            m_viewport_3d->evict_scene_cache(path.toStdString());
        }

        QFile::remove(path);

        if (ProjectManager::instance().has_project() && AdbManager::instance().is_device_connected()) {
            const QString mod_id = ProjectManager::instance().current_project().id;
            const QString dev_mod = ProjectManager::instance().device_mod_path(mod_id);
            QDir res_dir(ProjectManager::instance().current_project().local_path + "resources");
            QString rel = res_dir.relativeFilePath(path);
            if (!rel.startsWith("..") && !rel.isEmpty()) {
                std::thread([dev_mod, mod_id, rel]() {
                    QString rm_cmd = QString("rm -f \"%1resources/%2\"").arg(dev_mod, rel);
                    QString out;
                    bool ok = AdbManager::instance().shell(rm_cmd, &out);
                    if (!ok || out.contains("Permission denied")) {
                        QString fb = QString("run-as net.kiwi.launcher rm -f \"files/mods/%1/resources/%2\"").arg(mod_id, rel);
                        AdbManager::instance().shell(fb, &out);
                    }
                }).detach();
            }
        }

        ruby::core::ProjectContext::instance().set_status("Deleted: " + QFileInfo(path).fileName(), 3000);
        if (m_asset_browser) m_asset_browser->refresh_now();
    });

    // Right: Unified Explorer Dock (Objects Section + Properties Section separated by Splitter)
    m_explorer_dock = new QDockWidget("Explorer", this);
    m_explorer_dock->setObjectName("ExplorerDock");
    m_explorer_dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);

    auto* explorer_container = new QWidget(m_explorer_dock);
    auto* explorer_layout = new QVBoxLayout(explorer_container);
    explorer_layout->setContentsMargins(0, 0, 0, 0);
    explorer_layout->setSpacing(0);

    auto* explorer_splitter = new QSplitter(Qt::Vertical, explorer_container);
    explorer_splitter->setChildrenCollapsible(false);
    explorer_splitter->setHandleWidth(5);
    explorer_splitter->setStyleSheet(
        "QSplitter::handle:vertical { background: #1c222d; height: 5px; margin: 1px 0; }"
        "QSplitter::handle:vertical:hover { background: #4D9DE0; }"
    );

    // Top section: Objects list (SceneHierarchyPanel)
    m_scene_hierarchy = new ruby::panels::SceneHierarchyPanel(explorer_splitter);
    explorer_splitter->addWidget(m_scene_hierarchy);

    // Bottom section: Properties Inspector (InspectorPanel)
    m_inspector = new ruby::panels::InspectorPanel(explorer_splitter);
    explorer_splitter->addWidget(m_inspector);
    explorer_splitter->setSizes({320, 480});

    explorer_layout->addWidget(explorer_splitter);
    m_explorer_dock->setWidget(explorer_container);

    addDockWidget(Qt::RightDockWidgetArea, m_explorer_dock);

    // Aliases so legacy dock references and shortcut handlers continue to work smoothly
    m_scene_dock = m_explorer_dock;
    m_inspector_dock = m_explorer_dock;

    // Remove random useless right sidebar (Lighting dock is removed; lighting panel kept headless for defaults)
    m_lighting_dock = nullptr;
    m_lighting = new ruby::panels::LightingPanel(this);
    connect(m_lighting, &ruby::panels::LightingPanel::lightingChanged,
            m_viewport_3d, &ruby::viewport::Viewport3DWidget::set_lighting);
    m_viewport_3d->set_lighting(m_lighting->lighting());

    // Bottom: Animation Bar (visible only in POD / Model viewer)
    m_animation_dock = new QDockWidget("Animation", this);
    m_animation_dock->setObjectName("AnimationDock");
    m_animation_dock->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);
    m_animation_controls = new ruby::panels::AnimationControlBar(m_animation_dock);
    m_animation_dock->setWidget(m_animation_controls);
    addDockWidget(Qt::BottomDockWidgetArea, m_animation_dock);
    m_animation_dock->setVisible(false);
    connect(m_animation_controls, &ruby::panels::AnimationControlBar::frameChanged,
            m_viewport_3d, &ruby::viewport::Viewport3DWidget::set_frame);
    connect(m_animation_controls, &ruby::panels::AnimationControlBar::clipChanged,
            this, [this](int clip_idx) {
                if (m_viewport_3d) {
                    m_viewport_3d->set_animation_clip(clip_idx);
                    if (m_animation_controls) {
                        m_animation_controls->set_frame_count(m_viewport_3d->frame_count());
                    }
                }
            });

    // Template Palette on Left Dock Area (tabified with Asset Browser)
    m_template_palette_dock = new QDockWidget("Template Palette", this);
    m_template_palette_dock->setObjectName("TemplatePaletteDock");
    m_template_palette_dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_template_palette = new ruby::panels::TemplatePalettePanel(m_template_palette_dock);
    m_template_palette_dock->setWidget(m_template_palette);
    addDockWidget(Qt::LeftDockWidgetArea, m_template_palette_dock);
    tabifyDockWidget(m_asset_dock, m_template_palette_dock);
    connect(m_template_palette, &ruby::panels::TemplatePalettePanel::addTemplateRequested,
            this, &RubyMainWindow::on_template_add_requested);
    connect(m_template_palette, &ruby::panels::TemplatePalettePanel::addModelRequested,
            this, &RubyMainWindow::on_model_add_requested);

    // Template Inspector tabified on Right Dock Area with Explorer
    m_template_inspector_dock = new QDockWidget("Template", this);
    m_template_inspector_dock->setObjectName("TemplateInspectorDock");
    m_template_inspector_dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_template_inspector = new ruby::panels::TemplateInspectorPanel(m_template_inspector_dock);
    m_template_inspector_dock->setWidget(m_template_inspector);
    addDockWidget(Qt::RightDockWidgetArea, m_template_inspector_dock);
    tabifyDockWidget(m_explorer_dock, m_template_inspector_dock);
    m_explorer_dock->raise();
    connect(m_template_inspector, &ruby::panels::TemplateInspectorPanel::templateChanged,
            this, &RubyMainWindow::on_template_changed);
    connect(m_template_inspector, &ruby::panels::TemplateInspectorPanel::materializeRequested,
            this, &RubyMainWindow::on_template_materialize);
    connect(m_template_inspector, &ruby::panels::TemplateInspectorPanel::resetToTemplateRequested,
            this, &RubyMainWindow::on_template_reset);
    connect(m_template_inspector, &ruby::panels::TemplateInspectorPanel::overrideComponentRequested,
            this, &RubyMainWindow::on_template_override);
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::objectSelected,
            [](int index) { ruby::core::ProjectContext::instance().set_selected_object(index); });
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::objectsSelected,
            this, [this](const std::vector<int>& indices) {
                if (!m_viewport_3d->has_scene()) return;
                m_viewport_3d->set_selected_objects(indices);
                if (!indices.empty()) {
                    m_inspector->inspect_scene_object(m_viewport_3d->scene(), indices.front());
                }
            });
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::componentSelected,
            this, [this](int obj_idx, int comp_idx) {
                if (!m_viewport_3d->has_scene()) return;
                m_viewport_3d->set_selected_object(obj_idx);
                m_inspector->inspect_component(m_viewport_3d->scene(), obj_idx, comp_idx);
            });
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::componentAddRequested,
            this, [this](int obj_idx, const QString& comp_type) {
                if (!m_viewport_3d->has_scene()) return;
                auto& sc = m_viewport_3d->editable_scene();
                if (obj_idx < 0 || obj_idx >= static_cast<int>(sc.objects.size())) return;
                const std::string before = m_viewport_3d->capture_scene_snapshot();
                size_t new_index = 0;
                if (av::scene_add_component(sc, static_cast<size_t>(obj_idx), comp_type.toStdString(), &new_index)) {
                    m_viewport_3d->refresh_edited_object();
                    m_scene_hierarchy->set_scene(sc);
                    m_scene_hierarchy->expand_object(obj_idx);
                    m_scene_hierarchy->select_component(obj_idx, static_cast<int>(new_index));
                    m_inspector->inspect_component(sc, obj_idx, static_cast<int>(new_index));
                    on_viewport_scene_edited();
                    m_viewport_3d->push_scene_snapshot_undo(before, QString("Add Component %1").arg(comp_type));
                }
            });
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::componentDeleteRequested,
            this, [this](int obj_idx, int comp_idx) {
                if (!m_viewport_3d->has_scene()) return;
                auto& sc = m_viewport_3d->editable_scene();
                if (obj_idx < 0 || obj_idx >= static_cast<int>(sc.objects.size())) return;
                const std::string before = m_viewport_3d->capture_scene_snapshot();
                if (av::scene_remove_component(sc, static_cast<size_t>(obj_idx), static_cast<size_t>(comp_idx))) {
                    m_viewport_3d->refresh_edited_object();
                    m_scene_hierarchy->set_scene(sc);
                    m_scene_hierarchy->expand_object(obj_idx);
                    m_scene_hierarchy->select_object(obj_idx);
                    m_inspector->inspect_scene_object(sc, obj_idx);
                    on_viewport_scene_edited();
                    m_viewport_3d->push_scene_snapshot_undo(before, "Delete Component");
                }
            });
    auto handle_unlink_template = [this](int obj_idx) {
        if (!m_viewport_3d || !m_viewport_3d->has_scene()) return;
        if (obj_idx < 0 || obj_idx >= static_cast<int>(m_viewport_3d->scene().objects.size())) return;
        m_viewport_3d->materialize_scene_object_template(obj_idx);
        m_scene_hierarchy->set_scene(m_viewport_3d->scene());
        m_scene_hierarchy->select_object(obj_idx);
        m_inspector->inspect_scene_object(m_viewport_3d->scene(), obj_idx);
        on_viewport_scene_edited();
        refresh_scene_templates(false);
    };
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::unlinkTemplateRequested,
            this, handle_unlink_template);
    connect(m_inspector, &ruby::panels::InspectorPanel::unlinkTemplateRequested,
            this, handle_unlink_template);
    connect(m_inspector, &ruby::panels::InspectorPanel::unlinkComponentRequested,
            this, [this](int obj_idx, int comp_idx) {
                if (!m_viewport_3d || !m_viewport_3d->has_scene()) return;
                const auto& sc = m_viewport_3d->scene();
                if (obj_idx < 0 || obj_idx >= static_cast<int>(sc.objects.size())) return;
                const auto& obj = sc.objects[obj_idx];
                const auto& comp_list = (!obj.components.empty()) ? obj.components : obj.resolved_components;
                if (comp_idx < 0 || comp_idx >= static_cast<int>(comp_list.size())) return;
                QString class_name = QString::fromStdString(comp_list[comp_idx].type_name);
                m_viewport_3d->override_inherited_component(obj_idx, class_name);
                m_scene_hierarchy->set_scene(m_viewport_3d->scene());
                m_scene_hierarchy->select_object(obj_idx);
                m_inspector->inspect_component(m_viewport_3d->scene(), obj_idx, comp_idx);
                on_viewport_scene_edited();
            });
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::componentCopyRequested,
            this, [this](int obj_idx, int comp_idx) {
                if (!m_viewport_3d || !m_viewport_3d->has_scene()) return;
                const auto& sc = m_viewport_3d->scene();
                if (obj_idx < 0 || obj_idx >= static_cast<int>(sc.objects.size())) return;
                const auto& obj = sc.objects[obj_idx];
                const auto& comp_list = (!obj.components.empty()) ? obj.components : obj.resolved_components;
                if (comp_idx >= 0 && comp_idx < static_cast<int>(comp_list.size())) {
                    ruby::panels::InspectorPanel::set_component_clipboard(comp_list[comp_idx]);
                    ruby::core::ProjectContext::instance().set_status(
                        QString("Copied %1 component").arg(QString::fromStdString(comp_list[comp_idx].type_name)), 2000);
                }
            });
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::componentPasteRequested,
            this, [this](int obj_idx) {
                if (!m_viewport_3d || !m_viewport_3d->has_scene()) return;
                if (!ruby::panels::InspectorPanel::has_component_clipboard()) return;
                auto& sc = m_viewport_3d->editable_scene();
                if (obj_idx < 0 || obj_idx >= static_cast<int>(sc.objects.size())) return;
                const std::string before = m_viewport_3d->capture_scene_snapshot();
                size_t new_index = 0;
                if (av::scene_paste_component(sc, static_cast<size_t>(obj_idx),
                                              ruby::panels::InspectorPanel::component_clipboard(), &new_index)) {
                    m_viewport_3d->refresh_edited_object();
                    m_scene_hierarchy->set_scene(sc);
                    m_scene_hierarchy->expand_object(obj_idx);
                    m_scene_hierarchy->select_component(obj_idx, static_cast<int>(new_index));
                    m_inspector->inspect_component(sc, obj_idx, static_cast<int>(new_index));
                    on_viewport_scene_edited();
                    m_viewport_3d->push_scene_snapshot_undo(before, "Paste Component");
                }
            });
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::sceneObjectsSelected,
            this, [this](const std::vector<int>& indices) {
                if (m_scene_hierarchy) {
                    m_scene_hierarchy->select_objects(indices);
                }
                if (!indices.empty()) {
                    ruby::core::ProjectContext::instance().set_selected_object(indices.front());
                } else {
                    ruby::core::ProjectContext::instance().set_selected_object(-1);
                }
            });
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::sceneObjectSelected,
            this, [](int index) {
                ruby::core::ProjectContext::instance().set_selected_object(index);
            });
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::sceneEdited,
            this, &RubyMainWindow::on_viewport_scene_edited);

    // Selection changes propagate to viewport, hierarchy outliner, and inspector
    connect(&ruby::core::ProjectContext::instance(), &ruby::core::ProjectContext::selectionChanged,
            this, [this](int index) {
                if (m_viewport_3d->selected_objects().size() <= 1 ||
                    !m_viewport_3d->selected_objects().count(index)) {
                    m_viewport_3d->set_selected_object(index);
                }
                if (index >= 0 && m_explorer_dock) {
                    m_explorer_dock->setVisible(true);
                    m_explorer_dock->raise();
                }
                if (m_viewport_3d->selected_objects().size() <= 1) {
                    m_scene_hierarchy->select_object(index);
                }
                if (m_viewport_3d->has_scene()) {
                    const int comp_idx = m_inspector->inspected_component_index();
                    if (comp_idx >= 0 && m_inspector->current_object_index() == index) {
                        m_inspector->inspect_component(m_viewport_3d->scene(), index, comp_idx);
                    } else {
                        m_inspector->inspect_scene_object(m_viewport_3d->scene(), index);
                    }
                    refresh_scene_templates(/*rescan=*/false);   // cheap: cached catalog
                }
            });

    // Real-time gizmo dragging syncs inspector spinboxes live
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::sceneObjectTransformed,
            this, [this](int idx, float px, float py, float pz,
                                float rx, float rz, float ry,
                                float sx, float sy, float sz) {
                if (m_inspector->current_object_index() == idx) {
                    m_inspector->update_transform(px, py, pz, rx, rz, ry, sx, sy, sz);
                }
            });

    // Scene hierarchy actions
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::objectVisibilityChanged,
            m_viewport_3d, &ruby::viewport::Viewport3DWidget::set_scene_object_visibility);
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::objectFocusRequested,
            m_viewport_3d, &ruby::viewport::Viewport3DWidget::focus_object);
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::objectCreated,
            this, [this](const QString& kind) { m_viewport_3d->add_scene_object(kind); });
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::templateAddRequested,
            this, &RubyMainWindow::onAddObject);
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::objectDuplicated,
            m_viewport_3d, &ruby::viewport::Viewport3DWidget::duplicate_scene_object);
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::objectDeleted,
            m_viewport_3d, &ruby::viewport::Viewport3DWidget::delete_scene_object);
    auto handle_view_scripts = [this](int idx) {
        if (!m_viewport_3d->has_scene()) return;
        auto& sc = m_viewport_3d->editable_scene();
        if (idx < 0 || idx >= static_cast<int>(sc.objects.size())) return;
        const std::string before = m_viewport_3d->capture_scene_snapshot();
        auto& obj = sc.objects[idx];
        std::string disp_name = obj.name.empty() ? obj.template_name : obj.name;
        if (disp_name.empty()) disp_name = "Object #" + std::to_string(idx);

        ruby::panels::ObjectScriptsDialog dlg(this, obj, disp_name);
        if (dlg.exec() == QDialog::Accepted || dlg.has_modifications()) {
            if (dlg.has_modifications()) {
                m_viewport_3d->refresh_edited_object();
                on_viewport_scene_edited();
                m_viewport_3d->push_scene_snapshot_undo(before, "Edit Object Scripts");
                m_inspector->inspect_scene_object(m_viewport_3d->scene(), idx);
            }
        }
    };
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::objectViewScriptsRequested,
            this, handle_view_scripts);
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::objectViewScriptsRequested,
            this, handle_view_scripts);

    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::groundMeshColorRequested,
            this, &RubyMainWindow::open_ground_mesh_color_dialog);
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::groundMeshColorRequested,
            this, &RubyMainWindow::open_ground_mesh_color_dialog);

    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::groundMeshRenameTextureRequested,
            this, &RubyMainWindow::rename_ground_mesh_texture);
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::groundMeshRenameTextureRequested,
            this, &RubyMainWindow::rename_ground_mesh_texture);
    connect(m_inspector, &ruby::panels::InspectorPanel::groundMeshRenameTextureRequested,
            this, &RubyMainWindow::set_ground_mesh_texture);

    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::collisionScriptRequested,
            this, &RubyMainWindow::edit_collision_script);
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::collisionScriptRequested,
            this, &RubyMainWindow::edit_collision_script);

    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::sceneImportsDialogRequested,
            this, &RubyMainWindow::open_scene_imports_dialog);
    connect(m_inspector, &ruby::panels::InspectorPanel::sceneManageImportsRequested,
            this, &RubyMainWindow::open_scene_imports_dialog);
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::sceneManageImportsRequested,
            this, &RubyMainWindow::open_scene_imports_dialog);
    connect(m_inspector, &ruby::panels::InspectorPanel::sceneImportLibraryRequested,
            this, &RubyMainWindow::import_scene_library);

    // Clipboard keyboard shortcuts (ImGui asset_viewer parity): Del/Backspace
    // deletes, Ctrl+C copies, Ctrl+V pastes (fresh identifier + nudge, cross-
    // scene safe), Ctrl+D duplicates (copy + paste), Alt+Up/Down reorders.
    auto refresh_hierarchy_instant = [this]() {
        if (m_scene_hierarchy && m_viewport_3d && m_viewport_3d->has_scene()) {
            m_scene_hierarchy->set_scene(m_viewport_3d->scene());
            int sel = m_viewport_3d->selected_object();
            m_scene_hierarchy->select_object(sel);
            if (sel >= 0 && sel < static_cast<int>(m_viewport_3d->scene().objects.size())) {
                m_inspector->inspect_scene_object(m_viewport_3d->scene(), sel);
            } else {
                m_inspector->inspect_scene(m_viewport_3d->scene());
            }
        }
    };

    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::copyRequested,
            m_viewport_3d, &ruby::viewport::Viewport3DWidget::copy_scene_selection);
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::cutRequested,
            this, [this, refresh_hierarchy_instant]() {
                m_viewport_3d->cut_scene_selection();
                refresh_hierarchy_instant();
            });
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::pasteRequested,
            this, [this, refresh_hierarchy_instant]() {
                m_viewport_3d->paste_scene_selection();
                refresh_hierarchy_instant();
            });
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::duplicateRequested,
            this, [this, refresh_hierarchy_instant]() {
                m_viewport_3d->duplicate_scene_selection();
                refresh_hierarchy_instant();
            });
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::deleteRequested,
            this, [this, refresh_hierarchy_instant]() {
                m_viewport_3d->delete_scene_selection();
                refresh_hierarchy_instant();
            });
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::moveRequested,
            this, [this, refresh_hierarchy_instant](int dir) {
                m_viewport_3d->move_scene_object(dir);
                refresh_hierarchy_instant();
            });

    // Inspector object property editing actions. Spinboxes fire valueChanged on
    // EVERY keystroke; the RAM mutation + viewport refresh below are cheap and
    // stay per-keystroke (the object follows the cursor), but the heavy sync
    // and the undo entry are coalesced: one undo step per edit burst instead of
    // one per digit (which made Ctrl+Z walk through every intermediate value
    // and the whole chain freezed for seconds per keystroke).
    connect(m_inspector, &ruby::panels::InspectorPanel::objectTransformChanged,
            this, [this](int idx, float px, float py, float pz,
                                float rx, float rz, float ry,
                                float sx, float sy, float sz) {
                if (!m_viewport_3d->has_scene()) return;
                auto& sc = m_viewport_3d->editable_scene();
                if (idx < 0 || idx >= static_cast<int>(sc.objects.size())) return;
                // One snapshot per burst, captured at the FIRST change.
                if (!m_scene_sync_undo_armed) {
                    m_scene_sync_undo_before = m_viewport_3d->capture_scene_snapshot();
                    m_scene_sync_undo_armed = true;
                    m_scene_sync_undo_path = m_viewport_3d->scene().filepath.empty()
                        ? QString() : QString::fromStdString(m_viewport_3d->scene().filepath);
                }
                auto& o = sc.objects[idx];
                o.pos_x = px; o.pos_y = py; o.pos_z = pz;
                o.rot_x = rx; o.rot_z = rz; o.rot_y = ry;
                o.scale_x = sx; o.scale_y = sx; o.scale_z = sx;
                m_viewport_3d->refresh_edited_object();
                m_viewport_3d->update();
                // Skip a full inspector rebuild when the selection did not move.
                if (m_viewport_3d->selected_object() != idx)
                    m_viewport_3d->set_selected_object(idx);
                on_viewport_scene_edited();
            });
    connect(m_inspector, &ruby::panels::InspectorPanel::objectIdentityChanged,
            this, [this](int idx, const QString& name, const QString& tmpl) {
                if (!m_viewport_3d->has_scene()) return;
                auto& sc = m_viewport_3d->editable_scene();
                if (idx >= 0 && idx < static_cast<int>(sc.objects.size())) {
                    bool tmpl_changed = (sc.objects[idx].template_name != tmpl.toStdString());
                    sc.objects[idx].name = name.toStdString();
                    if (tmpl_changed) {
                        m_viewport_3d->set_scene_object_template(idx, tmpl);
                    }
                    m_scene_hierarchy->set_scene(m_viewport_3d->scene());
                    m_scene_hierarchy->select_object(idx);
                    m_inspector->inspect_scene_object(m_viewport_3d->scene(), idx);
                    on_viewport_scene_edited();
                    refresh_scene_templates(false);
                }
            });
    connect(m_inspector, &ruby::panels::InspectorPanel::objectHiddenChanged,
            m_viewport_3d, &ruby::viewport::Viewport3DWidget::set_scene_object_visibility);
    connect(m_inspector, &ruby::panels::InspectorPanel::componentAdded,
            this, [this](int idx, const QString& comp_type) {
                if (!m_viewport_3d->has_scene()) return;
                auto& sc = m_viewport_3d->editable_scene();
                const std::string before = m_viewport_3d->capture_scene_snapshot();
                if (av::scene_add_component(sc, static_cast<size_t>(idx), comp_type.toStdString())) {
                    m_viewport_3d->refresh_edited_object();
                    // Bridge Gap 3: append the new component widget incrementally
                    // instead of tearing down and rebuilding the entire list.
                    if (m_inspector->current_object_index() == idx &&
                        !sc.objects[idx].components.empty()) {
                        m_inspector->append_component(sc.objects[idx].components.back());
                    } else {
                        m_inspector->inspect_scene_object(sc, idx);
                    }
                    on_viewport_scene_edited();
                    m_viewport_3d->push_scene_snapshot_undo(before, "Add Component");
                }
            });
    connect(m_inspector, &ruby::panels::InspectorPanel::componentRemoved,
            this, [this](int idx, int comp_idx) {
                if (!m_viewport_3d->has_scene()) return;
                auto& sc = m_viewport_3d->editable_scene();
                const std::string before = m_viewport_3d->capture_scene_snapshot();
                if (av::scene_remove_component(sc, static_cast<size_t>(idx), static_cast<size_t>(comp_idx))) {
                    m_viewport_3d->refresh_edited_object();
                    m_inspector->inspect_scene_object(sc, idx);
                    on_viewport_scene_edited();
                    m_viewport_3d->push_scene_snapshot_undo(before, "Remove Component");
                }
            });
    connect(m_inspector, &ruby::panels::InspectorPanel::componentPasted,
            this, [this](int idx, const av::SceneComponent& comp) {
                if (!m_viewport_3d->has_scene()) return;
                auto& sc = m_viewport_3d->editable_scene();
                const std::string before = m_viewport_3d->capture_scene_snapshot();
                size_t new_index = 0;
                if (av::scene_paste_component(sc, static_cast<size_t>(idx), comp, &new_index)) {
                    m_viewport_3d->refresh_edited_object();
                    // Bridge Gap 3: append the pasted component incrementally.
                    if (m_inspector->current_object_index() == idx &&
                        new_index < sc.objects[idx].components.size()) {
                        m_inspector->append_component(sc.objects[idx].components[new_index]);
                    } else {
                        m_inspector->inspect_scene_object(sc, idx);
                    }
                    on_viewport_scene_edited();
                    m_viewport_3d->push_scene_snapshot_undo(before, "Paste Component");
                }
            });
    connect(m_inspector, &ruby::panels::InspectorPanel::componentFieldChanged,
            this, [this](int idx, int comp_idx, const av::SceneComponentField& field) {
                if (!m_viewport_3d->has_scene()) return;
                auto& sc = m_viewport_3d->editable_scene();
                const std::string before = m_viewport_3d->capture_scene_snapshot();
                if (idx >= 0 && idx < static_cast<int>(sc.objects.size())) {
                    auto& comps = sc.objects[idx].components;
                    if (comp_idx >= 0 && comp_idx < static_cast<int>(comps.size())) {
                        auto& comp = comps[comp_idx];
                        const std::string schema = av::component_schema_name(comp);
                        if ((schema == "TextureMappingComponent" || comp.type_name == "TextureMapping") &&
                            field.field_number == 1 && field.wire_type == proto::WIRE_LEN) {
                            uint32_t surface_tm_id = 0, front_tm_id = 0;
                            for (const auto& c : comps) {
                                if (av::component_schema_name(c) == "GroundMeshGeneratorComponent" || c.type_name == "GroundMeshGenerator") {
                                    try {
                                        proto::Reader r(c.raw_data);
                                        proto::Field rf;
                                        while (r.read_field(rf)) {
                                            if (rf.field_number == 112 && rf.wire_type == proto::WIRE_LEN) {
                                                proto::Reader gr(rf.bytes_val);
                                                proto::Field gf;
                                                while (gr.read_field(gf)) {
                                                    if (gf.field_number == 3 && gf.wire_type == proto::WIRE_VARINT) front_tm_id = static_cast<uint32_t>(gf.varint_val);
                                                    else if (gf.field_number == 4 && gf.wire_type == proto::WIRE_VARINT) surface_tm_id = static_cast<uint32_t>(gf.varint_val);
                                                }
                                            }
                                        }
                                    } catch (...) {}
                                }
                            }
                            bool is_top = (comp.type_id == static_cast<int>(surface_tm_id));
                            m_viewport_3d->set_ground_mesh_texture_named(idx, is_top, field.bytes_value);
                        }
                        if (av::scene_set_component_field(comps[comp_idx], field)) {
                            m_is_mutating_scene_from_inspector = true;
                            m_viewport_3d->refresh_edited_object();
                            on_viewport_scene_edited();
                            m_viewport_3d->push_scene_snapshot_undo(before, "Edit Component Field");
                            m_is_mutating_scene_from_inspector = false;
                        }
                    }
                }
            });
    connect(m_inspector, &ruby::panels::InspectorPanel::componentFieldRemoved,
            this, [this](int idx, int comp_idx, uint32_t field_num) {
                if (!m_viewport_3d->has_scene()) return;
                auto& sc = m_viewport_3d->editable_scene();
                const std::string before = m_viewport_3d->capture_scene_snapshot();
                if (idx >= 0 && idx < static_cast<int>(sc.objects.size())) {
                    auto& comps = sc.objects[idx].components;
                    if (comp_idx >= 0 && comp_idx < static_cast<int>(comps.size())) {
                        if (av::scene_remove_component_field(comps[comp_idx], field_num)) {
                            m_is_mutating_scene_from_inspector = true;
                            m_viewport_3d->refresh_edited_object();
                            on_viewport_scene_edited();
                            m_viewport_3d->push_scene_snapshot_undo(before, "Remove Component Field");
                            m_is_mutating_scene_from_inspector = false;
                            m_inspector->inspect_component(m_viewport_3d->scene(), idx, comp_idx);
                        }
                    }
                }
            });
    connect(m_inspector, &ruby::panels::InspectorPanel::groundMeshRegenNormals,
            this, [this](int idx) {
                if (!m_viewport_3d->has_scene()) return;
                auto& sc = m_viewport_3d->editable_scene();
                const std::string before = m_viewport_3d->capture_scene_snapshot();
                if (idx >= 0 && idx < static_cast<int>(sc.objects.size())) {
                    for (auto& gm : sc.objects[idx].ground_meshes) {
                        swk::recompute_ground_mesh_geometry(gm);
                    }
                    m_viewport_3d->refresh_edited_object();
                    m_viewport_3d->update();
                    on_viewport_scene_edited();
                    m_viewport_3d->push_scene_snapshot_undo(before, "Regen Ground Normals");
                    QTimer::singleShot(0, this, [this, idx]() {
                        if (m_viewport_3d->has_scene() && m_inspector->current_object_index() == idx) {
                            m_inspector->inspect_scene_object(m_viewport_3d->scene(), idx);
                        }
                    });
                }
            });

    // Camera Bounds viewport <-> inspector bidirectional sync
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::cameraBoundsChanged,
            m_inspector, &ruby::panels::InspectorPanel::update_camera_bounds);
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::cameraBoundsSelected,
            this, [this](bool sel) {
                if (sel && m_viewport_3d->has_scene()) {
                    m_inspector->inspect_scene(m_viewport_3d->scene());
                    m_scene_hierarchy->select_object(-1);
                }
            });
    connect(m_inspector, &ruby::panels::InspectorPanel::cameraBoundsChanged,
            m_viewport_3d, &ruby::viewport::Viewport3DWidget::set_camera_bounds);
    connect(m_inspector, &ruby::panels::InspectorPanel::cameraBoundsFitRequested,
            m_viewport_3d, &ruby::viewport::Viewport3DWidget::fit_camera_bounds);
    connect(m_inspector, &ruby::panels::InspectorPanel::cameraBoundsFrameRequested,
            m_viewport_3d, &ruby::viewport::Viewport3DWidget::frame_camera_bounds);
    connect(m_inspector, &ruby::panels::InspectorPanel::cameraBoundsCaverDefaultRequested,
            this, [this]() {
                if (!m_viewport_3d->has_scene()) return;
                m_viewport_3d->set_camera_bounds(av::caver_default_camera_bounds());
            });
    connect(m_inspector, &ruby::panels::InspectorPanel::cameraBoundsRemoveRequested,
            this, [this]() {
                if (m_viewport_3d->has_camera_bounds()) {
                    m_viewport_3d->remove_camera_bounds();
                } else {
                    m_viewport_3d->fit_camera_bounds();
                }
            });

    // Scene hierarchy camera bounds action
    connect(m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::cameraBoundsFitRequested,
            m_viewport_3d, &ruby::viewport::Viewport3DWidget::fit_camera_bounds);

    // Asset browser "Add Model to Scene" action
    connect(m_asset_browser, &ruby::panels::AssetBrowserPanel::addModelToSceneRequested,
            this, [this](const QString& pod_path) {
                m_viewport_3d->add_model_object(pod_path);
            });

    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::sceneLoaded,
            m_scene_hierarchy, &ruby::panels::SceneHierarchyPanel::set_scene);
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::sceneLoaded,
            this, [this](const av::SceneData& sc) {
                if (m_inspector && m_viewport_3d) {
                    m_inspector->set_asset_roots(m_viewport_3d->scene_asset_roots_strings());
                }
                const bool perf = std::getenv("RUBY_GG_PERF") != nullptr;
                auto pt0 = std::chrono::steady_clock::now();
                auto perf_ms = [&](const char* tag) {
                    if (!perf) return;
                    std::fprintf(stderr, "[perf sceneLoaded] %s: %.1f ms\n", tag,
                        std::chrono::duration<double, std::milli>(
                            std::chrono::steady_clock::now() - pt0).count());
                    pt0 = std::chrono::steady_clock::now();
                };
                int sel = m_viewport_3d->selected_object();
                if (sel >= 0 && sel < static_cast<int>(sc.objects.size())) {
                    m_inspector->inspect_scene_object(sc, sel);
                    m_scene_hierarchy->select_object(sel);
                } else {
                    m_inspector->inspect_scene(sc);
                }
                perf_ms("inspector");
                refresh_scene_templates();
                perf_ms("refresh_scene_templates");
                QString status = QString("Scene loaded: %1 objects, %2 libraries")
                    .arg(sc.objects.size())
                    .arg(sc.imported_library_names.size());
                if (!sc.missing_libraries.empty()) {
                    status += QString(" (%1 missing: %2)")
                        .arg(sc.missing_libraries.size())
                        .arg(QString::fromStdString(sc.missing_libraries[0]));
                }
                ruby::core::ProjectContext::instance().set_status(status);
                perf_ms("status");
            });
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::sceneLoadingFailed,
            this, [this](const QString& err) {
                ruby::core::ProjectContext::instance().set_status("Scene load error: " + err);
            });

    // ── Inspector ↔ 3D viewport sync bridge ──────────────────────────────────
    // Bridge Gap 5: undo/redo refreshes the inspector so spinboxes always
    // match the restored scene state. Every scene snapshot undo/redo calls
    // restore_scene_snapshot → apply_scene_data → emit sceneEdited, but the
    // inspector is only rebuilt on explicit selection change. Connecting to the
    // per-scene undo stack's indexChanged ensures the inspector stays live
    // across Ctrl+Z / Ctrl+Y.
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::sceneObjectRenderStateChanged,
            this, [this](int object_index) {
                if (!m_viewport_3d->has_scene() || !m_inspector || m_is_mutating_scene_from_inspector) return;
                QTimer::singleShot(0, this, [this, object_index]() {
                    if (m_viewport_3d->has_scene() && m_inspector && m_inspector->current_object_index() == object_index) {
                        const int comp_idx = m_inspector->inspected_component_index();
                        if (comp_idx >= 0 && comp_idx < static_cast<int>(m_viewport_3d->scene().objects[object_index].components.size())) {
                            m_inspector->inspect_component(m_viewport_3d->scene(), object_index, comp_idx);
                        } else {
                            m_inspector->inspect_scene_object(m_viewport_3d->scene(), object_index);
                        }
                    }
                });
            });
    // The viewport owns per-scene QUndoStack instances; the active stack changes
    // when switching documents. We re-connect on each scene load to wire the
    // current stack's indexChanged to the inspector refresh.
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::sceneLoaded,
            this, [this](const av::SceneData&) {
                // Disconnect any previous undo stack connection (safe if none).
                disconnect(m_undo_stack_conn);
                QUndoStack* stack = m_viewport_3d->undo_stack();
                if (stack) {
                    m_undo_stack_conn = connect(stack, &QUndoStack::indexChanged,
                        this, [this](int) {
                            sync_inspector_from_viewport();
                        });
                }
            });

    // Bottom: Terminal / Console (VS Code style).
    m_console_dock = new QDockWidget("Terminal", this);
    m_console_dock->setObjectName("ConsoleDock");
    m_console_dock->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);
    m_console = new ruby::panels::ConsolePanel(m_console_dock);
    m_console_dock->setWidget(m_console);
    addDockWidget(Qt::BottomDockWidgetArea, m_console_dock);
    tabifyDockWidget(m_animation_dock, m_console_dock);
    connect(m_console, &ruby::panels::ConsolePanel::openFileRequested,
            this, [this](const QString& path) { open_document(path); });
    connect(&ruby::core::ProjectContext::instance(), &ruby::core::ProjectContext::statusMessage,
            this, [this](const QString& msg, int ms) {
                if (m_console) m_console->append_line(msg);
                set_status_indication(msg, QString(), ms > 0 ? ms : 4000);
            });

    // Bottom: Local History (Git timeline & FileRift semantic diff)
    m_history_dock = new QDockWidget("Local History", this);
    m_history_dock->setObjectName("LocalHistoryDock");
    m_history_dock->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::RightDockWidgetArea);
    m_history = new ruby::panels::LocalHistoryPanel(m_history_dock);
    m_history_dock->setWidget(m_history);
    addDockWidget(Qt::BottomDockWidgetArea, m_history_dock);
    tabifyDockWidget(m_console_dock, m_history_dock);
    connect(m_history, &ruby::panels::LocalHistoryPanel::fileRestored,
            this, [this](const QString& path) {
                int idx = find_document(path);
                if (idx >= 0) close_document(idx);
                open_document(path);
            });

    connect(m_tools, &ruby::tools::RubyToolsWorkspace::objectImported,
            this, &RubyMainWindow::onFileSelectedInBrowser);
    connect(m_tools, &ruby::tools::RubyToolsWorkspace::groundMeshApplied,
            this, [this](const QString& path) {
                ruby::core::ProjectContext::instance().set_status("Ground mesh written: " + path);
            });
    connect(m_tools, &ruby::tools::RubyToolsWorkspace::groundMeshAddToScene,
            this, &RubyMainWindow::on_ground_mesh_add_to_scene);
    connect(m_tools, &ruby::tools::RubyToolsWorkspace::collisionApplied,
            this, [this](const QString& path) {
                ruby::core::ProjectContext::instance().set_status("RubyMesh apply requested: " + path);
            });
    connect(m_tools, &ruby::tools::RubyToolsWorkspace::rendererQualityChanged,
            this, [this](int, bool wireframe, bool grid) {
                m_viewport_3d->set_wireframe(wireframe);
                m_viewport_3d->set_grid_visible(grid);
            });

    m_scmap_inspector_dock = new QDockWidget("Map Inspector", this);
    m_scmap_inspector_dock->setObjectName("MapInspectorDock");
    m_scmap_inspector_dock->setAllowedAreas(Qt::RightDockWidgetArea | Qt::LeftDockWidgetArea);
    m_scmap_inspector = new ScmapInspector(m_scmap_inspector_dock);
    m_scmap_inspector_dock->setWidget(m_scmap_inspector);
    addDockWidget(Qt::RightDockWidgetArea, m_scmap_inspector_dock);
    tabifyDockWidget(m_inspector_dock, m_scmap_inspector_dock);
    m_scmap_inspector_dock->hide();

    connect(m_scmap_inspector, &ScmapInspector::nodeChanged, this, [this](const QString&) {
        if (m_scmap_view) m_scmap_view->refresh();
        if (m_active_doc >= 0 && m_active_doc < m_docs.size()) {
            m_dirty_scripts.insert(m_docs[m_active_doc].path);
            refresh_tab_labels();
        }
    });
    connect(m_scmap_inspector, &ScmapInspector::nodeSelected, this, [this](const QString& lvl) {
        if (m_scmap_view) m_scmap_view->update();
    });
    connect(m_scmap_inspector, &ScmapInspector::addInteriorRequested, this, [this](const QString& parent_node) {
        if (m_scmap_view) m_scmap_view->add_interior_node_dialog(parent_node);
    });
    connect(m_scmap_inspector, &ScmapInspector::zoneChanged, this, [this](const QString&) {
        if (m_scmap_view) m_scmap_view->refresh();
        if (m_active_doc >= 0 && m_active_doc < m_docs.size()) {
            m_dirty_scripts.insert(m_docs[m_active_doc].path);
            refresh_tab_labels();
        }
    });

    // Default project root: ~/SwordigoStudio/projects or ~/SwordigoStudio/resources
    QString studio_proj = QDir::homePath() + "/SwordigoStudio/projects";
    QString studio_res = QDir::homePath() + "/SwordigoStudio/resources";
    if (QFileInfo::exists(studio_proj)) m_asset_browser->set_root_path(studio_proj);
    else if (QFileInfo::exists(studio_res)) m_asset_browser->set_root_path(studio_res);
    else m_asset_browser->set_root_path(QDir::homePath() + "/SwordigoStudio");

    // Guarantee every panel is closable, movable and floatable (torn off into
    // its own draggable window). If a future change ever removes a feature
    // flag, this keeps the rescue UX in View > Panels working.
    const QList<QDockWidget*> all_docks = { m_asset_dock, m_inspector_dock,
                                            m_lighting_dock, m_animation_dock,
                                            m_scene_dock, m_template_palette_dock,
                                            m_template_inspector_dock,
                                            m_console_dock,
                                            m_history_dock, m_scmap_inspector_dock };
    for (QDockWidget* d : all_docks) {
        if (!d) continue;
        d->setFeatures(QDockWidget::DockWidgetMovable |
                       QDockWidget::DockWidgetFloatable |
                       QDockWidget::DockWidgetClosable);
        d->setMinimumSize(220, 140);   // keep floated panels usable
    }

    // Wayland: Qt moves floating docks via QWidget::move(), which compositors
    // ignore for toplevel windows, so a floated panel's title bar cannot be
    // dragged there (KDE Plasma Wayland and GNOME Wayland alike). Intercept
    // title-strip presses on floating docks and use the interactive move
    // protocol instead. X11/Windows keep Qt's native drag (drag-to-redock
    // included).
    m_wayland_drag_filter =
        QGuiApplication::platformName().startsWith(QLatin1String("wayland"),
                                                   Qt::CaseInsensitive);
    if (m_wayland_drag_filter) {
        for (QDockWidget* d : all_docks) {
            if (d) d->installEventFilter(this);
        }
    }
}

bool RubyMainWindow::eventFilter(QObject* watched, QEvent* event) {
    // App-wide scene undo/redo: Ctrl+Z / Ctrl+Shift+Z / Ctrl+Y from ANY panel
    // (inspector spinboxes, hierarchy, docks) — the viewport-only key handler
    // made undo feel broken everywhere else. The Script IDE keeps its own Qt
    // text undo (route_undo_shortcut decides).
    if (event->type() == QEvent::KeyPress) {
        auto* ke = static_cast<QKeyEvent*>(event);
        const bool is_save_key = (ke->key() == Qt::Key_S) &&
                                 ke->modifiers().testFlag(Qt::ControlModifier) &&
                                 !ke->modifiers().testFlag(Qt::ShiftModifier) &&
                                 !ke->modifiers().testFlag(Qt::AltModifier) &&
                                 !ke->modifiers().testFlag(Qt::MetaModifier);
        if (is_save_key) {
            onSaveFile();
            return true;
        }

        const bool is_new_obj_key = (ke->key() == Qt::Key_N) &&
                                    ke->modifiers().testFlag(Qt::ControlModifier) &&
                                    !ke->modifiers().testFlag(Qt::AltModifier) &&
                                    !ke->modifiers().testFlag(Qt::ShiftModifier) &&
                                    !ke->modifiers().testFlag(Qt::MetaModifier);
        if (is_new_obj_key) {
            onAddObject();
            return true;
        }

        const bool is_undo_key = (ke->key() == Qt::Key_Z || ke->key() == Qt::Key_Y) &&
                                 ke->modifiers().testFlag(Qt::ControlModifier) &&
                                 !ke->modifiers().testFlag(Qt::AltModifier) &&
                                 !ke->modifiers().testFlag(Qt::MetaModifier);
        if (is_undo_key && route_undo_shortcut(ke))
            return true;   // consumed — the focused widget must not re-handle it
        return QMainWindow::eventFilter(watched, event);
    }
    if (!m_wayland_drag_filter || !watched || event->type() != QEvent::MouseButtonPress)
        return QMainWindow::eventFilter(watched, event);

    QDockWidget* dock = qobject_cast<QDockWidget*>(watched);
    if (!dock || !dock->isFloating())
        return QMainWindow::eventFilter(watched, event);

    auto* me = static_cast<QMouseEvent*>(event);
    if (me->button() != Qt::LeftButton)
        return false;

    // Only the title strip starts a drag. Its bottom edge == where the dock's
    // content widget begins (the strip itself is painted on the QDockWidget,
    // so presses there have no child widget under the cursor).
    QWidget* content = dock->widget();
    if (!content) return false;
    const QPoint pos = me->position().toPoint();
    const int titleBottom = content->mapTo(dock, QPoint(0, 0)).y();
    if (pos.y() >= titleBottom || dock->childAt(pos))
        return false;   // content or a button — normal handling

    if (QWindow* wh = dock->windowHandle())
        wh->startSystemMove();
    return true;   // consume so Qt's broken move()-based drag never starts
}

// ── Panels lifecycle: respawn closed docks / reset the layout ───────────────
void RubyMainWindow::build_panels_menu(QMenu* view_menu) {
    if (!view_menu) return;
    auto* panels = view_menu->addMenu("&Panels");
    panels->setToolTip("Show / hide studio panels. Any panel closed by accident "
                       "can be brought straight back here.");
    auto* reset = panels->addAction("&Reset Panel Layout", this,
                                    &RubyMainWindow::reset_panel_layout);
    reset->setToolTip("Close any floating/separated panels and re-attach every "
                      "panel to its default position inside the window");
    panels->addSeparator();

    // One toggle per dock: unchecking hides the panel, checking brings it back
    // and re-attaches it exactly where it was docked before.
    const QList<QDockWidget*> docks = findChildren<QDockWidget*>();
    for (QDockWidget* dock : docks) {
        if (!dock) continue;
        QAction* act = dock->toggleViewAction();
        act->setText(dock->windowTitle().isEmpty() ? "Panel" : dock->windowTitle());
        act->setToolTip(QString("Show or hide the %1 panel").arg(act->text()));
        panels->addAction(act);
    }
}

void RubyMainWindow::reset_panel_layout() {
    const QList<QDockWidget*> all = { m_asset_dock, m_explorer_dock,
                                      m_animation_dock, m_template_palette_dock,
                                      m_template_inspector_dock, m_console_dock,
                                      m_scmap_inspector_dock };
    // Tear down whatever the user did (closed, moved, tabified or floated).
    for (QDockWidget* d : all) {
        if (!d) continue;
        d->setFloating(false);
        removeDockWidget(d);
    }

    addDockWidget(Qt::LeftDockWidgetArea, m_asset_dock);
    addDockWidget(Qt::LeftDockWidgetArea, m_template_palette_dock);
    tabifyDockWidget(m_asset_dock, m_template_palette_dock);

    addDockWidget(Qt::RightDockWidgetArea, m_explorer_dock);
    addDockWidget(Qt::RightDockWidgetArea, m_template_inspector_dock);
    tabifyDockWidget(m_explorer_dock, m_template_inspector_dock);

    addDockWidget(Qt::RightDockWidgetArea, m_scmap_inspector_dock);
    tabifyDockWidget(m_explorer_dock, m_scmap_inspector_dock);

    addDockWidget(Qt::BottomDockWidgetArea, m_console_dock);
    addDockWidget(Qt::BottomDockWidgetArea, m_animation_dock);
    tabifyDockWidget(m_console_dock, m_animation_dock);

    m_animation_dock->setVisible(false);
    m_scmap_inspector_dock->setVisible(false);
    for (QDockWidget* d : all) {
        if (d && d != m_animation_dock && d != m_scmap_inspector_dock && !d->isVisible()) d->show();
    }
    m_asset_dock->raise();
    m_explorer_dock->raise();
    m_console_dock->raise();

    const QString msg = "Panel layout reset — every panel is docked again.";
    ruby::core::ProjectContext::instance().set_status(msg);
    if (m_console) m_console->append_line(msg);
    set_status_indication(msg, "#38bdf8", 4000);
}

void RubyMainWindow::onNewProject() {
    NewProjectWizard wiz(this);
    if (wiz.exec() == QDialog::Accepted) {
        ModProject proj = wiz.get_project();
        QString err;
        if (!ProjectManager::instance().create_project(proj, &err)) {
            QMessageBox::critical(this, "Project Creation Failed",
                                  QString("Could not create project '%1':\n\n%2").arg(proj.name, err));
            return;
        }

        save_project_session();
        while (!m_docs.isEmpty()) close_document(0, false);

        ProjectManager::instance().open_project(proj.local_path);
        m_asset_browser->set_root_path(proj.local_path);
        ruby::core::ProjectContext::instance().set_project_dir(proj.local_path.toStdString());
        ruby::git::RubyGit::init_or_open(proj.local_path);
        ruby::core::ProjectContext::instance().set_status("Created and opened project: " + proj.name);

        load_project_session();
    }
}

void RubyMainWindow::onCloseProject() {
    if (!ProjectManager::instance().has_project()) {
        ruby::core::ProjectContext::instance().set_status("No project is currently open.", 3000);
        return;
    }
    save_project_session();
    while (!m_docs.isEmpty()) close_document(0);
    ProjectManager::instance().close_project();
    QSettings settings;
    settings.remove("last_project_path");
    m_asset_browser->set_root_path(QDir::homePath());
    ruby::core::ProjectContext::instance().set_project_dir("");
    ruby::core::ProjectContext::instance().set_status("Project closed.");
    m_return_to_welcome = true;
    close();
}

void RubyMainWindow::onUndo() {
    QWidget* focus = QApplication::focusWidget();
    if (m_script_ide && (focus == m_script_ide || m_script_ide->isAncestorOf(focus))) {
        m_script_ide->undo();
        return;
    }
    int mode = m_mode_tabs ? m_mode_tabs->currentIndex() : 0;
    if ((mode == 0 || mode == 3) && m_viewport_3d) {
        // Flush any armed property/inspector burst before checking canUndo
        if (m_scene_sync_undo_armed) {
            commit_pending_scene_undo();
        }
        if (m_viewport_3d->undo_stack()->canUndo()) {
            m_viewport_3d->undo();
            const int sel = m_viewport_3d->selected_object();
            const int comp_idx = (m_inspector ? m_inspector->inspected_component_index() : -1);
            if (comp_idx >= 0 && sel >= 0 && sel < static_cast<int>(m_viewport_3d->scene().objects.size()) &&
                comp_idx < static_cast<int>(m_viewport_3d->scene().objects[sel].components.size())) {
                if (m_scene_hierarchy) m_scene_hierarchy->select_component(sel, comp_idx);
                if (m_inspector) m_inspector->inspect_component(m_viewport_3d->scene(), sel, comp_idx);
            } else {
                if (m_scene_hierarchy) m_scene_hierarchy->select_object(sel);
                if (m_inspector && sel >= 0 && sel < static_cast<int>(m_viewport_3d->scene().objects.size())) {
                    m_inspector->inspect_scene_object(m_viewport_3d->scene(), sel);
                }
            }
            ruby::core::ProjectContext::instance().set_status("Undo", 2000);
        } else {
            ruby::core::ProjectContext::instance().set_status("Nothing to undo", 1500);
        }
    }
}

void RubyMainWindow::onRedo() {
    QWidget* focus = QApplication::focusWidget();
    if (m_script_ide && (focus == m_script_ide || m_script_ide->isAncestorOf(focus))) {
        m_script_ide->redo();
        return;
    }
    int mode = m_mode_tabs ? m_mode_tabs->currentIndex() : 0;
    if ((mode == 0 || mode == 3) && m_viewport_3d) {
        if (m_viewport_3d->undo_stack()->canRedo()) {
            m_viewport_3d->redo();
            const int sel = m_viewport_3d->selected_object();
            const int comp_idx = (m_inspector ? m_inspector->inspected_component_index() : -1);
            if (comp_idx >= 0 && sel >= 0 && sel < static_cast<int>(m_viewport_3d->scene().objects.size()) &&
                comp_idx < static_cast<int>(m_viewport_3d->scene().objects[sel].components.size())) {
                if (m_scene_hierarchy) m_scene_hierarchy->select_component(sel, comp_idx);
                if (m_inspector) m_inspector->inspect_component(m_viewport_3d->scene(), sel, comp_idx);
            } else {
                if (m_scene_hierarchy) m_scene_hierarchy->select_object(sel);
                if (m_inspector && sel >= 0 && sel < static_cast<int>(m_viewport_3d->scene().objects.size())) {
                    m_inspector->inspect_scene_object(m_viewport_3d->scene(), sel);
                }
            }
            ruby::core::ProjectContext::instance().set_status("Redo", 2000);
        } else {
            ruby::core::ProjectContext::instance().set_status("Nothing to redo", 1500);
        }
    }
}

void RubyMainWindow::onCut() {
    QWidget* focus = QApplication::focusWidget();
    if (m_script_ide && (focus == m_script_ide || m_script_ide->isAncestorOf(focus))) {
        m_script_ide->cut();
        return;
    }
    int mode = m_mode_tabs ? m_mode_tabs->currentIndex() : 0;
    if ((mode == 0 || mode == 3) && m_viewport_3d) {
        m_viewport_3d->cut_scene_selection();
        if (m_scene_hierarchy) {
            m_scene_hierarchy->set_scene(m_viewport_3d->scene());
            m_scene_hierarchy->select_object(m_viewport_3d->selected_object());
        }
        ruby::core::ProjectContext::instance().set_status("Cut object to clipboard", 2000);
    }
}

void RubyMainWindow::onCopy() {
    QWidget* focus = QApplication::focusWidget();
    if (m_script_ide && (focus == m_script_ide || m_script_ide->isAncestorOf(focus))) {
        m_script_ide->copy();
        return;
    }
    int mode = m_mode_tabs ? m_mode_tabs->currentIndex() : 0;
    if ((mode == 0 || mode == 3) && m_viewport_3d) {
        m_viewport_3d->copy_scene_selection();
        ruby::core::ProjectContext::instance().set_status("Copied object to clipboard", 2000);
    }
}

void RubyMainWindow::onPaste() {
    QWidget* focus = QApplication::focusWidget();
    if (m_script_ide && (focus == m_script_ide || m_script_ide->isAncestorOf(focus))) {
        m_script_ide->paste();
        return;
    }
    int mode = m_mode_tabs ? m_mode_tabs->currentIndex() : 0;
    if ((mode == 0 || mode == 3) && m_viewport_3d) {
        m_viewport_3d->paste_scene_selection();
        if (m_scene_hierarchy) {
            m_scene_hierarchy->set_scene(m_viewport_3d->scene());
            m_scene_hierarchy->select_object(m_viewport_3d->selected_object());
        }
        ruby::core::ProjectContext::instance().set_status("Pasted object", 2000);
    }
}

void RubyMainWindow::onDuplicate() {
    int mode = m_mode_tabs ? m_mode_tabs->currentIndex() : 0;
    if ((mode == 0 || mode == 3) && m_viewport_3d) {
        m_viewport_3d->duplicate_scene_selection();
        if (m_scene_hierarchy) {
            m_scene_hierarchy->set_scene(m_viewport_3d->scene());
            m_scene_hierarchy->select_object(m_viewport_3d->selected_object());
        }
        ruby::core::ProjectContext::instance().set_status("Duplicated object", 2000);
    }
}

void RubyMainWindow::onDelete() {
    int mode = m_mode_tabs ? m_mode_tabs->currentIndex() : 0;
    if ((mode == 0 || mode == 3) && m_viewport_3d) {
        m_viewport_3d->delete_scene_selection();
        if (m_scene_hierarchy) {
            m_scene_hierarchy->set_scene(m_viewport_3d->scene());
            m_scene_hierarchy->select_object(m_viewport_3d->selected_object());
        }
        ruby::core::ProjectContext::instance().set_status("Deleted object", 2000);
    }
}

void RubyMainWindow::onSelectAll() {
    QWidget* focus = QApplication::focusWidget();
    if (m_script_ide && (focus == m_script_ide || m_script_ide->isAncestorOf(focus))) {
        m_script_ide->selectAll();
        return;
    }
}

void RubyMainWindow::onOpenRecentProject(const QString& local_path) {
    if (local_path.isEmpty() || !QDir(local_path).exists()) return;
    save_project_session();
    while (!m_docs.isEmpty()) close_document(0, false);
    ProjectManager::instance().open_project(local_path);
    m_asset_browser->set_root_path(local_path);
    ruby::core::ProjectContext::instance().set_project_dir(local_path.toStdString());
    ruby::git::RubyGit::init_or_open(local_path);
    ruby::core::ProjectContext::instance().set_status("Project loaded: " + local_path);
    load_project_session();
}

void RubyMainWindow::onImportResources(const QString& target_folder) {
    QString dest_dir;
    if (!target_folder.isEmpty() && QDir(target_folder).exists()) {
        dest_dir = target_folder;
    } else if (ProjectManager::instance().has_project()) {
        dest_dir = QDir(ProjectManager::instance().current_project().local_path).filePath("resources");
    } else if (m_viewport_3d && m_viewport_3d->has_scene() && !m_viewport_3d->editable_scene().filepath.empty()) {
        dest_dir = QString::fromStdString(fs::path(m_viewport_3d->editable_scene().filepath).parent_path().string());
    } else if (m_asset_browser && !m_asset_browser->current_selected_folder().isEmpty() && QDir(m_asset_browser->current_selected_folder()).exists()) {
        dest_dir = m_asset_browser->current_selected_folder();
    } else {
        dest_dir = QDir::homePath() + "/SwordigoStudio/resources";
    }

    if (!QDir(dest_dir).exists()) {
        QDir().mkpath(dest_dir);
    }

    QStringList files = QFileDialog::getOpenFileNames(
        this,
        tr("Import Assets / Resources (Auto-pushes to Phone Mod Directory)"),
        QString(),
        tr("All Supported Assets (*.pod *.POD *.glb *.GLB *.gltf *.fbx *.obj *.pvr *.PVR *.tex *.TEX *.png *.PNG *.jpg *.JPG *.scene *.SCENE *.scmap *.SCMAP *.lua *.LUA *.scl *.SCL *.gdata *.GDATA *.gopt *.gplayer *.gstate *.swdm *.sounds *.fnt *.atlas *.fr);;3D Models (*.pod *.glb *.gltf *.fbx *.obj);;Textures (*.png *.pvr *.tex *.jpg);;All Files (*.*)")
    );
    if (files.isEmpty()) return;

    QString mod_id = ProjectManager::instance().has_project() ? ProjectManager::instance().current_project().id : QString();
    if (mod_id.isEmpty()) {
        QRegularExpression rx(R"(projects[/\\]([^/\\]+))");
        auto match = rx.match(dest_dir);
        if (match.hasMatch()) {
            mod_id = match.captured(1);
        }
    }

    int imported_count = 0;
    int pushed_count = 0;
    QStringList failed_files;
    const bool dev_connected = AdbManager::instance().is_device_connected();

    for (const QString& src : files) {
        QFileInfo fi(src);
        QString dest_file = QDir(dest_dir).filePath(fi.fileName());
        if (QFile::exists(dest_file)) {
            QFile::remove(dest_file);
        }
        if (QFile::copy(src, dest_file)) {
            imported_count++;

            // Auto-push to phone mod directory if ADB device is connected!
            if (dev_connected) {
                bool pushed = false;
                if (ProjectManager::instance().has_project()) {
                    pushed = ProjectManager::instance().push_resource(dest_file);
                } else if (!mod_id.isEmpty()) {
                    QString remote_file = ProjectManager::instance().device_mod_path(mod_id) + "resources/" + fi.fileName();
                    pushed = ProjectManager::instance().push_with_scoped_storage_fallback(dest_file, remote_file);
                } else {
                    QString remote_file = QString("/sdcard/Android/data/net.kiwi.launcher/files/mods/current/resources/") + fi.fileName();
                    pushed = ProjectManager::instance().push_with_scoped_storage_fallback(dest_file, remote_file);
                }
                if (pushed) {
                    pushed_count++;
                    if (m_console) {
                        m_console->append_line(QString("[ADB] Autopushed '%1' to phone mod dir.").arg(fi.fileName()));
                    }
                }
            }
        } else {
            failed_files.append(fi.fileName());
        }
    }

    if (m_asset_browser) {
        m_asset_browser->refresh_now();
    }

    if (m_viewport_3d && m_viewport_3d->has_scene()) {
        m_viewport_3d->reload_scene_libraries();
        m_viewport_3d->update();
    }

    if (imported_count > 0) {
        QString msg;
        if (pushed_count > 0) {
            msg = QString("Imported %1 asset(s) and autopushed %2 to phone mod dir.").arg(imported_count).arg(pushed_count);
        } else if (dev_connected) {
            msg = QString("Imported %1 asset(s) to %2").arg(imported_count).arg(QFileInfo(dest_dir).fileName());
        } else {
            msg = QString("Imported %1 asset(s) (Connect phone via USB for auto-push)").arg(imported_count);
        }
        ruby::core::ProjectContext::instance().set_status(msg, 6000);
        if (m_console) m_console->append_line("[IMPORT] " + msg);
        set_status_indication(msg, "#4ade80", 6000);
    }
    if (!failed_files.isEmpty()) {
        QMessageBox::warning(this, tr("Import Notice"),
                             tr("Could not import the following files:\n%1").arg(failed_files.join("\n")));
    }
}

void RubyMainWindow::save_project_session() {
    if (!ProjectManager::instance().has_project()) return;
    const QString root = ProjectManager::instance().current_project().local_path;
    if (root.isEmpty() || !QDir(root).exists()) return;

    QDir(root).mkpath(".studio");
    const QString session_file = QDir(root).filePath(".studio/session.json");

    QJsonObject obj;
    QJsonArray open_files;
    QStringList paths;
    for (const auto& doc : m_docs) {
        if (!doc.path.isEmpty() && QFile::exists(doc.path)) {
            open_files.append(doc.path);
            paths.append(doc.path);
        }
    }
    obj["open_files"] = open_files;

    QString active_path;
    if (m_active_doc >= 0 && m_active_doc < m_docs.size()) {
        active_path = m_docs[m_active_doc].path;
        obj["active_file"] = active_path;
        obj["active_index"] = m_active_doc;
    }

    const float speed = m_viewport_3d ? m_viewport_3d->fly_speed() : 40.0f;
    obj["fly_speed"] = speed;

    QJsonDocument jdoc(obj);
    QFile f(session_file);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(jdoc.toJson(QJsonDocument::Indented));
        f.close();
    }

    QSettings settings;
    settings.setValue("last_project_path", root);
    settings.setValue("project_sessions/" + root + "/fly_speed", speed);
    settings.setValue("project_sessions/" + root + "/open_files", paths);
    if (!active_path.isEmpty()) {
        settings.setValue("project_sessions/" + root + "/active_file", active_path);
    }
}

void RubyMainWindow::load_project_session() {
    if (!ProjectManager::instance().has_project()) return;
    const QString root = ProjectManager::instance().current_project().local_path;
    if (root.isEmpty() || !QDir(root).exists()) return;

    const QString session_file = QDir(root).filePath(".studio/session.json");
    QStringList files_to_open;
    QString active_target;
    float restored_fly_speed = 40.0f;
    bool has_speed = false;

    if (QFile::exists(session_file)) {
        QFile f(session_file);
        if (f.open(QIODevice::ReadOnly)) {
            QJsonDocument jdoc = QJsonDocument::fromJson(f.readAll());
            if (jdoc.isObject()) {
                QJsonObject obj = jdoc.object();
                if (obj.contains("fly_speed")) {
                    restored_fly_speed = static_cast<float>(obj["fly_speed"].toDouble(40.0));
                    has_speed = true;
                }
                if (obj.contains("open_files") && obj["open_files"].isArray()) {
                    for (const auto& val : obj["open_files"].toArray()) {
                        QString p = val.toString();
                        if (!files_to_open.contains(p)) {
                            files_to_open.append(p);
                        }
                    }
                }
                if (obj.contains("active_file")) {
                    active_target = obj["active_file"].toString();
                }
            }
            f.close();
        }
    }

    QSettings settings;
    if (!has_speed && settings.contains("project_sessions/" + root + "/fly_speed")) {
        restored_fly_speed = settings.value("project_sessions/" + root + "/fly_speed", 40.0f).toFloat();
        has_speed = true;
    }

    if (m_viewport_3d && has_speed) {
        m_viewport_3d->set_fly_speed(restored_fly_speed);
    }

    if (files_to_open.isEmpty() && settings.contains("project_sessions/" + root + "/open_files")) {
        files_to_open = settings.value("project_sessions/" + root + "/open_files").toStringList();
        if (active_target.isEmpty()) {
            active_target = settings.value("project_sessions/" + root + "/active_file").toString();
        }
    }

    auto resolve_path = [&](const QString& p) -> QString {
        if (p.isEmpty()) return QString();
        if (QFile::exists(p)) return p;
        const QString fname = QFileInfo(p).fileName();
        QString rel_cand = QDir(root).filePath(p);
        if (QFile::exists(rel_cand)) return rel_cand;
        QString res_cand = QDir(root).filePath("resources/" + fname);
        if (QFile::exists(res_cand)) return res_cand;
        QString vdir = ProjectManager::instance().vanilla_resources_dir();
        QString vcand = QDir(vdir).filePath(fname);
        if (QFile::exists(vcand)) return vcand;
        QString vcache = QDir::homePath() + "/.local/share/SwordigoStudio/vanilla_resources/" + fname;
        if (QFile::exists(vcache)) return vcache;
        return QString();
    };

    ++m_loading_doc;
    for (const QString& raw_path : files_to_open) {
        QString resolved = resolve_path(raw_path);
        if (!resolved.isEmpty()) {
            open_document(resolved);
        }
    }

    int active_idx = -1;
    QString resolved_active = resolve_path(active_target);
    if (!resolved_active.isEmpty()) {
        for (int i = 0; i < m_docs.size(); ++i) {
            if (m_docs[i].path == resolved_active ||
                QFileInfo(m_docs[i].path).fileName() == QFileInfo(resolved_active).fileName()) {
                active_idx = i;
                break;
            }
        }
    }

    // Fallback: If no files were opened from session, automatically open world.scmap or first .scene in resources
    if (m_docs.isEmpty()) {
        QString scm = root + "/resources/world.scmap";
        if (QFileInfo::exists(scm)) {
            open_document(scm);
        } else {
            QDir res_dir(root + "/resources");
            QStringList scenes = res_dir.entryList({"*.scene"}, QDir::Files);
            if (!scenes.isEmpty()) {
                open_document(res_dir.filePath(scenes.first()));
            } else {
                QString v_graveyard = resolve_path("beyond_graveyard.scene");
                if (!v_graveyard.isEmpty()) {
                    open_document(v_graveyard);
                }
            }
        }
        if (!m_docs.isEmpty()) active_idx = 0;
    }

    if (active_idx >= 0 && active_idx < m_docs.size()) {
        m_doc_tabs->setCurrentIndex(active_idx);
        activate_document(active_idx);
    } else if (!m_docs.isEmpty()) {
        m_doc_tabs->setCurrentIndex(0);
        activate_document(0);
    }

    if (m_loading_doc > 0) --m_loading_doc;
    sync_views();
}

void RubyMainWindow::onDeleteModProject() {
    DeleteModDialog dlg(this);
    if (ProjectManager::instance().has_project()) {
        dlg.set_selected_mod(ProjectManager::instance().current_project().id);
    }
    connect(&dlg, &DeleteModDialog::modDeleted, this, [this](const QString& mod_id) {
        if (ProjectManager::instance().has_project() && ProjectManager::instance().current_project().id == mod_id) {
            onCloseProject();
        }
        ruby::core::ProjectContext::instance().set_status(
            QString("Deleted mod '%1' (and /Android/data on device).").arg(mod_id), 6000
        );
    });
    dlg.exec();
}

void RubyMainWindow::onOpenProjectStructure() {
    if (!ProjectManager::instance().has_project()) {
        ruby::core::ProjectContext::instance().set_status("Open a project to view structure & metadata.", 3000);
        return;
    }
    if (!m_proj_structure_dialog) {
        m_proj_structure_dialog = new ProjectStructureDialog(this);
        connect(m_proj_structure_dialog, &ProjectStructureDialog::projectDeleted, this, [this](const QString&) {
            onCloseProject();
        });
    }
    m_proj_structure_dialog->load_project(ProjectManager::instance().current_project());
    m_proj_structure_dialog->exec();
}

void RubyMainWindow::populate_search_scene_objects() {
    if (!m_search_everywhere_dialog) return;
    std::vector<SearchEverywhereDialog::SceneObjectEntry> scene_objs;
    if (m_viewport_3d && m_viewport_3d->has_scene()) {
        const auto& sc = m_viewport_3d->scene();
        for (size_t i = 0; i < sc.objects.size(); ++i) {
            const auto& o = sc.objects[i];
            SearchEverywhereDialog::SceneObjectEntry entry;
            entry.index = static_cast<int>(i);
            entry.name = QString::fromStdString(o.name);
            entry.template_name = QString::fromStdString(o.template_name);
            entry.x = o.pos_x;
            entry.y = o.pos_y;
            entry.z = o.pos_z;

            std::string low_name = o.name;
            for (char& c : low_name) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

            if (o.is_portal || low_name.rfind("portal", 0) == 0) entry.role = "Portal";
            else if (o.is_spawn_point || low_name.rfind("spawn", 0) == 0) entry.role = "Spawn";
            else if (!o.ground_meshes.empty()) entry.role = "Ground";
            else if (!o.mesh_name.empty()) entry.role = "Model";
            else {
                bool is_col = false;
                for (const auto& c : (o.resolved_components.empty() ? o.components : o.resolved_components)) {
                    if (c.type_name.find("Collision") != std::string::npos ||
                        c.type_name.find("Shape") != std::string::npos ||
                        c.payload_field == 120 || c.payload_field == 121) {
                        is_col = true;
                        break;
                    }
                }
                if (is_col || low_name.find("collision") != std::string::npos || low_name.find("trigger") != std::string::npos) {
                    entry.role = "Collision";
                } else if (low_name.find("light") != std::string::npos) {
                    entry.role = "Light";
                } else {
                    entry.role = "Object";
                }
            }
            scene_objs.push_back(entry);
        }
    }
    m_search_everywhere_dialog->set_scene_objects(scene_objs);
}

void RubyMainWindow::onJumpToObject() {
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) {
        ruby::core::ProjectContext::instance().set_status("Open a scene first to jump to objects.", 3000);
        return;
    }

    if (!m_search_everywhere_dialog) {
        m_search_everywhere_dialog = new SearchEverywhereDialog(this);
        connect(m_search_everywhere_dialog, &SearchEverywhereDialog::fileSelected,
                this, [this](const QString& path) { open_document(path); });
        connect(m_search_everywhere_dialog, &SearchEverywhereDialog::objectSelected,
                this, [this](int obj_idx) {
            if (m_viewport_3d && m_viewport_3d->has_scene()) {
                ruby::core::ProjectContext::instance().set_selected_object(obj_idx);
                m_viewport_3d->focus_object(obj_idx);
                const auto& sc = m_viewport_3d->scene();
                if (obj_idx >= 0 && obj_idx < static_cast<int>(sc.objects.size())) {
                    ruby::core::ProjectContext::instance().set_status(
                        QString("Jumped to: %1").arg(QString::fromStdString(sc.objects[obj_idx].name)), 2500);
                }
            }
        });
    }

    populate_search_scene_objects();
    m_search_everywhere_dialog->open_for_scene_objects(m_viewport_3d->selected_object());
}

void RubyMainWindow::onAddObject() {
    if (m_viewport_3d && m_viewport_3d->has_scene()) {
        m_viewport_3d->prompt_add_object_at_cursor(QCursor::pos());
    } else {
        ruby::core::ProjectContext::instance().set_status("Open a scene (.lvl) first to create new objects (or File > New Mod Project).", 4000);
    }
}

void RubyMainWindow::onSearchEverywhere() {
    QString root_path;
    if (ProjectManager::instance().has_project()) {
        root_path = ProjectManager::instance().current_project().local_path;
    } else if (m_active_doc >= 0 && m_active_doc < m_docs.size() && !m_docs[m_active_doc].path.isEmpty()) {
        root_path = QFileInfo(m_docs[m_active_doc].path).dir().absolutePath();
    } else {
        root_path = QDir::currentPath();
    }
    QString vanilla_path = ProjectManager::instance().vanilla_resources_dir();

    if (!m_search_everywhere_dialog) {
        m_search_everywhere_dialog = new SearchEverywhereDialog(this);
        connect(m_search_everywhere_dialog, &SearchEverywhereDialog::fileSelected,
                this, [this](const QString& path) { open_document(path); });
        connect(m_search_everywhere_dialog, &SearchEverywhereDialog::objectSelected,
                this, [this](int obj_idx) {
            if (m_viewport_3d && m_viewport_3d->has_scene()) {
                ruby::core::ProjectContext::instance().set_selected_object(obj_idx);
                m_viewport_3d->focus_object(obj_idx);
                const auto& sc = m_viewport_3d->scene();
                if (obj_idx >= 0 && obj_idx < static_cast<int>(sc.objects.size())) {
                    ruby::core::ProjectContext::instance().set_status(
                        QString("Jumped to: %1").arg(QString::fromStdString(sc.objects[obj_idx].name)), 2500);
                }
            }
        });
    }

    populate_search_scene_objects();
    m_search_everywhere_dialog->refresh_files(root_path, vanilla_path);
    m_search_everywhere_dialog->exec();
}

void RubyMainWindow::onLaunchModOnDevice() {
    if (!ProjectManager::instance().has_project()) {
        ruby::core::ProjectContext::instance().set_status("Open a project first to launch on device.", 4000);
        return;
    }
    if (!AdbManager::instance().is_device_connected()) {
        ruby::core::ProjectContext::instance().set_status("No Android device connected via ADB.", 4000);
        return;
    }

    onSaveFile();
    ruby::core::ProjectContext::instance().set_status("Syncing mod to device...");

    RubyMainWindow* win = this;
    std::thread([win]() {
        bool ok = ProjectManager::instance().push_all_resources();
        QString out;
        bool started = false;
        if (ok) {
            started = AdbManager::instance().shell("am start -n net.kiwi.launcher/.MainActivity", &out);
            if (!started) {
                started = AdbManager::instance().shell("monkey -p net.kiwi.launcher -c android.intent.category.LAUNCHER 1", &out);
            }
        }
        QMetaObject::invokeMethod(win, [win, ok, started, out]() {
            if (ok && started) {
                ruby::core::ProjectContext::instance().set_status("Launched mod on device via Kiwi Launcher!", 4000);
                if (win->m_console) {
                    win->m_console->append_line("[ADB] Launched net.kiwi.launcher on " + AdbManager::instance().device_serial());
                }
            } else if (!ok) {
                ruby::core::ProjectContext::instance().set_status("Sync failed before launching mod.", 4000);
            } else {
                ruby::core::ProjectContext::instance().set_status("Could not start Kiwi Launcher: " + out, 5000);
            }
        }, Qt::QueuedConnection);
    }).detach();
}

void RubyMainWindow::onStopModOnDevice() {
    if (!AdbManager::instance().is_device_connected()) return;
    AdbManager::instance().shell("am force-stop net.kiwi.launcher");
    ruby::core::ProjectContext::instance().set_status("Stopped Kiwi Launcher on device.", 3000);
    if (m_console) {
        m_console->append_line("[ADB] Force stopped net.kiwi.launcher");
    }
}

void RubyMainWindow::onSyncAllToDevice() {
    if (!ProjectManager::instance().has_project()) {
        ruby::core::ProjectContext::instance().set_status("Open a project first to sync resources.", 4000);
        return;
    }
    if (!AdbManager::instance().is_device_connected()) {
        ruby::core::ProjectContext::instance().set_status("No Android device connected via ADB.", 4000);
        return;
    }
    ruby::core::ProjectContext::instance().set_status("Syncing all resources to device...");
    // Run the potentially long ADB push off the main thread so the UI stays
    // responsive (each adb push can take 0.5–5 seconds per file).
    RubyMainWindow* win = this;
    std::thread([win]() {
        bool ok = ProjectManager::instance().push_all_resources();
        QMetaObject::invokeMethod(win, [win, ok]() {
            if (ok) {
                ruby::core::ProjectContext::instance().set_status("All resources synced to device!", 4000);
            } else {
                ruby::core::ProjectContext::instance().set_status("Failed to sync some resources.", 4000);
            }
        }, Qt::QueuedConnection);
    }).detach();
}

void RubyMainWindow::update_adb_device_status() {
    if (!m_adb_status_label) return;
    if (AdbManager::instance().is_device_connected()) {
        QString s = AdbManager::instance().device_serial();
        m_adb_status_label->setText(QString("<span style='color:#98c379;'>●</span> ADB: %1").arg(s));
        m_adb_status_label->setToolTip(QString("Device %1 is connected over ADB.\nClick to refresh.").arg(s));
    } else {
        m_adb_status_label->setText("<span style='color:#e06c75;'>○</span> No ADB Device");
        m_adb_status_label->setToolTip("No device detected. Connect via USB/Wi-Fi and click to refresh.");
    }
}

void RubyMainWindow::set_status_indication(const QString& text, const QString& color_hex, int timeout_ms) {
    if (!m_status_label) return;

    QString color = color_hex;
    if (color.isEmpty()) {
        if (text.contains("pushed", Qt::CaseInsensitive) || text.contains("success", Qt::CaseInsensitive)) {
            color = "#4ade80"; // green
        } else if (text.contains("pushing", Qt::CaseInsensitive) || text.contains("Syncing", Qt::CaseInsensitive)) {
            color = "#fbbf24"; // amber
        } else if (text.contains("fail", Qt::CaseInsensitive) || text.contains("error", Qt::CaseInsensitive) || text.contains("blocked", Qt::CaseInsensitive)) {
            color = "#f87171"; // red
        } else if (text.contains("Saved", Qt::CaseInsensitive)) {
            color = "#38bdf8"; // sky blue
        } else {
            color = "#cbd5e1"; // slate
        }
    }

    m_status_label->setStyleSheet(QString(
        "QLabel { color: %1; font-size: 11px; padding: 2px 10px; font-weight: 600; background: transparent; }"
    ).arg(color));
    m_status_label->setText(text);

    if (m_status_timer) {
        m_status_timer->stop();
    }
    if (timeout_ms > 0) {
        if (!m_status_timer) {
            m_status_timer = new QTimer(this);
            m_status_timer->setSingleShot(true);
            connect(m_status_timer, &QTimer::timeout, this, [this]() {
                if (m_status_label) {
                    m_status_label->setStyleSheet(
                        "QLabel { color: #64748b; font-size: 11px; padding: 2px 10px; font-weight: 500; background: transparent; }"
                    );
                    m_status_label->setText(tr("Ready"));
                }
            });
        }
        m_status_timer->start(timeout_ms);
    }
}

void RubyMainWindow::onScmapLevelDoubleClicked(const QString& level_name) {
    if (level_name.isEmpty()) return;
    QString target = level_name;
    if (!target.endsWith(".scene", Qt::CaseInsensitive)) target += ".scene";

    QString found_path;
    if (ProjectManager::instance().has_project()) {
        QString p = ProjectManager::instance().current_project().local_path + "resources/" + target;
        if (QFileInfo::exists(p)) found_path = p;
        else {
            p = ProjectManager::instance().current_project().local_path + "/" + target;
            if (QFileInfo::exists(p)) found_path = p;
        }
    }
    if (found_path.isEmpty() && m_active_doc >= 0 && m_active_doc < m_docs.size()) {
        QString dir = QFileInfo(m_docs[m_active_doc].path).absolutePath();
        QString p = dir + "/" + target;
        if (QFileInfo::exists(p)) found_path = p;
        else {
            p = dir + "/resources/" + target;
            if (QFileInfo::exists(p)) found_path = p;
        }
    }
    if (!found_path.isEmpty()) {
        open_document(found_path);
    } else {
        ruby::core::ProjectContext::instance().set_status("Scene file not found: " + target, 3000);
    }
}

void RubyMainWindow::onOpenTools() {
    if (m_tools) m_mode_tabs->setCurrentWidget(m_tools);
}

void RubyMainWindow::onOpenDesktopIntegration() {
    ruby::editor::DesktopIntegrationDialog dlg(this);
    dlg.exec();
}

void RubyMainWindow::onOpenProject() {
    QString dir = QFileDialog::getExistingDirectory(this, "Open Swordigo Mod Project Directory");
    if (!dir.isEmpty()) {
        save_project_session();
        while (!m_docs.isEmpty()) close_document(0, false);
        ProjectManager::instance().open_project(dir);
        m_asset_browser->set_root_path(dir);
        ruby::core::ProjectContext::instance().set_project_dir(dir.toStdString());
        ruby::git::RubyGit::init_or_open(dir);
        ruby::core::ProjectContext::instance().set_status("Project loaded: " + dir);
        load_project_session();
    }
}

void RubyMainWindow::onOpenFile() {
    QString file = QFileDialog::getOpenFileName(this, "Open Swordigo Asset", QString(),
        "Swordigo Assets (*.pod *.POD *.glb *.GLB *.gltf *.GLTF *.obj *.OBJ *.pvr *.PVR *.tex *.TEX *.png *.PNG *.jpg *.JPG *.scl *.SCL *.scene *.SCENE *.scn *.SCN *.lua *.LUA *.swdm *.SWDM *.gmesh *.gdata *.GDATA *.gopt *.GOPT *.gplayer *.GPLAYER *.gstate *.GSTATE *.scmap *.SCMAP *.sounds *.SOUNDS *.fnt *.FNT *.atlas *.ATLAS *.fr *.FR);;All Files (*)");
    if (!file.isEmpty()) {
        onFileSelectedInBrowser(file);
    }
}

void RubyMainWindow::onImportApk() {
    if (!m_apk_session) return;
    if (!m_apk_session->import_apk(this)) return;   // errors surfaced via status bar

    const apk::Session& s = m_apk_session->session();
    const std::string assets = s.session_dir + "/" + s.assets_subdir;

    // Project + asset roots point at the extraction: the 3D viewport's scene
    // roots (project_dir/assets/resources, …) and the Asset Browser resolve
    // from the session tree, so the user edits loose files as usual.
    ruby::core::ProjectContext::instance().set_project_dir(s.session_dir);
    const QString resources = QString::fromStdString(assets + "/resources");
    m_asset_browser->set_root_path(QFileInfo::exists(resources)
                                       ? resources
                                       : QString::fromStdString(assets));

    ruby::core::ProjectContext::instance().set_status(
        QString("APK session active: %1 — Export as APK… is now available.")
            .arg(QString::fromStdString(s.session_id)),
        8000);
}

void RubyMainWindow::onExportApk() {
    if (!m_apk_session || !m_apk_session->has_session()) return;
    // Repack + sign land in master TODO 4.1b/4.1c (shared zip writer is live;
    // the session tree is already a full editable copy). Until then, never
    // silently do nothing: say exactly where the feature is.
    ruby::core::ProjectContext::instance().set_status(
        "APK export arrives with master TODO 4.1b (repack) + 4.1c (native v1 "
        "signer) — the session tree is untouched for now.",
        8000);
}

void RubyMainWindow::onSaveFile() {
    if (m_active_doc < 0 && m_doc_tabs && m_doc_tabs->currentIndex() >= 0) {
        m_active_doc = m_doc_tabs->currentIndex();
    }
    if (m_active_doc < 0 || m_active_doc >= m_docs.size()) {
        set_status_indication("No active file to save.", "#f87171", 3000);
        return;
    }

    // Commit any in-progress edit from currently focused widget (e.g. QSpinBox or QLineEdit)
    if (QWidget* fw = focusWidget()) {
        fw->clearFocus();
    }

    const int idx = m_active_doc;
    RubyDocEntry& doc = m_docs[idx];

    const bool can_push = AdbManager::instance().is_device_connected() &&
                          ProjectManager::instance().has_project();

    if (doc.kind == "scmap") {
        if (m_scmap_view) {
            QByteArray data = scmap::encode_bytes(m_scmap_view->get_map());
            QFile f(doc.path);
            if (f.open(QIODevice::WriteOnly)) {
                f.write(data);
                f.close();
                m_dirty_scripts.remove(doc.path);
                refresh_tab_labels();
                const QString scm_path = doc.path;
                const QString scm_name = QFileInfo(doc.path).fileName();
                if (can_push) {
                    set_status_indication("Saved file and pushing: " + scm_name, "#f59e0b", 5000);
                    RubyMainWindow* win = this;
                    std::thread([win, scm_path, scm_name]() {
                        bool pushed = ProjectManager::instance().push_resource(scm_path);
                        QMetaObject::invokeMethod(win, [win, scm_name, pushed]() {
                            if (pushed) win->set_status_indication("Saved file and pushed: " + scm_name, "#4ade80", 5000);
                            else win->set_status_indication("Saved file (push failed): " + scm_name, "#fbbf24", 5000);
                        }, Qt::QueuedConnection);
                    }).detach();
                } else {
                    set_status_indication("Saved file: " + scm_name, "#38bdf8", 4000);
                }
                return;
            }
        }
    }

    if (doc.kind == "gamedata") {
        if (m_gamedata_editor) {
            QByteArray data = m_gamedata_editor->encode_bytes();
            QFile f(doc.path);
            if (f.open(QIODevice::WriteOnly)) {
                f.write(data);
                f.close();
                m_gamedata_editor->mark_clean();
                m_dirty_scripts.remove(doc.path);
                refresh_tab_labels();
                const QString gd_path = doc.path;
                const QString gd_name = QFileInfo(doc.path).fileName();
                if (can_push) {
                    set_status_indication("Saved file and pushing: " + gd_name, "#f59e0b", 5000);
                    RubyMainWindow* win = this;
                    std::thread([win, gd_path, gd_name]() {
                        bool pushed = ProjectManager::instance().push_resource(gd_path);
                        QMetaObject::invokeMethod(win, [win, gd_name, pushed]() {
                            if (pushed) win->set_status_indication("Saved file and pushed: " + gd_name, "#4ade80", 5000);
                            else win->set_status_indication("Saved file (push failed): " + gd_name, "#fbbf24", 5000);
                        }, Qt::QueuedConnection);
                    }).detach();
                } else {
                    set_status_indication("Saved file: " + gd_name, "#38bdf8", 4000);
                }
                return;
            }
        }
    }

    const QString target = (doc.kind == "script" || doc.kind == "scene") ? doc.path : QString();
    if (target.isEmpty()) return;
    const bool is_scene = doc.kind == "scene";

    // Ctrl+S while Mesh Edit is armed: commit the session FIRST. The commit
    // regenerates the polygon through boulder, emits sceneEdited (marking the
    // doc structured-dirty and re-syncing the FileRift text), and restores the
    // camera — so the save below writes the edited mesh rather than a stale
    // buffer, and the viewport is never left in the projection-locked view.
    if (is_scene && m_viewport_3d && m_viewport_3d->mesh_edit_active()) {
        m_viewport_3d->set_mesh_edit(false);
        // end_mesh_edit() deliberately keeps the session open when the apply
        // (boulder regenerate) fails so it can be fixed. Saving then would
        // write stale geometry under a locked camera — abort instead.
        if (m_viewport_3d->mesh_edit_active()) {
            set_status_indication(
                "Save aborted: the mesh commit failed — fix the mesh, then save again.", "#f87171", 5000);
            return;
        }
    }

    // Binary-format docs must never be written as raw text — that turns the
    // binary protobuf into FileRift markup the engine cannot load.
    const QString fr_type = filerift_type_for_path(doc.path);
    const bool is_binary_format = is_scene || !fr_type.isEmpty() ||
                                  !m_script_types.value(doc.path).isEmpty();
    if (is_binary_format && !doc.encode_filerift) {
        set_status_indication(
            "Save blocked: FileRift 'Save as Raw Text' is on for " +
            QFileInfo(doc.path).fileName() +
            " — re-enable 'Encode to Binary on Save'.", "#f87171", 5000);
        return;
    }

    // SCENE SAVE:
    // If the active document is a scene:
    // When 3D Viewport is the active mode tab (tab 0), ALWAYS save structured (100% reliable).
    // Only if the Script IDE tab is active and has genuine user-typed text edits do we save text.
    if (is_scene) {
        const bool in_viewport_mode = (m_mode_tabs && m_mode_tabs->currentIndex() == 0);
        if (!in_viewport_mode && scene_has_user_text_edits(target)) {
            set_status_indication("Saving FileRift text edits; the 3D view reloads from disk after save.", "#38bdf8", 3000);
        } else {
            save_scene_doc_structured(idx);
            return;
        }
    }

    // Default path: persist the FileRift-encoded editor buffer (script or
    // scene markup). Re-encoding writes binary the engine can load.
    if (m_script_ide->current_file_path() != target) {
        snapshot_active_script();
        load_doc_into_ide(idx);
    }
    if (m_script_ide->save_file()) {
        const QString path = m_script_ide->current_file_path();
        m_script_buffers[path] = m_script_ide->full_text();
        m_dirty_scripts.remove(path);
        m_user_text_paths.remove(path);   // typed text is on disk now
        // Drop any in-flight scene-text sync: the buffer just became the
        // on-disk truth, a stale RAM-snapshot decode must not overwrite it.
        ++m_scene_text_sync_seq;
        m_script_ide->document()->setModified(false);
        refresh_tab_labels();
        // A text save rewrote the binary: refresh the viewport's structured RAM
        // so a later gizmo edit starts from the freshly-encoded state. When the
        // object structure is unchanged this swaps in place — no camera reset,
        // no GPU rebuild, no loading flash; only structural changes fall back
        // to a full (camera-preserving) reload.
        if (is_scene && m_viewport_3d && m_viewport_3d->has_scene() &&
            m_viewport_3d->scene().filepath == path.toStdString()) {
            m_scene_struct_dirty.remove(path);
            bool applied = false;
            try {
                std::vector<std::string> extra_roots;
                const std::string pdir = ruby::core::ProjectContext::instance().project_dir();
                if (!pdir.empty()) extra_roots.push_back(pdir);
                const av::SceneData from_disk = av::scene_load(path.toStdString(), extra_roots);
                applied = !from_disk.objects.empty() &&
                          m_viewport_3d->apply_scene_data(from_disk, path.toStdString());
            } catch (...) {
                applied = false;
            }
            if (!applied) {
                // evict() clears the scene flags, so preserve the camera explicitly.
                const auto cam = m_viewport_3d->camera_state();
                m_viewport_3d->evict_scene_cache(path.toStdString());
                m_viewport_3d->set_camera_state(cam);
                m_viewport_3d->load_scene(path.toStdString());
                m_viewport_3d->set_camera_state(cam);
            }
        }
        if (is_scene) m_scene_text_synced.remove(path);
        if (m_scene_sync_timer) m_scene_sync_timer->stop();
        m_scene_sync_pending_path.clear();
        commit_pending_scene_undo();
        // Off-main-thread git checkpoint + history refresh (see
        // save_scene_doc_structured — the libgit2 work froze the UI on save).
        {
            const QString rel = path;
            const QString msg = "Save checkpoint: " + QFileInfo(path).fileName();
            RubyMainWindow* win = this;
            std::thread([win, rel, msg]() {
                ruby::git::RubyGit::commit_file(rel, msg);
                QMetaObject::invokeMethod(win, [win]() {
                    if (win->m_history) win->m_history->refresh();
                }, Qt::QueuedConnection);
            }).detach();
        }

        const QString push_path = path;
        const QString push_name = QFileInfo(path).fileName();
        if (can_push) {
            set_status_indication("Saved file and pushing: " + push_name, "#f59e0b", 5000);
            RubyMainWindow* win = this;
            std::thread([win, push_path, push_name]() {
                bool pushed = ProjectManager::instance().push_resource(push_path);
                QMetaObject::invokeMethod(win, [win, push_name, pushed]() {
                    if (pushed) win->set_status_indication("Saved file and pushed: " + push_name, "#4ade80", 5000);
                    else win->set_status_indication("Saved file (push failed): " + push_name, "#fbbf24", 5000);
                }, Qt::QueuedConnection);
            }).detach();
        } else {
            set_status_indication("Saved file: " + push_name, "#38bdf8", 4000);
        }
        if (m_asset_browser) {
            m_asset_browser->refresh_now();
        }
    } else {
        const QString err = m_script_ide->last_save_error();
        set_status_indication(
            "Save failed — file left untouched: " +
            (err.isEmpty() ? QStringLiteral("could not write ") + target : err),
            "#f87171", 5000);
    }
}

// True when the scene's FileRift text has genuine user-typed changes that are
// not the artifact of our structured→text regeneration.
bool RubyMainWindow::scene_has_user_text_edits(const QString& path) const {
    // (b) explicitly recorded when the user typed and then left the IDE tab
    // (snapshot_active_script) — the only signal that survives tab switches.
    if (m_user_text_paths.contains(path)) return true;
    // While the IDE SHOWS the scene (mode tab active), the reliable
    // discriminator is TEXT: the IDE's own virtual streaming touches the
    // document-modified flag but shows exactly the cached buffer, whereas
    // genuine typing changes it. When the IDE tab is hidden the editor is not
    // being edited, so the live-text comparison must not run against a stale
    // (pre-sync) document.
    if (!m_mode_tabs || m_mode_tabs->currentIndex() != 1) return false;
    if (m_script_ide->current_file_path() != path) return false;
    if (!m_script_buffers.contains(path)) return false;
    const QString buf = m_script_buffers.value(path);
    return !buf.isEmpty() && m_script_ide->full_text() != buf;
}

// Re-encode a scene's unsaved FileRift markup in memory and show the result in
// the 3D viewport WITHOUT writing the file: text edits become visible in the
// visual editor while the disk copy stays untouched. Structure-preserving edits
// swap in place (instant); structural changes take the async in-memory load.
// Returns true when the viewport now reflects the text edits (or none exist).
bool RubyMainWindow::apply_unsaved_scene_text_to_viewport(const QString& path) {
    if (!m_viewport_3d) return false;
    if (!m_script_buffers.contains(path)) return false;
    if (!scene_has_user_text_edits(path)) return true;   // nothing new to show

    QString markup = m_script_buffers.value(path);
    const QString prefix = "## FileRift decoded Swordigo file type: scene";
    // Strip every leading banner line (legacy buffers may carry a double one).
    for (;;) {
        if (!markup.startsWith(prefix)) break;
        const int nl = markup.indexOf('\n');
        if (nl < 0) { markup.clear(); break; }
        markup = markup.mid(nl + 1).trimmed();
    }
    std::string binary;
    try {
        binary = ::filerift::recode_markup(markup.toStdString(), "scene");
        if (binary.empty()) return false;   // never preview an empty re-encode
        const std::string roundtrip = ::filerift::decode_protobuf(binary, "scene");
        if (roundtrip.empty()) return false;
    } catch (...) {
        return false;
    }

    // Structure-preserving path: parse in memory and swap in place.
    {
        std::vector<std::string> extra_roots;
        const std::string pdir = ruby::core::ProjectContext::instance().project_dir();
        if (!pdir.empty()) extra_roots.push_back(pdir);
        const std::string tmp = path.toStdString() + ".ruby-inmem.tmp";
        {
            std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
            if (out) out.write(binary.data(), static_cast<std::streamsize>(binary.size()));
        }
        av::SceneData sd;
        try {
            sd = av::scene_load(tmp, extra_roots);
        } catch (...) {
            sd = av::SceneData{};
        }
        std::error_code ec;
        fs::remove(tmp, ec);
        if (!sd.objects.empty() && m_viewport_3d->apply_scene_data(sd, path.toStdString())) {
            ruby::core::ProjectContext::instance().set_status(
                "Scene text edits applied to the 3D viewport (not saved yet).");
            return true;
        }
    }

    // Structural change or viewport showing another scene: async-load the
    // re-encoded bytes — the file on disk is still untouched.
    m_viewport_3d->load_scene_async(path.toStdString(), &binary);
    ruby::core::ProjectContext::instance().set_status(
        "Scene text edits re-encoded for the 3D viewport (not saved yet).");
    return true;
}

// Tools → Ground Mesh Studio "Add to Scene…": paste a boulder-generated
// ground-mesh object (GroundPolygon + GroundMesh + Generator + CollisionShape
// + TextureMappings) into the open scene's RAM. Nothing touches disk until the
// user saves — the structured scene is the source of truth, exactly like gizmo
// edits.
void RubyMainWindow::on_ground_mesh_add_to_scene(const QString& identifier,
                                                 const QByteArray& scene_bytes,
                                                 double pos_x, double pos_y,
                                                 double depth) {
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) {
        ruby::core::ProjectContext::instance().set_status(
            "Open a .scene in the 3D viewport first, then add the ground mesh.");
        return;
    }
    const int idx = m_active_doc;
    if (idx < 0 || idx >= m_docs.size() || m_docs[idx].kind != "scene") {
        ruby::core::ProjectContext::instance().set_status(
            "Activate a scene document before adding a ground mesh.");
        return;
    }
    const QString path = m_docs[idx].path;
    if (m_viewport_3d->scene().filepath != path.toStdString()) {
        ruby::core::ProjectContext::instance().set_status(
            "The 3D viewport is showing another scene — open " + path + " first.");
        return;
    }
    if (scene_has_user_text_edits(path)) {
        ruby::core::ProjectContext::instance().set_status(
            "Scene has unsaved FileRift text edits — save the text (Ctrl+S) first.");
        return;
    }

    // Decode the boulder-generated object (Scene field 1 = a single Object).
    av::SceneObject obj;
    {
        const std::string tmp = path.toStdString() + ".ruby-gm-inmem.tmp";
        {
            std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
            if (out) out.write(scene_bytes.constData(), scene_bytes.size());
        }
        av::SceneData sd;
        try { sd = av::scene_load(tmp); } catch (...) { sd = av::SceneData{}; }
        std::error_code ec;
        fs::remove(tmp, ec);
        if (sd.objects.empty()) {
            ruby::core::ProjectContext::instance().set_status(
                "Ground mesh object could not be decoded — generator output invalid.");
            return;
        }
        obj = std::move(sd.objects.front());
    }

    // Keep the user's identifier, deduped against the live scene.
    QString name = identifier;
    if (name.isEmpty()) name = "ground_mesh";
    bool taken = false;
    for (const auto& o : m_viewport_3d->scene().objects)
        if (o.name == name.toStdString()) { taken = true; break; }
    int suffix = 1;
    while (taken) {
        const QString cand = QString("%1_%2").arg(name).arg(suffix++);
        taken = false;
        for (const auto& o : m_viewport_3d->scene().objects)
            if (o.name == cand.toStdString()) { taken = true; break; }
        if (!taken) name = cand;
    }
    obj.name = name.toStdString();

    // Spawns in the z = 0 on the place scene camera is actually focused on
    const auto cam = m_viewport_3d->camera_state();
    obj.pos_x = cam.target[0];
    obj.pos_y = cam.target[1];
    obj.pos_z = 0.0f;

    // Append to the open scene's RAM and GPU without touching disk
    int new_idx = m_viewport_3d->add_ground_mesh_object(std::move(obj));
    if (new_idx >= 0) {
        m_scene_struct_dirty.insert(path);
        sync_scene_text_buffer(path, /*from_disk=*/false);
        refresh_tab_labels();
        if (m_scene_hierarchy) {
            m_scene_hierarchy->set_scene(m_viewport_3d->scene());
            m_scene_hierarchy->select_object(new_idx);
        }
        // Auto-switch to 3D Viewport tab so the user immediately sees it selected and can transform it
        m_mode_tabs->setCurrentIndex(0);
        ruby::core::ProjectContext::instance().set_status(
            "Ground mesh '" + name + "' spawned at camera focus (" +
            QString::number(cam.target[0], 'f', 1) + ", " +
            QString::number(cam.target[1], 'f', 1) + ", 0.0) in open scene.");
    }
}

// Gizmo drag committed: the in-RAM structured scene changed. Mark the doc
// dirty and regenerate the FileRift text so both editing surfaces agree.
void RubyMainWindow::on_viewport_scene_edited() {
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) return;
    const int idx = m_active_doc;
    if (idx < 0 || idx >= m_docs.size() || m_docs[idx].kind != "scene") return;
    const QString path = m_docs[idx].path;

    // Guard: never fold structured edits over unsaved FileRift text the user
    // typed before this move — the structured scene may predate that text.
    if (scene_has_user_text_edits(path)) {
        ruby::core::ProjectContext::instance().set_status(
            "Scene has unsaved FileRift text edits — save the text (Ctrl+S) first, "
            "then redo this transform.");
        return;
    }

    // Mark dirty IMMEDIATELY (the save path keys off this) but coalesce the
    // expensive resync — scene re-encode + FileRift decode + editor reload +
    // hierarchy rebuild — into one pass ~250 ms after the last change. This is
    // what made gizmo drags and inspector spinbox typing freeze the UI for
    // seconds per event.
    m_scene_struct_dirty.insert(path);
    m_scene_sync_pending_path = path;
    if (m_scene_sync_timer) m_scene_sync_timer->start();
}

void RubyMainWindow::commit_pending_scene_undo() {
    if (!m_scene_sync_undo_armed) return;
    m_scene_sync_undo_armed = false;
    const QString armed_path = m_scene_sync_undo_path;
    m_scene_sync_undo_path.clear();
    if (!m_viewport_3d || !m_viewport_3d->has_scene() ||
        m_viewport_3d->scene().filepath != armed_path.toStdString()) {
        // The user switched documents mid-burst — drop the entry rather than
        // push an old scene's snapshot onto another scene's undo stack.
        m_scene_sync_undo_before.clear();
        return;
    }
    m_viewport_3d->push_scene_snapshot_undo(std::move(m_scene_sync_undo_before),
                                            QStringLiteral("Edit Transform"));
    m_scene_sync_undo_before.clear();
}

void RubyMainWindow::flush_pending_scene_sync() {
    if (m_scene_sync_timer) m_scene_sync_timer->stop();
    const QString path = m_scene_sync_pending_path;
    m_scene_sync_pending_path.clear();

    // A spinbox burst's single undo entry lands when the burst settles (the
    // "before" snapshot was captured at burst start).
    commit_pending_scene_undo();

    if (path.isEmpty() || !m_viewport_3d || !m_viewport_3d->has_scene()) return;
    // Never clobber text the user typed while the burst was settling.
    if (scene_has_user_text_edits(path)) return;
    if (m_viewport_3d->scene().filepath != path.toStdString()) return;

    sync_scene_text_buffer(path, /*from_disk=*/false);   // RAM scene → text view
    refresh_tab_labels();

    if (m_scene_hierarchy) {
        m_scene_hierarchy->set_scene(m_viewport_3d->scene());
        const int comp_idx = (m_inspector ? m_inspector->inspected_component_index() : -1);
        if (comp_idx >= 0) {
            m_scene_hierarchy->select_component(m_viewport_3d->selected_object(), comp_idx);
        } else {
            m_scene_hierarchy->select_object(m_viewport_3d->selected_object());
        }
    }
    // Selection-only: a transform edit cannot change the template catalog, and
    // the full filesystem template scan (~1.3-2.6 s on big asset trees) used to
    // run here on EVERY drag burst — the drag-end freeze.
    refresh_scene_templates(false);
}

bool RubyMainWindow::route_undo_shortcut(QKeyEvent* event) {
    // The Script IDE (FileRift text) keeps its own Qt text undo/redo — never
    // steal Ctrl+Z while the user is typing markup.
    QWidget* focus = QApplication::focusWidget();
    if (focus && m_script_ide &&
        (focus == m_script_ide || m_script_ide->isAncestorOf(focus)))
        return false;
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) return false;

    const bool redo = (event->key() == Qt::Key_Y) ||
                      (event->key() == Qt::Key_Z &&
                       event->modifiers().testFlag(Qt::ShiftModifier));
    // A spinbox burst may still be un-committed on the debounce timer: push its
    // coalesced undo entry now so the very first Ctrl+Z undoes the last edit
    // instead of doing nothing (or stepping through intermediate digits).
    if (!redo && m_scene_sync_timer && m_scene_sync_timer->isActive() &&
        m_scene_sync_undo_armed) {
        m_scene_sync_timer->stop();
        flush_pending_scene_sync();
    }
    if (redo) {
        if (m_viewport_3d->undo_stack()->canRedo()) {
            m_viewport_3d->redo();
            const int sel = m_viewport_3d->selected_object();
            const int comp_idx = (m_inspector ? m_inspector->inspected_component_index() : -1);
            if (comp_idx >= 0 && sel >= 0 && sel < static_cast<int>(m_viewport_3d->scene().objects.size()) &&
                comp_idx < static_cast<int>(m_viewport_3d->scene().objects[sel].components.size())) {
                if (m_scene_hierarchy) m_scene_hierarchy->select_component(sel, comp_idx);
                if (m_inspector) m_inspector->inspect_component(m_viewport_3d->scene(), sel, comp_idx);
            } else {
                if (m_scene_hierarchy) m_scene_hierarchy->select_object(sel);
                if (m_inspector && sel >= 0 && sel < static_cast<int>(m_viewport_3d->scene().objects.size())) {
                    m_inspector->inspect_scene_object(m_viewport_3d->scene(), sel);
                }
            }
            ruby::core::ProjectContext::instance().set_status("Redo", 2000);
        } else {
            ruby::core::ProjectContext::instance().set_status("Nothing to redo", 1500);
        }
    } else {
        if (m_viewport_3d->undo_stack()->canUndo()) {
            m_viewport_3d->undo();
            const int sel = m_viewport_3d->selected_object();
            const int comp_idx = (m_inspector ? m_inspector->inspected_component_index() : -1);
            if (comp_idx >= 0 && sel >= 0 && sel < static_cast<int>(m_viewport_3d->scene().objects.size()) &&
                comp_idx < static_cast<int>(m_viewport_3d->scene().objects[sel].components.size())) {
                if (m_scene_hierarchy) m_scene_hierarchy->select_component(sel, comp_idx);
                if (m_inspector) m_inspector->inspect_component(m_viewport_3d->scene(), sel, comp_idx);
            } else {
                if (m_scene_hierarchy) m_scene_hierarchy->select_object(sel);
                if (m_inspector && sel >= 0 && sel < static_cast<int>(m_viewport_3d->scene().objects.size())) {
                    m_inspector->inspect_scene_object(m_viewport_3d->scene(), sel);
                }
            }
            ruby::core::ProjectContext::instance().set_status("Undo", 2000);
        } else {
            ruby::core::ProjectContext::instance().set_status("Nothing to undo", 1500);
        }
    }
    event->accept();
    return true;
}

// ── Inspector ↔ 3D viewport sync bridge ─────────────────────────────────────
// Refreshes the inspector panel for the currently-selected object whenever the
// viewport scene is mutated externally (undo/redo, component field changes,
// visibility toggles, template mutations, ground-mesh edits).
void RubyMainWindow::sync_inspector_from_viewport() {
    if (m_is_mutating_scene_from_inspector) return;
    if (!m_viewport_3d || !m_viewport_3d->has_scene() || m_viewport_3d->is_destructing() || !m_inspector) return;
    const int sel = m_viewport_3d->selected_object();
    if (sel >= 0 && sel < static_cast<int>(m_viewport_3d->scene().objects.size())) {
        const int comp_idx = m_inspector->inspected_component_index();
        const auto& obj = m_viewport_3d->scene().objects[sel];
        int num_comps = static_cast<int>(obj.components.size());
        if (num_comps == 0) num_comps = static_cast<int>(obj.resolved_components.size());
        if (comp_idx >= 0 && comp_idx < num_comps) {
            m_inspector->inspect_component(m_viewport_3d->scene(), sel, comp_idx);
        } else {
            m_inspector->inspect_scene_object(m_viewport_3d->scene(), sel);
        }
    } else {
        m_inspector->clear_inspection();
    }
}

// ── Template palette + template hierarchy (master TODO 2.3 / 2.4) ───────────

void RubyMainWindow::refresh_scene_templates(bool rescan) {
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) return;
    const av::SceneData& scene = m_viewport_3d->scene();

    // Memoization key: the template SOURCE set is determined by the scene's
    // identity, its library list and its object count. Gizmo commits, saves
    // (in-place applies) and selection changes alter none of these — the full
    // filesystem walk + .scl decode (~1.3-2.6 s with 48 imported-library roots
    // over one big assets tree) only runs when that key actually changes.
    std::string key = scene.filepath;
    for (const auto& lib : scene.imported_library_paths) key += "\x01" + lib;

    if (rescan && key != m_template_scan_key) {
        // Roots: project dir + scene dir + imported library dirs + the usual
        // home asset dirs (mirrors load_scene/current_scene_roots so the
        // palette sees exactly what the scene can resolve).
        QStringList roots;
        const std::string project_dir = ruby::core::ProjectContext::instance().project_dir();
        if (!project_dir.empty()) roots << QString::fromStdString(project_dir);
        const QString scene_path = QString::fromStdString(scene.filepath);
        if (!scene_path.isEmpty()) {
            roots << QFileInfo(scene_path).absolutePath();
            roots << QFileInfo(scene_path).absolutePath() + "/resources";
        }
        for (const auto& lib : scene.imported_library_paths) {
            if (lib.empty()) continue;
            roots << QString::fromStdString(fs::path(lib).parent_path().string());
        }
        const QString home = QDir::homePath();
        roots << home + "/resources"
              << home + "/SwordigoDesktop/assets"
              << home + "/SwordigoDesktop/resources"
              << home + "/SwordigoRefresh/assets/resources"
              << home + "/.local/share/swordigo-desktop/assets";

        std::vector<std::string> root_list;
        root_list.reserve(static_cast<size_t>(roots.size()));
        for (const QString& q : roots) root_list.push_back(q.toStdString());

        // Scan ONCE; feed both the palette and the shared catalog (the old
        // code scanned twice — once inside the palette, once here).
        m_template_scan_entries = av::scan_template_sources(root_list, scene);
        if (m_template_palette) m_template_palette->set_entries(m_template_scan_entries);

        // Shared catalog for the inspector: every template from the scene's
        // libraries + every .scl template the scan found on disk.
        m_template_catalog.clear();
        auto absorb = [this](const std::string& bytes) {
            for (auto& e : av::scl_load_templates(bytes)) {
                bool known = false;
                for (const auto& have : m_template_catalog)
                    if (have.name == e.name) { known = true; break; }
                if (!known) m_template_catalog.push_back(std::move(e));
            }
        };
        for (const auto& lib : scene.object_libraries) absorb(lib);
        for (const auto& lib : scene.external_libraries) absorb(lib);
        for (const auto& src : m_template_scan_entries) {
            if (src.kind != av::TemplateSourceEntry::Template || src.source_path.empty())
                continue;
            std::ifstream in(src.source_path, std::ios::binary);
            if (!in) continue;
            std::string bytes((std::istreambuf_iterator<char>(in)),
                              std::istreambuf_iterator<char>());
            absorb(bytes);
        }
        m_template_scan_key = key;
    }

    if (m_template_inspector) {
        m_template_inspector->set_scene(scene,
                                        m_viewport_3d->selected_object(),
                                        m_template_catalog);
    }
}

void RubyMainWindow::on_template_add_requested(const QString& template_name,
                                               const QString& scl_path) {
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) return;
    // If the template comes from a .scl the scene does not import, carry its
    // components so the object still renders (kept linked by name — the game
    // reads it as a template override).
    const av::SceneObject* tpl = nullptr;
    av::SceneObject carried;
    float scaling = 1.0f;
    if (!scl_path.isEmpty()) {
        std::ifstream in(scl_path.toStdString(), std::ios::binary);
        if (in) {
            std::string bytes((std::istreambuf_iterator<char>(in)),
                              std::istreambuf_iterator<char>());
            for (const auto& e : av::scl_load_templates(bytes)) {
                if (e.name == template_name.toStdString()) {
                    carried = e.object;
                    scaling = e.scaling;
                    tpl = &carried;
                    break;
                }
            }
        }
    }
    const int idx = m_viewport_3d->add_template_object(template_name, tpl, scaling);
    if (idx >= 0) {
        refresh_scene_templates();
        ruby::core::ProjectContext::instance().set_selected_object(idx);
    }
}

void RubyMainWindow::on_model_add_requested(const QString& pod_path,
                                            const QString& display_name) {
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) return;
    const int idx = m_viewport_3d->add_model_object(pod_path, display_name);
    if (idx >= 0) {
        refresh_scene_templates();
        ruby::core::ProjectContext::instance().set_selected_object(idx);
    }
}

void RubyMainWindow::on_template_changed(int object_index, const QString& template_name) {
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) return;
    if (object_index < 0 ||
        object_index >= static_cast<int>(m_viewport_3d->scene().objects.size()))
        return;
    if (m_viewport_3d->scene().objects[object_index].template_name ==
        template_name.toStdString())
        return;   // no-op (combo re-armed with the same value)
    m_viewport_3d->set_scene_object_template(object_index, template_name);
    refresh_scene_templates();
}

void RubyMainWindow::on_template_materialize(int object_index) {
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) return;
    m_viewport_3d->materialize_scene_object_template(object_index);
    refresh_scene_templates();
}

void RubyMainWindow::on_template_reset(int object_index) {
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) return;
    m_viewport_3d->reset_scene_object_to_template(object_index);
    refresh_scene_templates();
}

void RubyMainWindow::on_template_override(int object_index, const QString& class_name) {
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) return;
    m_viewport_3d->override_inherited_component(object_index, class_name);
    refresh_scene_templates();
}

// Re-decode the scene into FileRift markup. from_disk=false encodes the
// viewport's structured RAM (live gizmo edits); true re-decodes the file bytes
// that were just written (post-save sync).
void RubyMainWindow::sync_scene_text_buffer(const QString& path, bool from_disk) {
    // Perf charter rule 1: decoding a whole scene to FileRift markup takes
    // ~600 ms for a multi-MB scene — it must never run on the UI thread. The
    // encode+decode (plus the disk read for from_disk) runs on a worker; the
    // result is posted back and applied only while it is still the newest sync.
    if (!m_viewport_3d) return;
    const uint64_t seq = ++m_scene_text_sync_seq;

    auto build_content = [](const std::string& binary) -> QString {
        const QString cache_dir = ProjectManager::instance().studio_cache_dir();
        QString cache_file;
        if (!cache_dir.isEmpty() && binary.size() > 0) {
            const QByteArray hash = QCryptographicHash::hash(
                QByteArray::fromRawData(binary.data(), static_cast<int>(binary.size())),
                QCryptographicHash::Sha256).toHex();
            cache_file = cache_dir + "filerift/" + QString::fromLatin1(hash) + ".txt";
            QFile cf(cache_file);
            if (cf.open(QIODevice::ReadOnly | QIODevice::Text)) {
                return QString::fromUtf8(cf.readAll());
            }
        }

        const std::string markup = ::filerift::decode_protobuf(binary, "scene");
        QString content = QString::fromUtf8(markup.c_str(),
                                            static_cast<qsizetype>(markup.size()));
        if (!content.startsWith(QLatin1String("## FileRift decoded"))) {
            content = QStringLiteral("## FileRift decoded Swordigo file type: scene\n\n")
                      + content;
        }

        if (!cache_file.isEmpty()) {
            QDir().mkpath(cache_dir + "filerift/");
            QFile cf(cache_file);
            if (cf.open(QIODevice::WriteOnly | QIODevice::Text)) {
                cf.write(content.toUtf8());
            }
        }
        return content;
    };

    if (from_disk) {
        // Worker reads the fresh file + decodes; the disk read of a 25 MB
        // scene alone was ~0.5 s of UI freeze.
        std::thread([this, path, seq, build_content]() {
            try {
                std::string binary;
                QFile f(path);
                if (f.open(QIODevice::ReadOnly)) {
                    const QByteArray b = f.readAll();
                    binary.assign(b.constData(), static_cast<size_t>(b.size()));
                }
                if (binary.empty()) return;
                const QString content = build_content(binary);
                QMetaObject::invokeMethod(this, [this, seq, path, content]() {
                    apply_scene_text_sync_result(seq, path, content, /*from_disk=*/true);
                }, Qt::QueuedConnection);
            } catch (...) {
                ruby::core::ProjectContext::instance().set_status(
                    "Scene text sync skipped (FileRift decode failed).");
            }
        }).detach();
        return;
    }

    // Edit sync: serialize the RAM scene on a worker from a snapshot copy (the
    // live scene keeps mutating on the UI thread during drags). The dirty
    // markers are set NOW so the tab dot appears instantly; the worker only
    // refreshes the buffer text (~0.6 s later).
    if (!m_viewport_3d->has_scene()) return;
    if (m_viewport_3d->scene().filepath != path.toStdString()) return;
    m_dirty_scripts.insert(path);
    m_scene_text_synced.insert(path);
    av::SceneData copy = m_viewport_3d->scene();
    std::thread([this, path, seq, copy = std::move(copy), build_content]() mutable {
        try {
            const std::string binary = av::scene_serialize(copy);
            if (binary.empty()) return;
            const QString content = build_content(binary);
            QMetaObject::invokeMethod(this, [this, seq, path, content]() {
                apply_scene_text_sync_result(seq, path, content, /*from_disk=*/false);
            }, Qt::QueuedConnection);
        } catch (...) {
            ruby::core::ProjectContext::instance().set_status(
                "Scene text sync skipped (FileRift decode failed).");
        }
    }).detach();
}

void RubyMainWindow::apply_scene_text_sync_result(uint64_t seq, const QString& path,
                                                  const QString& content, bool from_disk) {
    // Stale result (a newer sync, a save, or the doc closing superseded it).
    if (seq != m_scene_text_sync_seq) return;
    if (find_document(path) < 0) return;   // doc was closed mid-decode
    if (!from_disk) {
        // The user typed (or the doc was saved) while the decode was running —
        // never clobber live text with a stale RAM-snapshot sync.
        if (scene_has_user_text_edits(path)) return;
    }

    m_script_buffers[path] = content;
    // Only touch the live QPlainTextEdit when the Script IDE actually SHOWS
    // this doc (mode tab active). When the editor is hidden the cached buffer
    // is authoritative — reloading the whole document on a hidden tab was a
    // full re-layout + re-highlight per edit.
    const bool ide_visible = m_mode_tabs && m_mode_tabs->currentIndex() == 1 &&
                             m_script_ide->current_file_path() == path;
    if (!from_disk) {
        m_dirty_scripts.insert(path);       // RAM differs from disk until save
        m_scene_text_synced.insert(path);   // this dirty is our own artifact
        if (ide_visible) {
            // CRITICAL: the IDE must actually SHOW the synced text. If the
            // cached buffer is updated but the visible QPlainTextEdit keeps
            // the pre-edit markup, the next save's scene_has_user_text_edits()
            // compares full_text() (stale) against the buffer (fresh) and
            // misreads our own sync artifact as user typing — routing the
            // save through the stale text writer, which reverts the gizmo /
            // mesh edit (the classic "Ctrl+S undid my change" bug).
            ++m_loading_doc;
            m_script_ide->load_buffer(content, path, QStringLiteral("scene"));
            if (m_loading_doc > 0) --m_loading_doc;
            m_script_ide->document()->setModified(true);
        }
    } else {
        m_dirty_scripts.remove(path);
        m_scene_text_synced.remove(path);
        if (m_script_ide && m_script_ide->current_file_path() == path) {
            ++m_loading_doc;
            m_script_ide->load_buffer(content, path, QStringLiteral("scene"));
            if (m_loading_doc > 0) --m_loading_doc;
            m_script_ide->document()->setModified(false);
        }
    }
    // Viewport structured edits arrive here as rewritten markup.
    invalidate_graph_view();
    refresh_tab_labels();
}

// Structured save: serialize the viewport RAM scene straight to binary via the
// structured writer (av::scene_save), then refresh every view from the new file.
void RubyMainWindow::save_scene_doc_structured(int index) {
    if (index < 0 || index >= m_docs.size()) return;

    const QString path = m_docs[index].path;
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) {
        set_status_indication("Scene has no 3D viewport state to save.", "#f87171", 4000);
        return;
    }
    const QString clean_saved_path = QDir::cleanPath(QString::fromStdString(m_viewport_3d->scene().filepath));
    const QString clean_doc_path = QDir::cleanPath(path);
    if (!clean_saved_path.isEmpty() && clean_saved_path != clean_doc_path) {
        // The viewport is showing another scene — load the target first.
        m_viewport_3d->evict_scene_cache(path.toStdString());
        if (!m_viewport_3d->load_scene(path.toStdString())) {
            set_status_indication("Could not reload " + path, "#f87171", 4000);
            return;
        }
    } else if (clean_saved_path.isEmpty()) {
        m_viewport_3d->update_scene_filepath(path.toStdString());
    }
    // A pending debounced sync would re-mark the doc dirty AFTER this save
    // (and re-decode the RAM scene). Commit the coalesced undo entry now, and
    // let the save's own from-disk sync below be the final buffer refresh.
    if (m_scene_sync_timer) m_scene_sync_timer->stop();
    m_scene_sync_pending_path.clear();
    commit_pending_scene_undo();

    const av::SceneData scene = m_viewport_3d->scene();   // copy for the writer
    std::string error;
    if (!av::scene_save(path.toStdString(), scene, &error)) {
        set_status_indication("Scene save failed: " + QString::fromStdString(error), "#f87171", 5000);
        return;
    }
    // The RAM scene IS the state that was just saved byte-verbatim via av::scene_save.
    // Register the saved state with the viewport and clear parse caches without
    // destroying GPU resources, cameras, or reloading from disk.
    m_viewport_3d->mark_scene_saved(path.toStdString());
    m_user_text_paths.remove(path);
    m_scene_struct_dirty.remove(path);

    // Fast binary rollback backup in .studio/cache/backups/
    const QString cache_dir = ProjectManager::instance().studio_cache_dir();
    if (!cache_dir.isEmpty()) {
        const QString backup_dir = cache_dir + "backups/";
        QDir().mkpath(backup_dir);
        QFile bf(backup_dir + QFileInfo(path).fileName() + ".bak");
        if (bf.open(QIODevice::WriteOnly)) {
            const std::string s_data = av::scene_serialize(scene);
            bf.write(s_data.data(), static_cast<qint64>(s_data.size()));
        }
    }
    // Clear the dirty markers NOW (the tab dot must not linger for the ~0.6 s
    // the async from-disk text sync takes); the worker only refreshes the
    // buffer content afterwards.
    m_dirty_scripts.remove(path);
    m_scene_text_synced.remove(path);
    sync_scene_text_buffer(path, /*from_disk=*/true);   // async buffer refresh
    refresh_tab_labels();
    // Git checkpoint + history refresh run OFF the main thread (libgit2 tree
    // write + revwalk froze the UI for seconds on every save). The history
    // refresh is posted back after the commit finishes.
    {
        const QString rel = path;
        const QString msg = "Save checkpoint: " + QFileInfo(path).fileName();
        RubyMainWindow* win = this;
        std::thread([win, rel, msg]() {
            ruby::git::RubyGit::commit_file(rel, msg);
            QMetaObject::invokeMethod(win, [win]() {
                if (win->m_history) win->m_history->refresh();
            }, Qt::QueuedConnection);
        }).detach();
    }

    const QString push_path = path;
    const QString push_name = QFileInfo(path).fileName();
    const bool can_push = AdbManager::instance().is_device_connected() &&
                          ProjectManager::instance().has_project();
    if (can_push) {
        set_status_indication("Saved file and pushing: " + push_name, "#f59e0b", 5000);
        RubyMainWindow* win = this;
        std::thread([win, push_path, push_name]() {
            bool pushed = ProjectManager::instance().push_resource(push_path);
            QMetaObject::invokeMethod(win, [win, push_name, pushed]() {
                if (pushed) {
                    win->set_status_indication("Saved file and pushed: " + push_name, "#4ade80", 5000);
                } else {
                    win->set_status_indication("Saved file (push failed): " + push_name, "#fbbf24", 5000);
                }
            }, Qt::QueuedConnection);
        }).detach();
    } else {
        set_status_indication("Saved file: " + push_name, "#38bdf8", 4000);
    }
    if (m_console) {
        m_console->append_line("Saved (3D scene): " + path);
    }
    if (m_asset_browser) {
        m_asset_browser->refresh_now();
    }
}

void RubyMainWindow::onNewFile(const QString& target_dir) {
    QString dir = target_dir;
    if (dir.isEmpty() && m_asset_browser) {
        dir = m_asset_browser->current_selected_folder();
    }
    ruby::editor::NewFileDialog dlg(this, dir);
    if (dlg.exec() == QDialog::Accepted) {
        QString path = dlg.created_file_path();
        if (!path.isEmpty()) {
            open_document(path);
        }
    }
}

void RubyMainWindow::onFileSelectedInBrowser(const QString& file_path) {
    open_document(file_path);
}

// ── IDE-style multi-document layer ─────────────────────────────────────────
QString RubyMainWindow::kind_of_file(const QString& path) const {
    const QString ext = QFileInfo(path).suffix().toLower();
    if (ext == "scmap") return "scmap";
    if (ext == "gdata" || ext == "gamedata") return "gamedata";
    if (ext == "pod" || ext == "glb" || ext == "gltf" || ext == "obj" || ext == "fbx") return "model";
    // QImage decodes all of these natively (no extra plugins required); .pvr/
    // .tex go through the platform PVR/ETC1/ETC2/ASTC decoder.
    if (ext == "pvr" || ext == "tex" || ext == "png" || ext == "jpg" || ext == "jpeg" ||
        ext == "bmp" || ext == "gif" || ext == "webp") return "texture";
    if (ext == "scene" || ext == "scn") return "scene";
    if (ext == "wav" || ext == "wave" || ext == "mp3" || ext == "ogg" || ext == "oga") return "audio";
    return "script";
}

int RubyMainWindow::find_document(const QString& path) const {
    const QString clean = QDir::cleanPath(path);
    for (int i = 0; i < m_docs.size(); ++i) {
        if (QDir::cleanPath(m_docs[i].path) == clean) return i;
    }
    return -1;
}

bool RubyMainWindow::check_and_handle_filename_collision(const QString& clean_path) {
    const QString new_filename = QFileInfo(clean_path).fileName();
    int collided_idx = -1;
    for (int i = 0; i < m_docs.size(); ++i) {
        if (QFileInfo(m_docs[i].path).fileName().compare(new_filename, Qt::CaseInsensitive) == 0 &&
            QDir::cleanPath(m_docs[i].path) != clean_path) {
            collided_idx = i;
            break;
        }
    }

    if (collided_idx < 0) return true; // No collision

    const QString old_path = m_docs[collided_idx].path;
    const auto choice = QMessageBox::warning(
        this,
        "File Name Collision",
        QString("A file with the same name is already open:\n\n"
                "  Currently Open: %1\n"
                "  New File:       %2\n\n"
                "To prevent state conflicts and memory corruption, the existing file must be closed before opening the new one.\n\n"
                "Do you want to save & close the old file and open the new one?")
            .arg(old_path, clean_path),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::Yes);

    if (choice != QMessageBox::Yes) {
        return false; // Cancel opening new file
    }

    // Fully close old document (handles save prompt if dirty, evicts viewport cache, purges RAM buffers)
    close_document(collided_idx);
    return true;
}

void RubyMainWindow::open_external_file(const QString& raw_path) {
    if (raw_path.isEmpty()) return;
    const QString clean = QDir::cleanPath(raw_path);
    const QFileInfo fi(clean);
    if (!fi.exists()) return;

    if (fi.isDir()) {
        onOpenRecentProject(clean);
        return;
    }

    // Determine smart asset root
    QDir dir = fi.absoluteDir();
    QString root = dir.absolutePath();
    if (dir.dirName().compare("resources", Qt::CaseInsensitive) == 0) {
        dir.cdUp();
        root = dir.absolutePath();
    }

    if (!ProjectManager::instance().has_project()) {
        if (QFile::exists(root + "/.studio/project.json") || QFile::exists(root + "/project.json") || QFile::exists(root + "/properties.toml")) {
            ProjectManager::instance().open_project(root);
        }
    }
    if (ruby::core::ProjectContext::instance().project_dir().empty()) {
        ruby::core::ProjectContext::instance().set_project_dir(root.toStdString());
    }

    if (m_asset_browser) {
        m_asset_browser->navigate_to(root, true);
        m_asset_browser->select_and_reveal_file(clean);
    }

    open_document(clean);
}

void RubyMainWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData() && event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    } else {
        QMainWindow::dragEnterEvent(event);
    }
}

void RubyMainWindow::dropEvent(QDropEvent* event) {
    if (event->mimeData() && event->mimeData()->hasUrls()) {
        const QList<QUrl> urls = event->mimeData()->urls();
        for (const QUrl& url : urls) {
            if (url.isLocalFile()) {
                open_external_file(url.toLocalFile());
            }
        }
        event->acceptProposedAction();
    } else {
        QMainWindow::dropEvent(event);
    }
}

void RubyMainWindow::open_document(const QString& raw_path) {
    if (raw_path.isEmpty()) return;
    const QString path = QDir::cleanPath(raw_path);
    const int existing = find_document(path);
    if (existing >= 0) {
        if (m_doc_tabs->currentIndex() != existing) {
            m_doc_tabs->setCurrentIndex(existing);
        } else {
            activate_document(existing);
        }
        return;
    }

    // Check for same-filename collision from a different path
    if (!check_and_handle_filename_collision(path)) {
        return;
    }
    if (m_active_doc >= 0 && m_active_doc < m_docs.size()) {
        m_docs[m_active_doc].active_mode_tab = m_mode_tabs->currentIndex();
        auto cam = m_viewport_3d->camera_state();
        m_docs[m_active_doc].cam_pitch = cam.pitch;
        m_docs[m_active_doc].cam_yaw = cam.yaw;
        m_docs[m_active_doc].cam_dist = cam.dist;
        m_docs[m_active_doc].cam_target[0] = cam.target[0];
        m_docs[m_active_doc].cam_target[1] = cam.target[1];
        m_docs[m_active_doc].cam_target[2] = cam.target[2];
        m_docs[m_active_doc].has_camera_state = true;
    }
    snapshot_active_script();
    RubyDocEntry entry;
    entry.path = path;
    entry.kind = kind_of_file(path);
    const ViewerCaps caps = caps_for(entry.kind);
    entry.active_mode_tab = caps.default_tab;
    const QString fr_type = filerift_type_for_path(path);
    entry.encode_filerift = (entry.kind == "scene" || !fr_type.isEmpty());
    m_docs.append(entry);
    const int index = m_docs.size() - 1;
    m_doc_tabs->addTab(QFileInfo(path).fileName());
    m_doc_tabs->setTabToolTip(index, path);
    m_doc_tabs->setVisible(true);
    m_doc_tabs->setCurrentIndex(index); // fires currentChanged -> activate_document
    refresh_tab_labels();
    if (!m_loading_doc) save_project_session();
}

void RubyMainWindow::snapshot_active_script() {
    if (m_loading_doc) return;
    const QString path = m_script_ide->current_file_path();
    if (path.isEmpty()) return;
    for (auto& doc : m_docs) {
        if (doc.path == path) {
            const QString old_cached = m_script_buffers.value(path);
            const QString current_text = m_script_ide->full_text();
            doc.cursor_position = m_script_ide->textCursor().position();
            if (m_script_ide->document()->isModified()) {
                m_dirty_scripts.insert(path);
                // Record user typing: only genuine text divergence from the pre-edit
                // buffer is recorded so structured edits do not fold over manual typing.
                if (!old_cached.isEmpty() && current_text != old_cached)
                    m_user_text_paths.insert(path);
            }
            m_script_buffers[path] = current_text;
            break;
        }
    }
}

void RubyMainWindow::load_doc_into_ide(int index) {
    if (index < 0 || index >= m_docs.size()) return;
    const RubyDocEntry& doc = m_docs[index];
    const bool is_scene = doc.kind == "scene";

    m_script_ide->set_filerift_encode_on_save(doc.encode_filerift);

    if (m_script_ide->current_file_path() == doc.path) {
        if (is_scene && m_script_buffers.contains(doc.path) &&
            m_script_ide->full_text() != m_script_buffers.value(doc.path)) {
            ++m_loading_doc;
            m_script_ide->load_buffer(m_script_buffers.value(doc.path), doc.path, QStringLiteral("scene"));
            if (m_loading_doc > 0) --m_loading_doc;
        }
        m_script_ide->document()->setModified(m_dirty_scripts.contains(doc.path));
        update_filerift_toggle_ui();
        return;
    }

    ++m_loading_doc;
    if (m_script_buffers.contains(doc.path)) {
        m_script_ide->load_buffer(m_script_buffers.value(doc.path), doc.path,
                                  m_script_types.value(doc.path));
    } else {
        QString schema;
        if (is_scene) {
            schema = "scene";
        } else {
            schema = filerift_type_for_path(doc.path);
        }
        if (m_script_ide->load_file(doc.path, schema)) {
            // Buffer caching happens on documentLoaded (load_file is async);
            // the type map is set now so re-encodes know the schema.
            m_script_types[doc.path] = schema;
            if (!schema.isEmpty())
                ruby::core::ProjectContext::instance().set_status(
                    QString("Decoded %1 via FileRift (%2). Edit then Save to re-encode.")
                        .arg(doc.path, schema));
        } else {
            ruby::core::ProjectContext::instance().set_status("Could not open " + doc.path);
        }
    }
    if (m_loading_doc > 0) --m_loading_doc;
    m_script_ide->document()->setModified(m_dirty_scripts.contains(doc.path));

    if (doc.cursor_position > 0) {
        QTextCursor c = m_script_ide->textCursor();
        const int max_pos = m_script_ide->document()->characterCount() - 1;
        c.setPosition(std::clamp(doc.cursor_position, 0, std::max(0, max_pos)));
        m_script_ide->setTextCursor(c);
        m_script_ide->ensureCursorVisible();
    }
    update_filerift_toggle_ui();
}

RubyMainWindow::ViewerCaps RubyMainWindow::caps_for(const QString& kind) const {
    ViewerCaps caps;
    if (kind == "scmap") {
        caps.default_tab = TabScmap;
    } else if (kind == "gamedata") {
        caps.default_tab = TabGameData;
        caps.ide = true;
    } else if (kind == "model") {
        caps.viewport = true;  caps.default_tab = 0;
    } else if (kind == "scene") {
        caps.viewport = true; caps.ide = true; caps.default_tab = 0;
    } else if (kind == "texture") {
        caps.viewport = true; caps.texture = true; caps.default_tab = 2;
    } else if (kind == "audio") {
        caps.audio = true; caps.default_tab = 4;
    } else if (kind == "script") {
        caps.ide = true; caps.default_tab = 1;
    } else {
        caps.default_tab = -1; // leave the current mode alone
    }
    return caps;
}

QString RubyMainWindow::notice_for(const QString& kind, int mode_tab) const {
    const QString path = m_active_doc >= 0 && m_active_doc < m_docs.size()
        ? m_docs[m_active_doc].path : QString();
    const QString ext = QFileInfo(path).suffix().toLower();
    const QString fr_type = filerift_type_for_path(path);
    if (mode_tab == 0) { // 3D Viewport
        if (kind == "gamedata")
            return "Game Data (.gdata) contains items, spells, and quest tables.\nSwitch to the Game Data tab to edit visually.";
        if (kind == "script" && !fr_type.isEmpty())
            return QString("%1 files are FileRift data/blueprints, not 3D geometry —\n"
                           "switch to the Script IDE to decode and edit them.")
                           .arg(fr_type.toUpper());
        if (kind == "script")
            return "This is a text file — it has no 3D representation.\nSwitch to the Script IDE to edit it.";
        if (kind == "texture")
            return "Textures are viewed in the Texture Viewer (default) or as a poster here in 3D space.\n"
                   "This page shows the texture standing on the grid — orbit with the mouse.";
        return "Nothing to show in 3D for this file.\nSwitch to the Script IDE or Texture Viewer.";
    }
    if (mode_tab == 1) { // Script IDE
        if (kind == "model")
            return "POD/OBJ/GLB models are binary 3D assets —\nview them in the 3D Viewport instead.";
        if (kind == "texture")
            return "Binary image data can't be edited as text.\nUse the Texture Viewer (or the 3D poster view).";
        return "Nothing to show in the editor for this file.";
    }
    if (mode_tab == 5) { // Node Graph
        if (path.isEmpty())
            return "Open a Swordigo scene (.scene) or object library (.scl) to see its\n"
                   "objects, components and cross-references as a node graph.";
        const std::string reason = ruby::graph::graph_unsupported_reason(path.toStdString());
        if (!reason.empty()) return QString::fromStdString(reason);
        return "This document has no objects to graph.\n"
               "A scene with an empty object list draws nothing.";
    }
    if (mode_tab == 4) { // Audio Viewer
        if (kind == "audio")
            return QString();   // the viewer itself handles the file
        if (kind == "scene")
            return "Scene binaries aren't audio — open them in the 3D Viewport.";
        if (kind == "model")
            return "Models aren't audio — view them in the 3D Viewport.";
        if (kind == "texture")
            return "Images aren't audio — use the Texture Viewer.";
        return "This file isn't audio.\nUse the Audio Viewer only for WAV / MP3 / OGG assets.";
    }
    // Texture Viewer
    if (kind == "scene")
        return "Scene binaries are spatial data — open them in the 3D Viewport, or inspect the\n"
               "FileRift markup in the Script IDE.";
    if (kind == "model")
        return "Models contain textures, but view them through the 3D Viewport — or open a .pvr/.png directly.";
    if (kind == "script" && !fr_type.isEmpty())
        return QString("%1 files aren't textures — decode them in the Script IDE.")
                       .arg(fr_type.toUpper());
    if (kind == "audio")
        return "Audio is played in the Audio Viewer tab (default).";
    return "This file isn't an image.\nUse the Texture Viewer only for PVR/TEX/PNG/JPEG assets.";
}

void RubyMainWindow::sync_views() {
    // If no documents are open and NOT in a project, show the animated cyber StudioIdleWidget
    if (m_central_stack) {
        const bool in_project = ProjectManager::instance().has_project();
        m_central_stack->setCurrentIndex((!in_project && m_docs.isEmpty()) ? 0 : 1);
    }

    ViewerCaps caps;
    QString active_kind = "none";
    if (m_active_doc >= 0 && m_active_doc < m_docs.size()) {
        active_kind = m_docs[m_active_doc].kind;
        caps = caps_for(active_kind);
    } else {
        // Empty studio: show every editor.
        caps.viewport = caps.ide = caps.texture = caps.audio = true;
    }

    m_3d_stack->setCurrentIndex(caps.viewport ? StackView : StackNotice);
    m_ide_stack->setCurrentIndex(caps.ide ? StackView : StackNotice);
    m_tex_stack->setCurrentIndex(caps.texture ? StackView : StackNotice);
    m_audio_stack->setCurrentIndex(caps.audio ? StackView : StackNotice);

    // Tab visibility:
    // Tab 2 (Texture Viewer) is hidden for scenes (scenes have no texture viewer)
    // Tab 3 (Scene Tools) is only visible for scene files
    // Tab 4 (Audio Viewer) is only visible for audio files
    const bool is_scene = (active_kind == "scene");
    const QString active_path = (m_active_doc >= 0 && m_active_doc < m_docs.size())
        ? m_docs[m_active_doc].path : QString();
    const bool graphable = !active_path.isEmpty() &&
        ruby::graph::is_graphable_document(active_path.toStdString());
    m_mode_tabs->setTabVisible(2, !is_scene && caps.texture);
    m_mode_tabs->setTabVisible(3, is_scene);
    m_mode_tabs->setTabVisible(4, !is_scene && caps.audio);
    m_mode_tabs->setTabVisible(TabGraph, graphable);

    m_3d_notice->setText(notice_for(active_kind, 0));
    m_ide_notice->setText(notice_for(active_kind, 1));
    m_tex_notice->setText(notice_for(active_kind, 2));
    m_audio_notice->setText(notice_for(active_kind, 4));
    m_graph_notice->setText(notice_for(active_kind, TabGraph));

    // A graph of a real scene is not free to build (it parses the whole
    // document), so it is only built while the tab is actually on screen. The
    // notice text above is cheap and always current.
    if (m_mode_tabs->currentIndex() == TabGraph) refresh_graph_view();

    // Animation bar & Model Top Bar are visible when viewing a 3D model in the viewport
    bool is_pod_view = (m_active_doc >= 0 && m_active_doc < m_docs.size()
                        && m_docs[m_active_doc].kind == "model"
                        && m_mode_tabs && m_mode_tabs->currentIndex() == 0);
    if (m_animation_dock) {
        m_animation_dock->setVisible(is_pod_view);
    }
    if (m_model_top_bar) {
        m_model_top_bar->setVisible(is_pod_view);
        if (is_pod_view) {
            const QString path = m_docs[m_active_doc].path;
            const QFileInfo fi(path);
            const QString ext = fi.suffix().toLower();
            if (m_model_name_label) m_model_name_label->setText(fi.fileName());
            if (m_model_format_badge) {
                m_model_format_badge->setText("[" + ext.toUpper() + "]");
                if (ext == "pod") {
                    m_model_format_badge->setStyleSheet(QStringLiteral("background: #23372b; color: #98c379; border-radius: 3px; padding: 1px 6px; font-size: 10px; font-weight: bold;"));
                } else {
                    m_model_format_badge->setStyleSheet(QStringLiteral("background: #213247; color: #61afef; border-radius: 3px; padding: 1px 6px; font-size: 10px; font-weight: bold;"));
                }
            }
            if (m_model_convert_btn) {
                if (ext == "pod") {
                    m_model_convert_btn->setText(QStringLiteral("✦ Convert Model to POD..."));
                } else {
                    m_model_convert_btn->setText(QStringLiteral("✦ Convert to Game POD..."));
                }
            }
            if (m_model_stats_label && m_viewport_3d && m_viewport_3d->has_model()) {
                if (m_viewport_3d->has_glb()) {
                    const auto& glb = m_viewport_3d->glb_model();
                    float w = std::max(0.0f, glb.max_bounds().x() - glb.min_bounds().x());
                    float h = std::max(0.0f, glb.max_bounds().y() - glb.min_bounds().y());
                    float d = std::max(0.0f, glb.max_bounds().z() - glb.min_bounds().z());
                    int meshes = glb.mesh_count();
                    int verts = glb.total_vertices();
                    m_model_stats_label->setText(QString(
                        "Dims: %1 W × %2 H × %3 D units &nbsp;|&nbsp; %4 %5, %6 Verts")
                        .arg(QString::number(w, 'f', 1))
                        .arg(QString::number(h, 'f', 1))
                        .arg(QString::number(d, 'f', 1))
                        .arg(meshes)
                        .arg(meshes == 1 ? "Mesh" : "Meshes")
                        .arg(verts));
                } else {
                    const auto& m = m_viewport_3d->current_model();
                    float w = std::max(0.0f, m.max_x - m.min_x);
                    float h = std::max(0.0f, m.max_y - m.min_y);
                    float d = std::max(0.0f, m.max_z - m.min_z);
                    if (h > 0.001f || w > 0.001f || d > 0.001f) {
                        m_model_stats_label->setText(QString(
                            "Dims: %1 W × %2 H × %3 D units &nbsp;|&nbsp; %4 %5, %6 Verts")
                            .arg(QString::number(w, 'f', 1))
                            .arg(QString::number(h, 'f', 1))
                            .arg(QString::number(d, 'f', 1))
                            .arg(m.meshes.size())
                            .arg(m.meshes.size() == 1 ? "Mesh" : "Meshes")
                            .arg(m.total_vertices));
                    }
                }
            }
        }
    }

    if (m_ide_status) {
        QString file = m_active_doc >= 0 && m_active_doc < m_docs.size()
            ? QFileInfo(m_docs[m_active_doc].path).fileName() : QString();
        if (m_ide_status->text().startsWith("No file") || !file.isEmpty())
            m_ide_status->setText(file.isEmpty() ? "No file open"
                : file + "   ·   Script IDE (FileRift binary markup supported)");
    }
    update_filerift_toggle_ui();
}

// ════════════════════════════════════════════════════════════════════════════
//  Node Graph: active document -> Graphy canvas
// ════════════════════════════════════════════════════════════════════════════
//
// Graphy itself is generic: it knows nodes, pins, wires and geometry, and
// nothing about Swordigo. This is the adapter — the only place that knows a
// `.scene` is a Scene full of SceneObjects. It keeps that knowledge out of the
// canvas so the same widget can host the RBSRC timeline later.

void RubyMainWindow::invalidate_graph_view() {
    ++m_graph_revision;
}

void RubyMainWindow::show_graph_notice(const QString& text) {
    if (!m_graph_stack || !m_graph_notice) return;
    m_graph_notice->setText(text);
    m_graph_stack->setCurrentIndex(StackNotice);
}

void RubyMainWindow::refresh_graph_view() {
    if (!m_graph_canvas || !m_graph_stack) return;

    // No document (or a document this builder cannot read): explain, never show
    // a stale graph. The old behaviour was a hard-coded demo graph, which meant
    // the tab always looked like it was doing something.
    if (m_active_doc < 0 || m_active_doc >= m_docs.size()) {
        m_graph_built_path.clear();
        m_graph_canvas->set_graph(std::make_shared<ruby::graph::Graph>());
        show_graph_notice(notice_for(QStringLiteral("none"), TabGraph));
        return;
    }

    const RubyDocEntry& doc = m_docs[m_active_doc];
    const std::string path = doc.path.toStdString();
    if (!ruby::graph::is_graphable_document(path)) {
        m_graph_built_path.clear();
        m_graph_canvas->set_graph(std::make_shared<ruby::graph::Graph>());
        show_graph_notice(QString::fromStdString(ruby::graph::graph_unsupported_reason(path)));
        return;
    }

    // Building parses the whole document, so an unchanged document is kept.
    if (m_graph_built_path == doc.path &&
        m_graph_built_revision == m_graph_revision &&
        m_graph_canvas->graph() && !m_graph_canvas->graph()->nodes().empty()) {
        m_graph_stack->setCurrentIndex(StackView);
        return;
    }

    // Unsaved FileRift edits win over the file on disk: the graph should show
    // what the user is looking at in the IDE, not the last save.
    const ruby::graph::GraphBuildStyle style{m_graph_canvas->metrics(),
                                            m_graph_canvas->text_measure()};
    std::shared_ptr<ruby::graph::Graph> g;
    const auto t0 = std::chrono::steady_clock::now();
    if (scene_has_user_text_edits(doc.path) && m_script_buffers.contains(doc.path)) {
        g = ruby::graph::build_graph_from_markup(
                m_script_buffers.value(doc.path).toStdString(), path, {}, style);
    } else {
        g = ruby::graph::build_graph_from_file(path, {}, style);
    }
    const auto t1 = std::chrono::steady_clock::now();
    const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    m_graph_built_path = doc.path;
    m_graph_built_revision = m_graph_revision;

    if (!g || g->nodes().empty()) {
        m_graph_canvas->set_graph(std::make_shared<ruby::graph::Graph>());
        show_graph_notice(QString("Nothing to graph in %1 \u2014 the document lists no objects.")
                              .arg(QFileInfo(doc.path).fileName()));
        return;
    }

    m_graph_canvas->set_graph(g);
    m_graph_canvas->frame_all();
    m_graph_stack->setCurrentIndex(StackView);
    ruby::core::ProjectContext::instance().set_status(
        QString("Node Graph: %1 nodes \u00b7 %2 wires \u00b7 %3 (%4 ms)")
            .arg(g->nodes().size())
            .arg(g->connections().size())
            .arg(QFileInfo(doc.path).fileName())
            .arg(ms, 0, 'f', 1));
}

void RubyMainWindow::refresh_tab_labels() {
    for (int i = 0; i < m_docs.size(); ++i) {
        const RubyDocEntry& doc = m_docs[i];
        QString name = QFileInfo(doc.path).fileName();
        if (ProjectManager::instance().is_vanilla_resource(doc.path)) {
            name += " [Vanilla]";
        }
        const QString marker = m_dirty_scripts.contains(doc.path) ? "● " : QString();
        if (m_doc_tabs->tabText(i) != marker + name)
            m_doc_tabs->setTabText(i, marker + name);
    }
}

void RubyMainWindow::activate_document(int index) {
    if (index < 0 || index >= m_docs.size()) {
        if (index == -1) {
            m_active_doc = -1;
            sync_views();
        }
        return;
    }
    // A debounced structured-edit sync still pending from the outgoing doc:
    // flush it while the viewport still shows that scene, so the coalesced
    // undo entry lands on the right scene's stack and the text view is fresh.
    flush_pending_scene_sync();
    if (m_active_doc >= 0 && m_active_doc < m_docs.size()) {
        m_docs[m_active_doc].active_mode_tab = m_mode_tabs->currentIndex();
        auto cam = m_viewport_3d->camera_state();
        m_docs[m_active_doc].cam_pitch = cam.pitch;
        m_docs[m_active_doc].cam_yaw = cam.yaw;
        m_docs[m_active_doc].cam_dist = cam.dist;
        m_docs[m_active_doc].cam_target[0] = cam.target[0];
        m_docs[m_active_doc].cam_target[1] = cam.target[1];
        m_docs[m_active_doc].cam_target[2] = cam.target[2];
        m_docs[m_active_doc].has_camera_state = true;
    }
    snapshot_active_script();
    m_active_doc = index;
    const RubyDocEntry& doc = m_docs[index];
    const ViewerCaps caps = caps_for(doc.kind);

    // A mesh-edit session is bound to the scene currently loaded in the
    // viewport. Switching to any OTHER document ends it: the projection-locked
    // camera must never survive a doc switch (the "stuck camera" state seen
    // when several files are open). Re-activating the SAME scene keeps the
    // session, and loading a different scene is already guarded inside the
    // viewport's load paths.
    if (m_viewport_3d && m_viewport_3d->mesh_edit_active() &&
        (doc.kind != "scene" ||
         m_viewport_3d->scene().filepath != doc.path.toStdString())) {
        m_viewport_3d->set_mesh_edit(false);
    }

    m_inspector->inspect_file(doc.path);
    ruby::core::ProjectContext::instance().set_active_file(doc.path.toStdString());
    if (m_history) {
        m_history->set_target_file(doc.path);
    }

    const bool is_scene = (doc.kind == "scene");
    const bool graphable = ruby::graph::is_graphable_document(doc.path.toStdString());
    m_mode_tabs->setTabVisible(2, !is_scene && caps.texture);
    m_mode_tabs->setTabVisible(3, is_scene);
    m_mode_tabs->setTabVisible(4, !is_scene && caps.audio);
    m_mode_tabs->setTabVisible(TabGraph, graphable);
    m_mode_tabs->setTabVisible(TabScmap, doc.kind == "scmap");
    m_mode_tabs->setTabVisible(TabGameData, doc.kind == "gamedata");

    // Restore the document's last active mode tab, falling back to its kind default
    int target_tab = doc.active_mode_tab;
    if (target_tab < 0 || target_tab >= m_mode_tabs->count()) {
        target_tab = caps.default_tab;
    }
    if (target_tab == 0 && !caps.viewport) target_tab = caps.default_tab;
    else if (target_tab == 1 && !caps.ide) target_tab = caps.default_tab;
    else if (target_tab == 2 && (is_scene || !caps.texture)) target_tab = caps.default_tab;
    else if (target_tab == 3 && !is_scene) target_tab = caps.default_tab;
    else if (target_tab == 4 && (is_scene || !caps.audio)) target_tab = caps.default_tab;
    else if (target_tab == TabGraph && !graphable) target_tab = caps.default_tab;
    else if (target_tab == TabScmap && doc.kind != "scmap") target_tab = caps.default_tab;
    else if (target_tab == TabGameData && doc.kind != "gamedata") target_tab = caps.default_tab;

    if (target_tab >= 0 && target_tab < m_mode_tabs->count() &&
        m_mode_tabs->currentIndex() != target_tab) {
        m_mode_tabs->setCurrentIndex(target_tab);
    }

    // ── 3D Viewport ──
    if (caps.viewport) {
        if (doc.kind == "model") {
            if (m_viewport_3d->load_model(doc.path.toStdString())) {
                QStringList clips = m_viewport_3d->animation_clips();
                m_animation_controls->set_clips(clips, m_viewport_3d->active_animation_clip());
                m_animation_controls->set_frame_count(m_viewport_3d->frame_count());
                ruby::core::ProjectContext::instance().set_status("Loaded 3D Model: " + doc.path);
            } else ruby::core::ProjectContext::instance().set_status("Could not load model: " + doc.path);
        } else if (doc.kind == "scene") {
            if (scene_has_user_text_edits(doc.path)) {
                // Unsaved FileRift edits: preview the re-encoded bytes in the
                // viewport instead of the stale disk state.
                if (!apply_unsaved_scene_text_to_viewport(doc.path)) {
                    m_viewport_3d->load_scene_async(doc.path.toStdString());
                    ruby::core::ProjectContext::instance().set_status(
                        "Loading scene: " + doc.path + "...");
                } else {
                    ruby::core::ProjectContext::instance().set_status(
                        "3D preview of unsaved scene text: " + doc.path);
                }
            } else {
                m_viewport_3d->load_scene_async(doc.path.toStdString());
                ruby::core::ProjectContext::instance().set_status("Loading scene: " + doc.path + "...");
            }
        } else if (doc.kind == "texture") {
            if (m_viewport_3d->load_texture_preview(doc.path.toStdString()))
                ruby::core::ProjectContext::instance().set_status("Texture in 3D: " + doc.path);
            else ruby::core::ProjectContext::instance().set_status("Could not decode texture: " + doc.path);
        }
        if (doc.has_camera_state && doc.kind != "model") {
            ruby::viewport::Viewport3DWidget::CameraState cam;
            cam.pitch = doc.cam_pitch;
            cam.yaw = doc.cam_yaw;
            cam.dist = doc.cam_dist;
            cam.target[0] = doc.cam_target[0];
            cam.target[1] = doc.cam_target[1];
            cam.target[2] = doc.cam_target[2];
            m_viewport_3d->set_camera_state(cam);
        }
    }

    // ── Texture Viewer ──
    if (caps.texture) {
        if (!m_texture_viewer->load_texture(doc.path))
            ruby::core::ProjectContext::instance().set_status("Could not decode texture: " + doc.path);
    }

    // ── Audio Viewer ──
    if (caps.audio) {
        if (m_audio_viewer->load_audio(doc.path)) {
            if (m_mode_tabs->currentIndex() != 4)
                ruby::core::ProjectContext::instance().set_status(
                    "Decoding audio: " + doc.path);
        }
    } else if (m_audio_viewer) {
        m_audio_viewer->stop();
    }

    // ── Script IDE (scene markup via FileRift, scripts, SCL) ──
    if (caps.ide) {
        if (doc.kind != "scene" || m_mode_tabs->currentIndex() == 1) {
            load_doc_into_ide(index);
        }
    }

    // ── Level Map (Scmap) ──
    if (doc.kind == "scmap" && m_scmap_view) {
        QFile f(doc.path);
        if (f.open(QIODevice::ReadOnly)) {
            m_scmap_view->load_bytes(f.readAll());
            if (m_scmap_inspector) {
                m_scmap_inspector->set_map(&m_scmap_view->map());
                if (m_scmap_inspector_dock) {
                    m_scmap_inspector_dock->show();
                    m_scmap_inspector_dock->raise();
                }
            }
            ruby::core::ProjectContext::instance().set_status("Loaded Level Map: " + doc.path);
        }
    }

    // ── Game Data (.gdata) ──
    if (doc.kind == "gamedata" && m_gamedata_editor) {
        QFile f(doc.path);
        if (f.open(QIODevice::ReadOnly)) {
            m_gamedata_editor->load_bytes(f.readAll(), doc.path);
            ruby::core::ProjectContext::instance().set_status("Loaded Game Data: " + doc.path);
        }
    }

    sync_views();
    refresh_tab_labels();
    if (!m_loading_doc) save_project_session();
}

void RubyMainWindow::close_document(int index, bool persist_session) {
    if (index < 0 || index >= m_docs.size()) return;
    if (!persist_session) ++m_loading_doc;
    const RubyDocEntry doc = m_docs[index];

    // Guard unsaved IDE work (scripts and FileRift scene markup).
    snapshot_active_script();
    if ((doc.kind == "script" || doc.kind == "scene") && m_dirty_scripts.contains(doc.path)) {
        const auto choice = QMessageBox::question(
            this, "Unsaved changes",
            QString("Save changes to %1 before closing?").arg(QFileInfo(doc.path).fileName()),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        if (choice == QMessageBox::Cancel) {
            if (!persist_session && m_loading_doc > 0) --m_loading_doc;
            return;
        }
        if (choice == QMessageBox::Save) {
            const int prev_active = m_active_doc;
            m_active_doc = index;
            onSaveFile();
            m_active_doc = prev_active;
            if (m_dirty_scripts.contains(doc.path)) {
                if (!persist_session && m_loading_doc > 0) --m_loading_doc;
                return;
            }
        }
    }

    m_doc_tabs->removeTab(index);
    m_docs.removeAt(index);
    m_script_buffers.remove(doc.path);
    m_script_types.remove(doc.path);
    m_dirty_scripts.remove(doc.path);
    m_user_text_paths.remove(doc.path);
    // A scene-text decode may be in flight for this doc — its result must not
    // resurrect the closed document's buffer.
    ++m_scene_text_sync_seq;
    // Closing the scene that is currently being mesh-edited ends the session
    // (its projection-locked camera and overlay are bound to this doc).
    if (doc.kind == "scene" && m_viewport_3d &&
        m_viewport_3d->mesh_edit_active() &&
        m_viewport_3d->scene().filepath == doc.path.toStdString()) {
        m_viewport_3d->set_mesh_edit(false);
    }
    if (doc.kind == "scene" && m_viewport_3d) {
        m_viewport_3d->evict_scene_cache(doc.path.toStdString());
    }
    if (m_docs.isEmpty()) {
        m_doc_tabs->setVisible(false);
        m_active_doc = -1;
        sync_views();
    } else {
        // QTabBar promotes a neighbor; currentChanged activates it.
        m_active_doc = m_doc_tabs->currentIndex();
        activate_document(m_active_doc);
    }
    refresh_tab_labels();
    if (!persist_session && m_loading_doc > 0) --m_loading_doc;
    if (!m_loading_doc && persist_session) save_project_session();
}

void RubyMainWindow::onModelLoaded(const QString& name, int meshCount, int vertCount) {
    m_inspector->inspect_model_info(name, meshCount, vertCount);
    if (m_model_stats_label && m_viewport_3d) {
        if (m_viewport_3d->has_model()) {
            const auto& m = m_viewport_3d->current_model();
            float w = std::max(0.0f, m.max_x - m.min_x);
            float h = std::max(0.0f, m.max_y - m.min_y);
            float d = std::max(0.0f, m.max_z - m.min_z);
            if (h > 0.001f || w > 0.001f || d > 0.001f) {
                m_model_stats_label->setText(QString(
                    "Dims: %1 W × %2 H × %3 D units &nbsp;|&nbsp; %4 %5, %6 Verts")
                    .arg(QString::number(w, 'f', 1))
                    .arg(QString::number(h, 'f', 1))
                    .arg(QString::number(d, 'f', 1))
                    .arg(meshCount)
                    .arg(meshCount == 1 ? "Mesh" : "Meshes")
                    .arg(vertCount));
            } else {
                m_model_stats_label->setText(QString("%1 %2, %3 Verts")
                    .arg(meshCount)
                    .arg(meshCount == 1 ? "Mesh" : "Meshes")
                    .arg(vertCount));
            }
        } else {
            m_model_stats_label->setText(QString("%1 %2, %3 Verts")
                .arg(meshCount)
                .arg(meshCount == 1 ? "Mesh" : "Meshes")
                .arg(vertCount));
        }
    }
}

void RubyMainWindow::onConvertModel(const QString& source_path) {
    if (!m_convert_dialog) {
        m_convert_dialog = new ruby::editor::ModelConvertDialog(this);
        connect(m_convert_dialog, &ruby::editor::ModelConvertDialog::conversionSucceeded,
                this, [this](const QString& pod_path) {
            if (m_asset_browser) {
                m_asset_browser->refresh_now();
            }
            open_document(pod_path);
        });
    }

    if (!source_path.isEmpty()) {
        m_convert_dialog->set_source_path(source_path);
    } else if (m_active_doc >= 0 && m_active_doc < m_docs.size()) {
        const RubyDocEntry& doc = m_docs[m_active_doc];
        if (doc.kind == "model") {
            m_convert_dialog->set_source_path(doc.path);
        }
    }

    m_convert_dialog->show();
    m_convert_dialog->raise();
    m_convert_dialog->activateWindow();
}

void RubyMainWindow::onOpenDocumentation() {
    if (!m_doc_viewer) {
        m_doc_viewer = new ruby::editor::DocViewerDialog(this);
    }
    m_doc_viewer->show();
    m_doc_viewer->raise();
    m_doc_viewer->activateWindow();
}

void RubyMainWindow::update_filerift_toggle_ui() {
    if (!m_filerift_toggle) return;
    if (m_active_doc < 0 || m_active_doc >= m_docs.size()) {
        m_filerift_toggle->setEnabled(false);
        m_filerift_toggle->setText("FileRift: N/A");
        m_filerift_toggle->setToolTip("No file open");
        return;
    }
    const RubyDocEntry& doc = m_docs[m_active_doc];
    const QString ext = QFileInfo(doc.path).suffix().toLower();
    const QString fr_type = filerift_type_for_path(doc.path);
    const bool is_filerift = (doc.kind == "scene" || !fr_type.isEmpty() ||
                              !m_script_types.value(doc.path).isEmpty());

    m_filerift_toggle->blockSignals(true);
    if (is_filerift) {
        m_filerift_toggle->setEnabled(true);
        m_filerift_toggle->setChecked(doc.encode_filerift);
        if (doc.encode_filerift) {
            m_filerift_toggle->setText("FileRift: Encode to Binary on Save");
            m_filerift_toggle->setToolTip("FileRift enabled: on save, markup will be compiled to binary protobuf.\nUncheck to save as raw UTF-8 text.");
        } else {
            m_filerift_toggle->setText("FileRift: Save as Raw Text");
            m_filerift_toggle->setToolTip("FileRift disabled: on save, text will be saved directly as plain UTF-8.\nCheck to compile to binary protobuf.");
        }
    } else {
        m_filerift_toggle->setEnabled(false);
        m_filerift_toggle->setChecked(false);
        m_filerift_toggle->setText("FileRift: N/A (Plain UTF-8 text)");
        m_filerift_toggle->setToolTip(QString("Non-FileRift file (%1): always read and saved as raw UTF-8 text.").arg(ext.isEmpty() ? "plain" : ext));
    }
    m_filerift_toggle->blockSignals(false);
}

void RubyMainWindow::open_ground_mesh_color_dialog(int idx) {
    if (!m_viewport_3d->has_scene()) return;
    auto& sc = m_viewport_3d->editable_scene();
    if (idx < 0 || idx >= static_cast<int>(sc.objects.size())) return;
    const std::string before = m_viewport_3d->capture_scene_snapshot();
    auto& obj = sc.objects[idx];
    std::string disp_name = obj.name.empty() ? obj.template_name : obj.name;
    if (disp_name.empty()) disp_name = "Object #" + std::to_string(idx);

    const bool orig_has_color = obj.has_ground_mesh_color;
    const float orig_r = orig_has_color ? obj.ground_mesh_color[0] : 1.0f;
    const float orig_g = orig_has_color ? obj.ground_mesh_color[1] : 1.0f;
    const float orig_b = orig_has_color ? obj.ground_mesh_color[2] : 1.0f;
    const float orig_a = orig_has_color ? obj.ground_mesh_color[3] : 1.0f;

    ruby::panels::GroundMeshColorDialog dlg(this, obj, disp_name, [this, idx](float r, float g, float b, float a) {
        m_viewport_3d->set_ground_mesh_color(idx, r, g, b, a);
    });

    if (dlg.exec() == QDialog::Accepted) {
        m_viewport_3d->set_ground_mesh_color(idx, dlg.red(), dlg.green(), dlg.blue(), dlg.alpha());
        m_viewport_3d->push_scene_snapshot_undo(before, "Change GroundMesh Color");
        on_viewport_scene_edited();
    } else {
        if (orig_has_color) {
            m_viewport_3d->set_ground_mesh_color(idx, orig_r, orig_g, orig_b, orig_a);
        } else {
            m_viewport_3d->clear_ground_mesh_color(idx);
        }
    }
}

void RubyMainWindow::rename_ground_mesh_texture(int idx, bool is_top) {
    if (!m_viewport_3d->has_scene()) return;
    auto& sc = m_viewport_3d->editable_scene();
    if (idx < 0 || idx >= static_cast<int>(sc.objects.size())) return;
    auto& obj = sc.objects[idx];
    int top_idx = -1, side_idx = -1;
    if (!av::scene_get_ground_mesh_texture_indices(obj, &top_idx, &side_idx)) return;
    int target_idx = is_top ? top_idx : side_idx;
    if (target_idx < 0 || target_idx >= static_cast<int>(obj.ground_meshes.size())) return;

    std::string curr_tex = (target_idx < static_cast<int>(obj.ground_mesh_textures.size()))
                               ? obj.ground_mesh_textures[target_idx] : "";
    QString prompt = is_top ? QStringLiteral("Enter new Top Mesh (Surface) texture name:")
                            : QStringLiteral("Enter new Side Mesh texture name:");
    QString title = is_top ? QStringLiteral("Rename Top Mesh Texture")
                           : QStringLiteral("Rename Side Mesh Texture");

    bool ok = false;
    QString new_tex = QInputDialog::getText(this, title, prompt, QLineEdit::Normal,
                                            QString::fromStdString(curr_tex), &ok);
    if (ok && !new_tex.trimmed().isEmpty()) {
        set_ground_mesh_texture(idx, is_top, new_tex.trimmed());
    }
}

void RubyMainWindow::set_ground_mesh_texture(int idx, bool is_top, const QString& new_tex) {
    if (!m_viewport_3d->has_scene()) return;
    if (new_tex.trimmed().isEmpty()) return;
    const std::string before = m_viewport_3d->capture_scene_snapshot();
    m_viewport_3d->set_ground_mesh_texture_named(idx, is_top, new_tex.trimmed().toStdString());
    m_viewport_3d->push_scene_snapshot_undo(before, is_top ? "Rename Top Mesh Texture" : "Rename Side Mesh Texture");
    on_viewport_scene_edited();
    m_scene_hierarchy->set_scene(m_viewport_3d->scene());
    m_scene_hierarchy->select_object(idx);
    m_inspector->inspect_scene_object(m_viewport_3d->scene(), idx);
}

void RubyMainWindow::edit_collision_script(int idx, int comp_idx, bool is_on_collide) {
    if (!m_viewport_3d->has_scene()) return;
    auto& sc = m_viewport_3d->editable_scene();
    if (idx < 0 || idx >= static_cast<int>(sc.objects.size())) return;
    auto& obj = sc.objects[idx];

    if (!obj.template_name.empty() && obj.components.empty()) {
        m_viewport_3d->materialize_scene_object_template(idx);
    }

    int target_comp = comp_idx;
    if (target_comp < 0) {
        for (size_t ci = 0; ci < obj.components.size(); ++ci) {
            std::string cname = av::scene_component_class_name(obj.components[ci]);
            if (cname == "CollisionShapeComponent" || cname == "CollisionShape" ||
                obj.components[ci].payload_field == 121 || obj.components[ci].type_id == 102) {
                target_comp = static_cast<int>(ci);
                break;
            }
        }
    }
    if (target_comp < 0 || target_comp >= static_cast<int>(obj.components.size())) {
        QMessageBox::warning(this, "CollisionShape", "No CollisionShapeComponent found on this object.");
        return;
    }

    const std::string before = m_viewport_3d->capture_scene_snapshot();
    auto& comp = obj.components[target_comp];
    const uint32_t target_field_num = is_on_collide ? 9 : 10;
    const std::string target_field_name = is_on_collide ? "OnCollide" : "OnCollisionEnd";

    auto fields = av::scene_component_fields(comp);
    bool exists = false;
    for (const auto& f : fields) {
        if (f.field_number == target_field_num) {
            exists = true;
            break;
        }
    }

    if (!exists) {
        av::SceneComponentField scf;
        scf.field_number = target_field_num;
        scf.wire_type = proto::WIRE_LEN;
        scf.name = target_field_name;
        scf.class_name = "Program";
        scf.is_message = true;
        std::string def_src = is_on_collide
            ? "-- OnCollide handler\nfunction OnCollide(self, other)\n    -- Add collision logic here\nend\n"
            : "-- OnCollisionEnd handler\nfunction OnCollisionEnd(self, other)\n    -- Add collision end logic here\nend\n";
        av::scene_set_program_source(scf.bytes_value, def_src);
        av::scene_set_component_field(comp, scf);
    }

    std::string disp_name = obj.name.empty() ? obj.template_name : obj.name;
    if (disp_name.empty()) disp_name = "Object #" + std::to_string(idx);

    ruby::panels::ObjectScriptsDialog dlg(this, obj, disp_name);
    dlg.focus_script(target_field_name);

    if (dlg.exec() == QDialog::Accepted || dlg.has_modifications() || !exists) {
        m_viewport_3d->refresh_edited_object();
        on_viewport_scene_edited();
        m_viewport_3d->push_scene_snapshot_undo(before, is_on_collide ? "Add/Edit OnCollide Script" : "Add/Edit OnCollisionEnd Script");
        m_inspector->inspect_scene_object(m_viewport_3d->scene(), idx);
    }
}

void RubyMainWindow::open_scene_imports_dialog() {
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) {
        QMessageBox::information(this, tr("Scene Library Imports"),
                                 tr("No active scene is currently open in the 3D viewport."));
        return;
    }

    auto& sc = m_viewport_3d->editable_scene();
    std::vector<std::string> roots = m_viewport_3d->scene_asset_roots_strings();
    const std::string before = m_viewport_3d->capture_scene_snapshot();

    ruby::panels::SceneImportsDialog dlg(this, sc, roots);
    if (dlg.exec() == QDialog::Accepted && dlg.has_modifications()) {
        m_viewport_3d->reload_scene_libraries();
        on_viewport_scene_edited();
        m_viewport_3d->push_scene_snapshot_undo(before, tr("Edit Scene Library Imports"));
        m_scene_hierarchy->set_scene(m_viewport_3d->scene());
        int sel = m_viewport_3d->selected_object();
        if (sel >= 0 && sel < static_cast<int>(m_viewport_3d->scene().objects.size())) {
            m_inspector->inspect_scene_object(m_viewport_3d->scene(), sel);
        } else {
            m_inspector->inspect_scene(m_viewport_3d->scene());
        }
        refresh_scene_templates();
        ruby::core::ProjectContext::instance().set_status(
            tr("Updated scene library imports"), 3000);
    }
}

void RubyMainWindow::import_scene_library(const QString& library_stem) {
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) return;

    auto& sc = m_viewport_3d->editable_scene();
    std::vector<std::string> roots = m_viewport_3d->scene_asset_roots_strings();
    const std::string before = m_viewport_3d->capture_scene_snapshot();

    if (av::scene_add_imported_library(sc, library_stem.toStdString(), roots)) {
        m_viewport_3d->reload_scene_libraries();
        on_viewport_scene_edited();
        m_viewport_3d->push_scene_snapshot_undo(before, QString("Import Library %1").arg(library_stem));
        m_scene_hierarchy->set_scene(m_viewport_3d->scene());
        int sel = m_viewport_3d->selected_object();
        if (sel >= 0 && sel < static_cast<int>(m_viewport_3d->scene().objects.size())) {
            m_inspector->inspect_scene_object(m_viewport_3d->scene(), sel);
        } else {
            m_inspector->inspect_scene(m_viewport_3d->scene());
        }
        refresh_scene_templates();
        ruby::core::ProjectContext::instance().set_status(
            QString("Imported library %1.scl into scene").arg(library_stem), 3000);
    }
}

} // namespace ruby

