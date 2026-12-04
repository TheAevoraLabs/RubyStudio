// ============================================================================
// ruby_main_window.cpp — Main Studio Window Implementation
// ============================================================================

#include "ruby_main_window.h"
#include "scene_resources.h"
#include "studio/blender_bridge.h"
#if AEVORA_HAS_RECAVER
#include "studio/recaver_viewport.h"
#include "studio/recaver_model_viewport.h"
#include "studio/model_sketch_panel.h"
#include "caver/render/WorldMeshAsset.h"
#include "caver/model/GLBLoader.h"
#ifdef CAVER_NAVIGATION_BAKER
#include "caver/editor/EditorSession.h"
#include "caver/navigation/Navigation3D.h"
#include "caver/physics/World3DSession.h"
#include "caver/scene/Scene.h"
#endif
#ifdef CAVER_BASIS_ENCODER
#include "BasisTextureEncoder.h"
#endif
#include "caver/model/StaticMeshLod.hpp"
#include "recaver_inspector.h"
#include "recaver_runtime_panel.h"
#include "tools/pod_convert.h"
#include "tools/pod_loader.h"
#include <QTemporaryDir>
#include <optional>
#endif
#include <QStandardPaths>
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
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QListWidget>
#include <QProcess>
#include <QRadioButton>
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
#include "filerift_document.h"
#include "studio/studio_theme.h"
#include "scmap/scmap_editor_view.h"
#include "scmap/scmap_inspector.h"
#include "scmap/scmap_codec.h"
#include "gamedata/gamedata_editor_widget.h"
#include "gamedata/gamedata_codec.h"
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
#include <QFutureWatcher>
#include <QtConcurrentRun>
#include <QLabel>
#include <QMenu>
#include <QTextEdit>
#include <QMessageBox>
#include <QSettings>
#include <QProcessEnvironment>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QCloseEvent>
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
    if (QFileInfo(path).suffix().compare("md", Qt::CaseInsensitive) == 0 ||
        ruby::filerift::IsSourcePath(path.toStdString())) return {};
    return QString::fromStdString(ruby::filerift::DetectDocumentType(path.toStdString()));
}

RubyMainWindow::RubyMainWindow(QWidget* parent) : QMainWindow(parent) {
#if AEVORA_HAS_RECAVER
    const QString rubyCache = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    if (!rubyCache.isEmpty())
        Caver::ExchangeStaticMeshLodCacheRoot(QDir(rubyCache).filePath("caver/lod").toStdString());
#endif
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
#if AEVORA_HAS_RECAVER
    setWindowTitle(tr("RubyGX"));
#else
    setWindowTitle(tr("RubyGX (Legacy Editor)"));
#endif
    setWindowIcon(QIcon(StudioTheme::app_logo(128)));
    resize(1440, 900);
    // Rich docking: tabs, nesting, animation and grouped dragging so every
    // panel can be torn off, floated anywhere, and re-docked freely.
    setDockOptions(QMainWindow::AllowNestedDocks | QMainWindow::AllowTabbedDocks |
                   QMainWindow::AnimatedDocks);
    setCorner(Qt::BottomLeftCorner, Qt::LeftDockWidgetArea);
    setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);

    // ── IDE-style hierarchy ────────────────────────────────────────────────
    // Document bar (one tab per open file) sits ABOVE the viewing-mode tabs.
    m_central = new QWidget(this);
    auto* central_layout = new QVBoxLayout(m_central);
    central_layout->setContentsMargins(0, 0, 0, 0);
    central_layout->setSpacing(0);

    m_doc_tabs = new QTabBar(m_central);
    m_doc_tabs->setTabsClosable(true);
    m_doc_tabs->setSelectionBehaviorOnRemove(QTabBar::SelectPreviousTab);
    m_doc_tabs->setMovable(true);
    m_doc_tabs->setExpanding(false);
    m_doc_tabs->setDocumentMode(true);
    m_doc_tabs->setDrawBase(false);
    m_doc_tabs->setUsesScrollButtons(true);
    m_doc_tabs->setVisible(false);
    m_doc_tabs->setObjectName("DocumentTabs");
    m_doc_tabs->setElideMode(Qt::ElideMiddle);
    central_layout->addWidget(m_doc_tabs);

    m_mode_tabs = new QTabWidget(m_central);
    m_mode_tabs->setTabsClosable(false);
    m_mode_tabs->setMovable(false);
    m_mode_tabs->setDocumentMode(true);
    m_mode_tabs->setObjectName("WorkspaceModes");
    m_mode_tabs->tabBar()->setObjectName("WorkspaceViewTabs");
    m_mode_tabs->tabBar()->setExpanding(false);
    m_mode_tabs->tabBar()->setDrawBase(false);
    m_mode_tabs->tabBar()->setUsesScrollButtons(true);

    // Mode pages use small stacks so an "unsupported here" notice can replace
    // the viewer content when the active document can't open in that mode.
    m_viewport_3d = new ruby::viewport::Viewport3DWidget(m_central);
#if AEVORA_HAS_RECAVER
    m_recaver_model_viewport = new RecaverModelViewport(m_central);
    m_recaver_model_viewport->setMeshLodPreview(QSettings().value("ruby/studio/meshLodPreview", false).toBool());
#endif
    auto* page_3d = new QWidget(m_central);
    {
        auto* layout = new QVBoxLayout(page_3d);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);

        // ── Model Top Bar (visible when viewing a 3D model/POD in the viewport) ──
        m_model_top_bar = new QWidget(page_3d);
        m_model_top_bar->setObjectName(QStringLiteral("modelTopBar"));
        m_model_top_bar->setFixedHeight(34);
        m_model_top_bar->setStyleSheet(
            "#modelTopBar { background: #14161B; border-bottom: 1px solid #242833; }"
            "#modelTopBar QToolButton, #modelTopBar QPushButton { background: transparent; border: 1px solid transparent; border-radius: 5px; color: #C6CBD4; padding: 3px 8px; font-size: 11px; min-height: 22px; }"
            "#modelTopBar QToolButton:hover, #modelTopBar QPushButton:hover { background: #232733; color: #FFFFFF; border-color: #2F3545; }"
            "#modelTopBar QToolButton:checked { background: #2A3447; border-color: #4C8BF5; color: #FFFFFF; }"
            "#modelTopBar QPushButton#modelResetCamBtn, #modelTopBar QPushButton#modelExportBtn { background: #1E222D; border-color: #2D3343; }"
            "#modelTopBar QPushButton#modelSketchBtn { background: #633343; border-color: #975066; color: #FFFFFF; }"
            "#modelTopBar QPushButton#modelSketchBtn:disabled { background: #20242D; border-color: #333947; color: #8790A1; }"
            "#modelTopBar QPushButton#modelResetCamBtn:hover, #modelTopBar QPushButton#modelExportBtn:hover { background: #282E3D; border-color: #3E475C; }"
        );
        auto* bar_layout = new QHBoxLayout(m_model_top_bar);
        bar_layout->setContentsMargins(10, 3, 10, 3);
        bar_layout->setSpacing(6);

        m_model_name_label = new QLabel(m_model_top_bar);
        m_model_name_label->setProperty("role", "section");
        m_model_name_label->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
        m_model_name_label->setMaximumWidth(160);

        m_model_format_badge = new QLabel(m_model_top_bar);
        m_model_format_badge->setProperty("role", "chip");

        m_model_stats_label = new QLabel(m_model_top_bar);
        m_model_stats_label->setProperty("role", "muted");
        m_model_stats_label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        m_model_stats_label->setMinimumWidth(0);

#if AEVORA_HAS_RECAVER
        m_model_name_label->hide();
        m_model_format_badge->hide();
        m_model_sketch_button = new QPushButton(tr("Sketch"), m_model_top_bar);
        m_model_sketch_button->setObjectName(QStringLiteral("modelSketchBtn"));
        m_model_sketch_button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
        bar_layout->addWidget(m_model_sketch_button);
        connect(m_model_sketch_button, &QPushButton::clicked, this, [this] {
            if (m_active_doc < 0 || !m_model_sketch) return;
            if (m_model_sketch->editing()) {
                if (!m_model_sketch->finish(m_docs[m_active_doc].path)) return;
                activate_document(m_active_doc);
            } else {
                m_model_sketch->begin();
            }
            m_model_sketch_button->setText(m_model_sketch->editing() ? tr("Exit Sketch") : tr("Sketch"));
            sync_views();
            if (m_model_sketch->editing()) {
                m_inspector_dock->show();
                m_inspector_dock->raise();
            }
        });
#else
        bar_layout->addWidget(m_model_name_label);
        bar_layout->addWidget(m_model_format_badge);
#endif
        bar_layout->addWidget(m_model_stats_label, 1);
        auto* reset_cam_btn = new QPushButton(tr("Frame"), m_model_top_bar);
        reset_cam_btn->setObjectName(QStringLiteral("modelResetCamBtn"));
        reset_cam_btn->setCursor(Qt::PointingHandCursor);
#if AEVORA_HAS_RECAVER
        connect(reset_cam_btn, &QPushButton::clicked, m_recaver_model_viewport, &RecaverModelViewport::resetCamera);
        auto* display = new QToolButton(m_model_top_bar);
        display->setText(tr("Display"));
        display->setPopupMode(QToolButton::InstantPopup);
        auto* display_menu = new QMenu(display);
        display->setMenu(display_menu);
        const auto add_toggle = [&](const QString& label, bool initial, auto setter) {
            auto* action = display_menu->addAction(label);
            action->setCheckable(true);
            action->setChecked(initial);
            connect(action, &QAction::toggled, m_recaver_model_viewport, setter);
        };
        add_toggle(tr("Grid"), true, &RecaverModelViewport::setShowGrid);
        add_toggle(tr("Wireframe"), false, &RecaverModelViewport::setWireframe);
        add_toggle(tr("Skeleton"), false, &RecaverModelViewport::setShowSkeleton);
        add_toggle(tr("Bounds"), false, &RecaverModelViewport::setShowBounds);
        add_toggle(tr("Studio Lighting"), true, &RecaverModelViewport::setGameLighting);
        bar_layout->addWidget(display);
#else
        connect(reset_cam_btn, &QPushButton::clicked, m_viewport_3d, &ruby::viewport::Viewport3DWidget::reset_camera);
#endif
        bar_layout->addWidget(reset_cam_btn);

        m_model_convert_btn = new QPushButton(tr("Export POD"), m_model_top_bar);
        m_model_convert_btn->setObjectName(QStringLiteral("modelExportBtn"));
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
        m_model_blender_btn = new QPushButton(tr("Open in Blender"), m_model_top_bar);
        connect(m_model_blender_btn, &QPushButton::clicked, this, [this] {
            if (m_active_doc >= 0 && m_active_doc < m_docs.size())
                openModelInBlender(m_docs[m_active_doc].path);
        });
        bar_layout->addWidget(m_model_blender_btn);

#if AEVORA_HAS_RECAVER
        m_model_optimize_btn = new QPushButton(tr("Optimize for Runtime"), m_model_top_bar);
        m_model_optimize_btn->setToolTip(tr("Build a ReCaver GLBO beside this source GLB."));
        connect(m_model_optimize_btn, &QPushButton::clicked, this, [this] {
            if (m_active_doc >= 0 && m_active_doc < m_docs.size())
                optimizeModelForRuntime(m_docs[m_active_doc].path);
        });
        bar_layout->addWidget(m_model_optimize_btn);
#endif

        m_model_top_bar->setVisible(false);
        layout->addWidget(m_model_top_bar);

        m_viewport_toolbar = new QWidget(page_3d);
        m_viewport_toolbar->setObjectName("ViewportToolbar");
        m_viewport_toolbar->setFixedHeight(36);
        m_viewport_toolbar->setStyleSheet(
            "QWidget#ViewportToolbar { background: #131722; border-bottom: 1px solid #232B3E; }"
            "QWidget#ViewportToolbar QToolButton { background: transparent; border: 1px solid transparent; "
            "  border-radius: 5px; padding: 3px 7px; color: #C9D1D9; font-size: 12px; font-weight: 500; }"
            "QWidget#ViewportToolbar QToolButton:hover { background: #1D2537; border-color: #2E3954; color: #F0F6FC; }"
            "QWidget#ViewportToolbar QToolButton:checked { background: rgba(56, 189, 248, 0.16); "
            "  border-color: #38BDF8; color: #F8FAFC; }"
            "QWidget#ViewportToolbar QToolButton:disabled { color: #4B5568; }"
            "QWidget#ViewportToolbar QToolButton#SimPlay:checked { background: rgba(34, 197, 94, 0.18); "
            "  border-color: #22C55E; color: #4ADE80; }"
            "QWidget#ViewportToolbar QToolButton#EditMeshBtn { background: #1A2133; border: 1px solid #2E3954; "
            "  padding: 3px 9px; }"
            "QWidget#ViewportToolbar QToolButton#EditMeshBtn:hover { border-color: #38BDF8; }"
            "QWidget#ViewportToolbar QToolButton#MeshApply { background: #E94560; border: 1px solid #F43F5E; "
            "  color: #FFFFFF; font-weight: 600; padding: 3px 12px; }"
            "QWidget#ViewportToolbar QToolButton#MeshApply:hover { background: #F43F5E; }"
            "QWidget#ViewportToolbar QComboBox { background: #192030; border: 1px solid #2B354B; "
            "  border-radius: 5px; padding: 2px 8px; color: #E2E8F0; font-size: 12px; min-height: 22px; }"
            "QWidget#ViewportToolbar QComboBox:hover { border-color: #38BDF8; }"
            "QWidget#ViewportToolbar QFrame[frameShape=\"5\"] { color: #263046; }"
        );
        auto* tb_outer = new QVBoxLayout(m_viewport_toolbar);
        tb_outer->setContentsMargins(0, 0, 0, 0);
        tb_outer->setSpacing(0);
        auto* tb_stack = new QStackedWidget(m_viewport_toolbar);
        tb_outer->addWidget(tb_stack);

        auto* normal_bar = new QWidget(tb_stack);
        auto* tb_layout = new QHBoxLayout(normal_bar);
        tb_layout->setContentsMargins(6, 3, 6, 3);
        tb_layout->setSpacing(3);

        auto make_btn = [&](QWidget* parent, const char* fa, const QString& tip, bool checkable = true,
                            const QString& text = {}, const QColor& col = QColor(0xD1, 0xD7, 0xE0)) {
            auto* b = new QToolButton(parent);
            b->setIcon(StudioTheme::fa_icon(fa, col, 13));
            b->setIconSize(QSize(13, 13));
            b->setCheckable(checkable);
            b->setAutoRaise(false);
            b->setToolTip(tip);
            b->setFixedHeight(27);
            if (!text.isEmpty()) {
                b->setText(text);
                b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
            } else {
                b->setToolButtonStyle(Qt::ToolButtonIconOnly);
                b->setFixedWidth(28);
            }
            return b;
        };
        auto add_sep = [&](QHBoxLayout* lay, QWidget* parent) {
            auto* line = new QFrame(parent);
            line->setFrameShape(QFrame::VLine);
            line->setFixedHeight(16);
            lay->addWidget(line);
        };

        auto* btn_move   = make_btn(normal_bar, "\xef\x81\x87", tr("Move Gizmo"), true);
        auto* btn_rotate = make_btn(normal_bar, "\xef\x80\x9e", tr("Rotate Gizmo"), true);
        auto* btn_scale  = make_btn(normal_bar, "\xef\x8c\x9e", tr("Scale Gizmo"), true);
        auto* btn_space  = make_btn(normal_bar, "\xef\x82\xac", tr("Space: World (click for Local)"), true);
        auto* btn_pivot  = make_btn(normal_bar, "\xef\x81\x9b", tr("Multi-Select Pivot: Primary / Center"), true);
        auto* btn_snap   = make_btn(normal_bar, "\xef\x81\xb6", tr("Snap & Rotation Axis Options"), false);
        btn_snap->setPopupMode(QToolButton::InstantPopup);

        tb_layout->addWidget(btn_move);
        tb_layout->addWidget(btn_rotate);
        tb_layout->addWidget(btn_scale);
        add_sep(tb_layout, normal_bar);
        tb_layout->addWidget(btn_space);
        tb_layout->addWidget(btn_pivot);
        tb_layout->addWidget(btn_snap);

        tb_layout->addStretch(1);

        auto* btn_play  = make_btn(normal_bar, "\xef\x81\x8b", tr("Simulate Scene"), true, tr("Play"), QColor(0x4A, 0xDE, 0x80));
        btn_play->setObjectName("SimPlay");
        auto* btn_pause = make_btn(normal_bar, "\xef\x81\x8c", tr("Pause Simulation"), true);
        auto* btn_stop  = make_btn(normal_bar, "\xef\x81\x8d", tr("Stop Simulation"), false, {}, QColor(0xF8, 0x71, 0x71));
        btn_stop->setObjectName("SimStop");

        tb_layout->addWidget(btn_play);
        tb_layout->addWidget(btn_pause);
        tb_layout->addWidget(btn_stop);
        auto* btn_preview = make_btn(normal_bar, "\xef\x80\xbd", tr("Game Camera and Preview Hero"), false);
        tb_layout->addWidget(btn_preview);
#if AEVORA_HAS_RECAVER
        connect(btn_preview, &QToolButton::clicked, this, [this, btn_preview] {
            if (auto* viewport = active_native_viewport())
                viewport->showPreviewControls(btn_preview->mapToGlobal(QPoint(0, btn_preview->height())));
        });
#endif

        tb_layout->addStretch(1);

        auto* btn_mesh    = make_btn(normal_bar, "\xef\x97\xbe", tr("Edit Terrain GroundMesh Outline"), false, {}, QColor(0x38, 0xBD, 0xF8));
        btn_mesh->setObjectName("EditMeshBtn");
        auto* btn_frame   = make_btn(normal_bar, "\xef\x80\x82", tr("Frame Selection (F)"), false);
        auto* btn_grid    = make_btn(normal_bar, "\xef\xa1\x8c", tr("Toggle 3D World Grid"), true);
        auto* btn_markers = make_btn(normal_bar, "\xef\x8f\x85", tr("Toggle Object Markers"), true);
        auto* btn_bounds  = make_btn(normal_bar, "\xef\x89\x88", tr("Toggle Selection Bounds"), true);
        auto* btn_cam_bounds = make_btn(normal_bar, "\xef\x80\xbd", tr("Camera Bounds & Focus Areas"), false);
        btn_cam_bounds->setPopupMode(QToolButton::InstantPopup);
        auto* cam_bounds_menu = new QMenu(btn_cam_bounds);
        btn_cam_bounds->setMenu(cam_bounds_menu);
        auto* btn_cube    = make_btn(normal_bar, "\xef\x86\xb3", tr("Toggle 3D ViewCube"), true);
        auto* btn_light   = make_btn(normal_bar, "\xef\x83\xab", tr("Pro Vanilla Lighting (off: Flat Lighting)"), true, {}, QColor(0xFB, 0xBF, 0x24));
        auto* btn_help    = make_btn(normal_bar, "\xef\x81\x99", tr("Viewport Controls"), false);
        btn_help->setPopupMode(QToolButton::InstantPopup);

        tb_layout->addWidget(btn_mesh);
        tb_layout->addWidget(btn_frame);
        add_sep(tb_layout, normal_bar);
        tb_layout->addWidget(btn_grid);
        tb_layout->addWidget(btn_markers);
        tb_layout->addWidget(btn_bounds);
        tb_layout->addWidget(btn_cam_bounds);
        tb_layout->addWidget(btn_cube);
        tb_layout->addWidget(btn_light);
        tb_layout->addWidget(btn_help);

        // ── Mesh Edit Mode Bar (Option 1: replaces toolbar cleanly during Edit Mesh) ──
        auto* mesh_bar = new QWidget(tb_stack);
        auto* mesh_layout = new QHBoxLayout(mesh_bar);
        mesh_layout->setContentsMargins(6, 3, 6, 3);
        mesh_layout->setSpacing(4);

        auto* mesh_badge = new QLabel(tr("TERRAIN"), mesh_bar);
        mesh_badge->setStyleSheet(
            "background: rgba(56, 189, 248, 0.14); color: #38BDF8; border: 1px solid rgba(56, 189, 248, 0.35); "
            "border-radius: 4px; padding: 2px 6px; font-size: 10px; font-weight: 700; letter-spacing: 0.4px;");
        mesh_badge->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        auto* mesh_verts_lbl = new QLabel(tr("0v"), mesh_bar);
        mesh_verts_lbl->setStyleSheet("color: #94A3B8; font-size: 11px; padding-right: 2px;");
        mesh_verts_lbl->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);

        auto* btn_mesh_move   = make_btn(mesh_bar, "\xef\x81\x87", tr("Move Vertex"), true);
        auto* btn_mesh_insert = make_btn(mesh_bar, "\xef\x81\xa7", tr("Insert Vertex on Edge"), true);
        auto* btn_mesh_delete = make_btn(mesh_bar, "\xef\x8b\xad", tr("Delete Vertex"), true, {}, QColor(0xF8, 0x71, 0x71));

        auto* combo_gen = new QComboBox(mesh_bar);
        combo_gen->addItems({tr("Boulder"), tr("Caver"), tr("Zypher")});
        combo_gen->setItemData(1, tr("Zenith — native Caver ground mesh"), Qt::ToolTipRole);
        combo_gen->setToolTip(tr("Terrain Generator"));
        combo_gen->setSizeAdjustPolicy(QComboBox::AdjustToContents);

        auto* combo_snap = new QComboBox(mesh_bar);
        combo_snap->addItems({tr("Snap Off"), tr("Snap 1"), tr("Snap 5"), tr("Snap 10"), tr("Snap 25")});
        combo_snap->setToolTip(tr("Vertex Grid Snap"));
        combo_snap->setSizeAdjustPolicy(QComboBox::AdjustToContents);

        auto* btn_mesh_undo   = make_btn(mesh_bar, "\xef\x83\xa2", tr("Undo Mesh Edit"), false);
        auto* btn_mesh_redo   = make_btn(mesh_bar, "\xef\x80\x9e", tr("Redo Mesh Edit"), false);
        auto* btn_mesh_apply  = make_btn(mesh_bar, "\xef\x80\x8c", tr("Apply Terrain Mesh Changes"), false, tr("Apply"), Qt::white);
        btn_mesh_apply->setObjectName("MeshApply");
        btn_mesh_apply->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        auto* btn_mesh_cancel = make_btn(mesh_bar, "\xef\x80\x8d", tr("Cancel Terrain Mesh Edit"), false, tr("Cancel"));
        btn_mesh_cancel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

        mesh_layout->addWidget(mesh_badge);
        mesh_layout->addWidget(mesh_verts_lbl);
        add_sep(mesh_layout, mesh_bar);
        mesh_layout->addWidget(btn_mesh_move);
        mesh_layout->addWidget(btn_mesh_insert);
        mesh_layout->addWidget(btn_mesh_delete);
        add_sep(mesh_layout, mesh_bar);
        mesh_layout->addWidget(combo_gen);
        mesh_layout->addWidget(combo_snap);
        mesh_layout->addStretch(1);
        mesh_layout->addWidget(btn_mesh_undo);
        mesh_layout->addWidget(btn_mesh_redo);
        add_sep(mesh_layout, mesh_bar);
        mesh_layout->addWidget(btn_mesh_apply);
        mesh_layout->addWidget(btn_mesh_cancel);

        tb_stack->addWidget(normal_bar);
        tb_stack->addWidget(mesh_bar);

        auto* help_menu = new QMenu(btn_help);
        help_menu->addAction(tr("Right Drag: Look around"))->setEnabled(false);
        help_menu->addAction(tr("Middle Drag: Pan camera"))->setEnabled(false);
        help_menu->addAction(tr("Scroll Wheel: Zoom"))->setEnabled(false);
        help_menu->addAction(tr("WASD + Q/E (Shift Fast): Fly"))->setEnabled(false);
        help_menu->addAction(tr("Ctrl+Click / Drag: Multi-select"))->setEnabled(false);
        help_menu->addAction(tr("Alt+Click: Select Under Cursor"))->setEnabled(false);
        help_menu->addAction(tr("Corner Cube: Click axis to snap view"))->setEnabled(false);
        btn_help->setMenu(help_menu);

        auto* snap_menu = new QMenu(btn_snap);
        btn_snap->setMenu(snap_menu);

        m_sync_viewport_toolbar = [=]() {
#if AEVORA_HAS_RECAVER
            auto* vp = active_native_viewport();
            const bool active = vp && m_3d_stack && m_3d_stack->currentWidget() == vp;
            m_viewport_toolbar->setVisible(active);
            if (!active) return;

            const bool editingMesh = vp->isEditingMesh();
            tb_stack->setCurrentWidget(editingMesh ? mesh_bar : normal_bar);

            if (editingMesh) {
                mesh_verts_lbl->setText(tr("%1v").arg(vp->meshVertexCount()));
                mesh_verts_lbl->setToolTip(tr("%1 vertices").arg(vp->meshVertexCount()));
                const int mtool = vp->meshToolMode();
                btn_mesh_move->setChecked(mtool == 0);
                btn_mesh_insert->setChecked(mtool == 1);
                btn_mesh_delete->setChecked(mtool == 2);

                const QSignalBlocker bGen(combo_gen);
                combo_gen->setCurrentIndex(qBound(0, vp->meshGenerator(), 2));
                combo_gen->setToolTip(combo_gen->currentData(Qt::ToolTipRole).toString());

                const float snapSteps[] = {0.f, 1.f, 5.f, 10.f, 25.f};
                int snapIdx = 0;
                for (int si = 0; si < 5; ++si) {
                    if (std::abs(vp->meshSnap() - snapSteps[si]) < 0.01f) { snapIdx = si; break; }
                }
                const QSignalBlocker bSnap(combo_snap);
                combo_snap->setCurrentIndex(snapIdx);

                btn_mesh_undo->setEnabled(vp->canMeshUndo());
                btn_mesh_redo->setEnabled(vp->canMeshRedo());

                if (m_terrain_inspector && m_inspector_stack && m_mode_tabs->currentIndex() == Tab3D) {
                    m_inspector_stack->setCurrentWidget(m_terrain_inspector);
                    if (m_sync_terrain_inspector) m_sync_terrain_inspector();
                }
                return;
            }

            if (m_inspector_stack && m_terrain_inspector &&
                m_inspector_stack->currentWidget() == m_terrain_inspector &&
                m_active_doc >= 0 && m_active_doc < m_docs.size()) {
                const auto tab = m_native_scenes.constFind(m_docs[m_active_doc].path);
                if (tab != m_native_scenes.cend() && m_mode_tabs->currentIndex() == Tab3D)
                    m_inspector_stack->setCurrentWidget(tab->inspector);
            }

            const bool sim = vp->isSimulating();
            const bool playing = vp->isPlaying();
            btn_play->setChecked(playing);
            btn_play->setText(sim && !playing ? tr("Resume") : tr("Play"));
            btn_pause->setEnabled(playing);
            btn_pause->setChecked(sim && !playing);
            btn_stop->setEnabled(sim);

            const int op = vp->gizmoOp();
            btn_move->setEnabled(!sim);   btn_move->setChecked(op == 0);
            btn_rotate->setEnabled(!sim); btn_rotate->setChecked(op == 1);
            btn_scale->setEnabled(!sim);  btn_scale->setChecked(op == 2);

            const bool local = vp->isGizmoLocal();
            btn_space->setEnabled(!sim);
            btn_space->setChecked(local);
            btn_space->setToolTip(local ? tr("Space: Local (click for World)")
                                        : tr("Space: World (click for Local)"));

            btn_pivot->setEnabled(!sim);
            btn_pivot->setChecked(vp->isPivotCenter());
            btn_snap->setEnabled(!sim);

            btn_mesh->setVisible(!sim && vp->canEditMesh());
            btn_grid->setEnabled(!sim);    btn_grid->setChecked(vp->showGrid());
            btn_markers->setEnabled(!sim); btn_markers->setChecked(vp->showMarkers());
            btn_bounds->setEnabled(!sim);  btn_bounds->setChecked(vp->showBounds());
            btn_cam_bounds->setEnabled(!sim);
            cam_bounds_menu->clear();
            auto* act_scene_bounds = cam_bounds_menu->addAction(tr("Scene Bounds"));
            act_scene_bounds->setCheckable(true);
            act_scene_bounds->setChecked(vp->showSceneBounds());
            connect(act_scene_bounds, &QAction::triggered, this, [vp](bool on) {
                vp->setShowSceneBounds(on);
            });
            auto* act_focus_areas = cam_bounds_menu->addAction(tr("Camera Focus Shapes"));
            act_focus_areas->setCheckable(true);
            act_focus_areas->setChecked(vp->showObjectFocusAreas());
            connect(act_focus_areas, &QAction::triggered, this, [vp](bool on) {
                vp->setShowObjectFocusAreas(on);
            });
            btn_cube->setEnabled(!sim);    btn_cube->setChecked(vp->showViewCube());
            btn_light->setChecked(vp->gameLighting());

            snap_menu->clear();
            auto* act_snap_t = snap_menu->addAction(tr("Snap Translation (%1)").arg(vp->snapGridStep(), 0, 'f', 0));
            act_snap_t->setCheckable(true);
            act_snap_t->setChecked(vp->snapTranslate());
            connect(act_snap_t, &QAction::triggered, this, [vp](bool on) {
                vp->setSnapTranslate(on, vp->snapGridStep());
            });
            auto* grid_sub = snap_menu->addMenu(tr("Grid Step"));
            for (float s : {1.0f, 5.0f, 10.0f, 25.0f, 50.0f}) {
                auto* a = grid_sub->addAction(QString::number(static_cast<int>(s)));
                a->setCheckable(true);
                a->setChecked(std::abs(vp->snapGridStep() - s) < 0.1f);
                connect(a, &QAction::triggered, this, [vp, s]() { vp->setSnapTranslate(true, s); });
            }
            snap_menu->addSeparator();
            auto* act_snap_r = snap_menu->addAction(tr("Snap Rotation (%1 deg)").arg(vp->snapDegrees(), 0, 'f', 0));
            act_snap_r->setCheckable(true);
            act_snap_r->setChecked(vp->snapRotation());
            connect(act_snap_r, &QAction::triggered, this, [vp](bool on) {
                vp->setSnapRotation(on, vp->snapDegrees());
            });
            auto* deg_sub = snap_menu->addMenu(tr("Rotation Step"));
            for (float d : {5.0f, 15.0f, 30.0f, 45.0f, 90.0f}) {
                auto* a = deg_sub->addAction(QString("%1 deg").arg(static_cast<int>(d)));
                a->setCheckable(true);
                a->setChecked(std::abs(vp->snapDegrees() - d) < 0.1f);
                connect(a, &QAction::triggered, this, [vp, d]() { vp->setSnapRotation(true, d); });
            }
            snap_menu->addSeparator();
            auto* axes_sub = snap_menu->addMenu(tr("Rotation Axes"));
            const char* axNames[] = {"All Axes", "X Axis", "Y Axis", "Z Axis"};
            for (int m = 0; m < 4; ++m) {
                auto* a = axes_sub->addAction(tr(axNames[m]));
                a->setCheckable(true);
                a->setChecked(vp->rotationAxisMask() == m);
                connect(a, &QAction::triggered, this, [vp, m]() { vp->setRotationAxisMask(m); });
            }
#else
            m_viewport_toolbar->setVisible(false);
#endif
        };

#if AEVORA_HAS_RECAVER
        connect(btn_move,   &QToolButton::clicked, this, [this] { if (auto* vp = active_native_viewport()) vp->setGizmoOp(0); });
        connect(btn_rotate, &QToolButton::clicked, this, [this] { if (auto* vp = active_native_viewport()) vp->setGizmoOp(1); });
        connect(btn_scale,  &QToolButton::clicked, this, [this] { if (auto* vp = active_native_viewport()) vp->setGizmoOp(2); });
        connect(btn_space,  &QToolButton::clicked, this, [this](bool on) { if (auto* vp = active_native_viewport()) vp->setGizmoLocal(on); });
        connect(btn_pivot,  &QToolButton::clicked, this, [this](bool on) { if (auto* vp = active_native_viewport()) vp->setPivotCenter(on); });
        connect(btn_play,   &QToolButton::clicked, this, [this] { if (auto* vp = active_native_viewport()) vp->play(); });
        connect(btn_pause,  &QToolButton::clicked, this, [this] { if (auto* vp = active_native_viewport()) vp->pause(); });
        connect(btn_stop,   &QToolButton::clicked, this, [this] { if (auto* vp = active_native_viewport()) vp->stop(); });
        connect(btn_mesh,   &QToolButton::clicked, this, [this] { if (auto* vp = active_native_viewport()) vp->beginMeshEdit(); });
        connect(btn_frame,  &QToolButton::clicked, this, [this] { if (auto* vp = active_native_viewport()) vp->frameScene(); });
        connect(btn_grid,   &QToolButton::clicked, this, [this](bool on) { if (auto* vp = active_native_viewport()) vp->setShowGrid(on); });
        connect(btn_markers,&QToolButton::clicked, this, [this](bool on) { if (auto* vp = active_native_viewport()) vp->setShowMarkers(on); });
        connect(btn_bounds, &QToolButton::clicked, this, [this](bool on) { if (auto* vp = active_native_viewport()) vp->setShowBounds(on); });
        connect(btn_cube,   &QToolButton::clicked, this, [this](bool on) { if (auto* vp = active_native_viewport()) vp->setShowViewCube(on); });
        connect(btn_light,  &QToolButton::clicked, this, [this](bool on) { if (auto* vp = active_native_viewport()) vp->setGameLighting(on); });
        connect(btn_mesh_move,   &QToolButton::clicked, this, [this] { if (auto* vp = active_native_viewport()) vp->setMeshToolMode(0); });
        connect(btn_mesh_insert, &QToolButton::clicked, this, [this] { if (auto* vp = active_native_viewport()) vp->setMeshToolMode(1); });
        connect(btn_mesh_delete, &QToolButton::clicked, this, [this] { if (auto* vp = active_native_viewport()) vp->setMeshToolMode(2); });
        connect(combo_gen, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
            if (auto* vp = active_native_viewport()) vp->setMeshGenerator(idx);
        });
        connect(combo_snap, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
            const float snapSteps[] = {0.f, 1.f, 5.f, 10.f, 25.f};
            if (auto* vp = active_native_viewport(); vp && idx >= 0 && idx < 5)
                vp->setMeshSnap(snapSteps[idx]);
        });
        connect(btn_mesh_undo,   &QToolButton::clicked, this, [this] { if (auto* vp = active_native_viewport()) vp->undoMeshEdit(); });
        connect(btn_mesh_redo,   &QToolButton::clicked, this, [this] { if (auto* vp = active_native_viewport()) vp->redoMeshEdit(); });
        connect(btn_mesh_apply,  &QToolButton::clicked, this, [this] { if (auto* vp = active_native_viewport()) vp->applyMeshEdit(); });
        connect(btn_mesh_cancel, &QToolButton::clicked, this, [this] { if (auto* vp = active_native_viewport()) vp->cancelMeshEdit(); });
#endif

        m_viewport_toolbar->setVisible(false);
        layout->addWidget(m_viewport_toolbar);

        m_3d_stack = new QStackedWidget(page_3d);
        m_3d_notice = new QLabel(page_3d);
        m_3d_notice->setAlignment(Qt::AlignCenter);
        m_3d_notice->setWordWrap(true);
        m_3d_notice->setProperty("role", "workspaceNotice");
        m_3d_stack->addWidget(m_viewport_3d);   // StackView
        m_3d_stack->addWidget(m_3d_notice);     // StackNotice
#if AEVORA_HAS_RECAVER
        m_3d_stack->addWidget(m_recaver_model_viewport);
#endif
        layout->addWidget(m_3d_stack, 1);
    }
    m_mode_tabs->addTab(page_3d, tr("Scene"));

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
        m_ide_notice->setProperty("role", "workspaceNotice");
        m_ide_stack->addWidget(m_script_ide);   // StackView
        m_ide_stack->addWidget(m_ide_notice);   // StackNotice
        layout->addWidget(m_ide_stack, 1);

        auto* bottom_bar = new QWidget(page_ide);
        bottom_bar->setObjectName("SourceStatusBar");
        auto* bar_layout = new QHBoxLayout(bottom_bar);
        bar_layout->setContentsMargins(8, 2, 10, 2);
        bar_layout->setSpacing(12);

        m_ide_status = new QLabel("No file open", bottom_bar);
        m_ide_status->setProperty("role", "muted");
        bar_layout->addWidget(m_ide_status, 1);

        m_filerift_toggle = new QCheckBox("FileRift: Encode to Binary on Save", bottom_bar);
        m_filerift_toggle->setChecked(true);
        m_filerift_toggle->setCursor(Qt::PointingHandCursor);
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
    m_mode_tabs->addTab(page_ide, tr("Source"));

    m_texture_viewer = new ruby::panels::TextureViewerPanel(m_central);
    auto* page_texture = new QWidget(m_central);
    {
        auto* layout = new QVBoxLayout(page_texture);
        layout->setContentsMargins(0, 0, 0, 0);
        m_tex_stack = new QStackedWidget(page_texture);
        m_tex_notice = new QLabel(page_texture);
        m_tex_notice->setAlignment(Qt::AlignCenter);
        m_tex_notice->setWordWrap(true);
        m_tex_notice->setProperty("role", "workspaceNotice");
        m_tex_stack->addWidget(m_texture_viewer); // StackView
        m_tex_stack->addWidget(m_tex_notice);     // StackNotice
        layout->addWidget(m_tex_stack);
    }
    m_mode_tabs->addTab(page_texture, tr("Image"));

    // Authoring tools become a full central page (not a cramped dock).
    m_tools = new ruby::tools::RubyToolsWorkspace(m_central);
#if AEVORA_HAS_RECAVER
    m_tools->set_terrain_session_provider([this]() -> Caver::Editor::EditorSession* {
        if (auto* viewport = active_native_viewport()) return viewport->editorSession();
        return nullptr;
    });
#endif
    m_mode_tabs->addTab(m_tools, tr("Tools"));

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
        m_audio_notice->setProperty("role", "workspaceNotice");
        m_audio_stack->addWidget(m_audio_viewer); // StackView
        m_audio_stack->addWidget(m_audio_notice); // StackNotice
        layout->addWidget(m_audio_stack);
    }
    m_mode_tabs->addTab(page_audio, tr("Audio"));
    // Decode results feed the status bar / console.
    connect(m_audio_viewer, &ruby::panels::AudioViewerPanel::loadFinished,
            this, [this](const QString& path, bool ok, const QString& detail) {
                if (m_active_doc < 0 || m_active_doc >= m_docs.size() ||
                    m_docs[m_active_doc].path != path) return;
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
        m_graph_notice->setProperty("role", "workspaceNotice");
        m_graph_stack->addWidget(m_graph_canvas); // StackView
        m_graph_stack->addWidget(m_graph_notice); // StackNotice
        layout->addWidget(m_graph_stack);
    }
    m_mode_tabs->addTab(page_graph, tr("Graph"));

    // Level Map (Scmap Editor)
    m_scmap_view = new ScmapEditorView(m_central);
    m_mode_tabs->addTab(m_scmap_view, tr("Map"));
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
    connect(m_idle_widget, &ruby::editor::StudioIdleWidget::openFolderRequested,
            this, &RubyMainWindow::onOpenFolder);
    connect(m_idle_widget, &ruby::editor::StudioIdleWidget::searchEverywhereRequested,
            this, &RubyMainWindow::onSearchEverywhere);
    connect(m_idle_widget, &ruby::editor::StudioIdleWidget::openRecentProjectRequested,
            this, &RubyMainWindow::onOpenRecentProject);
    central_layout->addWidget(m_central_stack, 1);
    setCentralWidget(m_central);

    connect(m_doc_tabs, &QTabBar::tabMoved, this, [this](int from, int to) {
        const QString active = m_active_doc >= 0 && m_active_doc < m_docs.size()
            ? m_docs[m_active_doc].path : QString();
        m_docs.move(from, to);
        if (!active.isEmpty()) m_active_doc = find_document(active);
    });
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
#if AEVORA_HAS_RECAVER
                    const auto native = m_native_scenes.constFind(path);
                    if (native != m_native_scenes.cend() && native->edited) return;
#endif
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
    m_add_object_act->setShortcutContext(Qt::WindowShortcut);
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
    m_title_bar = new ruby::editor::RubyTitleBar(this, menu_bar);
    connect(m_title_bar, &ruby::editor::RubyTitleBar::searchRequested, this, &RubyMainWindow::onSearchEverywhere);
    connect(m_title_bar, &ruby::editor::RubyTitleBar::addObjectRequested, this, &RubyMainWindow::onAddObject);
    connect(m_title_bar, &ruby::editor::RubyTitleBar::launchGameRequested, this, &RubyMainWindow::onLaunchGame);
    connect(m_title_bar, &ruby::editor::RubyTitleBar::stopRequested, this, &RubyMainWindow::onStopReCaver);
    top_toolbar->addWidget(m_title_bar);

    // ── Workspace status ──
    m_status_label = new QLabel(this);
    m_status_label->setObjectName("BottomStatusLabel");
    m_status_label->setTextFormat(Qt::PlainText);
    m_status_label->setText(tr("Ready"));
    m_status_label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    statusBar()->addWidget(m_status_label, 1);
    statusBar()->setSizeGripEnabled(true);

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
    connect(sc_close_all, &QShortcut::activated, this, [this]() { close_all_documents(true); });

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

    auto* sc_find = new QShortcut(QKeySequence::Find, this);
    connect(sc_find, &QShortcut::activated, this, [this]() {
        if (m_mode_tabs->currentIndex() == TabIDE) {
            m_script_ide->toggle_find_bar();
            return;
        }
#if AEVORA_HAS_RECAVER
        if (active_native_viewport()) {
            onJumpToObject();
            return;
        }
#endif
        if (m_scene_hierarchy) m_scene_hierarchy->focus_search();
    });

    for (int mode = Tab3D; mode <= TabGameData; ++mode) {
        auto* shortcut = new QShortcut(QKeySequence(Qt::ALT | (Qt::Key_1 + mode)), this);
        connect(shortcut, &QShortcut::activated, this, [this, mode] {
            if (m_mode_tabs->isTabVisible(mode)) m_mode_tabs->setCurrentIndex(mode);
        });
    }

    setup_dock_panels();

    // Keep enough space for the viewport toolbar when the side docks are resized.
    m_central->setMinimumSize(180, 120);
    m_mode_tabs->setMinimumSize(180, 120);

    auto* viewMenu = menu_bar->findChild<QMenu*>("WorkspaceViewMenu", Qt::FindDirectChildrenOnly);
    setup_workspace_navigation(viewMenu);
    build_panels_menu(viewMenu);

    QSettings settings;
    restoreGeometry(settings.value("ruby_gg/windowGeometry").toByteArray());
    if (!restoreState(settings.value("ruby_gg/workspaceLayoutV4").toByteArray()))
        reset_panel_layout();

    setAcceptDrops(true);

    // Connect model loading to inspector
    connect(m_viewport_3d, &ruby::viewport::Viewport3DWidget::modelLoaded,
            this, &RubyMainWindow::onModelLoaded);
#if AEVORA_HAS_RECAVER
    connect(m_recaver_model_viewport, &RecaverModelViewport::modelLoaded,
            this, &RubyMainWindow::onModelLoaded);
    connect(m_recaver_model_viewport, &RecaverModelViewport::errorOccurred, this,
            [](const QString& message) { ruby::core::ProjectContext::instance().set_status(message); });
#endif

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

    set_status_indication("Ruby Studio Ready.", "#94a3b8", 4000);
    if (ProjectManager::instance().has_project()) {
        ruby::core::ProjectContext::instance().set_project_dir(workspace_root().toStdString());
        load_project_session();
    }
    sync_views();
}

RubyMainWindow::~RubyMainWindow() {
    disconnect(m_undo_stack_conn);
    save_project_session();
    QSettings settings;
    settings.setValue("ruby_gg/windowGeometry", saveGeometry());
    settings.setValue("ruby_gg/workspaceLayoutV4", m_focused_workspace_state.isEmpty() ? saveState() : m_focused_workspace_state);
    if (m_recaver_process) disconnect(m_recaver_process, nullptr, this, nullptr);
    delete m_recaver_process;
#if AEVORA_HAS_RECAVER
    m_runtime_panel->setViewport(nullptr);
    for (auto& tab : m_native_scenes) {
        delete tab.inspector;
        delete tab.viewport;
    }
#endif
}

void RubyMainWindow::closeEvent(QCloseEvent* event) {
    snapshot_active_script();
    for (int i = 0; i < m_docs.size(); ++i) {
        const QString path = m_docs[i].path;
        if (!m_dirty_scripts.contains(path)) continue;
        const auto choice = QMessageBox::question(this, tr("Unsaved changes"),
            tr("Save changes to %1 before closing?").arg(QFileInfo(path).fileName()),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        if (choice == QMessageBox::Save) {
            m_doc_tabs->setCurrentIndex(i);
            onSaveFile();
        }
        if (choice == QMessageBox::Cancel || (choice == QMessageBox::Save && m_dirty_scripts.contains(path))) {
            event->ignore();
            return;
        }
    }
#if AEVORA_HAS_RECAVER
    if (m_model_sketch) {
        for (const auto& doc : m_docs) {
            if (!m_model_sketch->finish(doc.path)) {
                event->ignore();
                return;
            }
        }
    }
#endif
    save_project_session();
    QMainWindow::closeEvent(event);
}

void RubyMainWindow::setup_menus(QMenuBar* menu_bar) {
    if (!menu_bar) return;
    auto* file_menu = menu_bar->addMenu("&File");
    auto* new_proj_act = file_menu->addAction("&New Mod Project...", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_P), this, &RubyMainWindow::onNewProject);
    new_proj_act->setToolTip("Create a new Swordigo mod project (Ctrl+Shift+P)");
#if AEVORA_HAS_RECAVER
    file_menu->addAction(tr("New WorldMesh…"), this, [this] {
        const auto resources = ProjectManager::resource_directory(workspace_root());
        const auto path = ModelSketchPanel::createWorldMesh(this, resources.isEmpty() ? workspace_root() : resources);
        if (!path.isEmpty()) open_document(path);
    });
#endif
    auto* new_file_act = file_menu->addAction("New &File...", QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_N), this, [this]() { onNewFile(); });
    new_file_act->setToolTip("Create a new game asset or script (Ctrl+Alt+N)");
    file_menu->addAction(m_add_object_act);
    file_menu->addAction("&Open Mod Project...", QKeySequence(Qt::CTRL | Qt::Key_O), this, &RubyMainWindow::onOpenProject);
    file_menu->addAction(tr("Open &Folder…"), this, &RubyMainWindow::onOpenFolder);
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
#if AEVORA_HAS_RECAVER
    m_add_model_act = edit_menu->addAction(tr("Add &Model…"), this, &RubyMainWindow::onAddModel);
    m_add_model_collision_act = edit_menu->addAction(tr("Add Collision"),
        QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_D), this, &RubyMainWindow::onAddModelCollision);
#endif
    edit_menu->addAction("&Duplicate Object", QKeySequence(Qt::CTRL | Qt::Key_D), this, &RubyMainWindow::onDuplicate);
    edit_menu->addAction("&Delete", QKeySequence::Delete, this, &RubyMainWindow::onDelete);
    edit_menu->addSeparator();
    edit_menu->addAction("Scene &Library Imports…", this, &RubyMainWindow::open_scene_imports_dialog);
    edit_menu->addAction(m_jump_to_object_act);
    edit_menu->addAction("Select &All", QKeySequence::SelectAll, this, &RubyMainWindow::onSelectAll);

    auto* proj_menu = menu_bar->addMenu("&Project");
    proj_menu->addAction("&New Mod Project...", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_P), this, &RubyMainWindow::onNewProject);
    proj_menu->addAction("&Open Mod Project...", QKeySequence(Qt::CTRL | Qt::Key_O), this, &RubyMainWindow::onOpenProject);
    proj_menu->addAction(tr("Add Folder as Project…"), this, &RubyMainWindow::onAddFolderProject);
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

    auto* foldersMenu = proj_menu->addMenu(tr("Recent Folders"));
    connect(foldersMenu, &QMenu::aboutToShow, this, [this, foldersMenu] {
        foldersMenu->clear();
        for (const auto& path : ProjectManager::instance().recent_folders())
            foldersMenu->addAction(QDir::toNativeSeparators(path), this, [this, path] { open_folder_workspace(path); });
        if (foldersMenu->isEmpty())
            foldersMenu->addAction(tr("No Recent Folders"))->setEnabled(false);
    });

    proj_menu->addAction(tr("&Close Workspace"), this, &RubyMainWindow::onCloseProject);
    proj_menu->addSeparator();
    proj_menu->addAction(act_proj_struct);
    proj_menu->addAction(m_search_everywhere_act);
    proj_menu->addSeparator();
    proj_menu->addAction("&Delete Mod Project...", this, &RubyMainWindow::onDeleteModProject);

    auto* run_menu = menu_bar->addMenu("&Run");
    run_menu->addAction(tr("&Launch Game"), QKeySequence(Qt::Key_F5), this, &RubyMainWindow::onLaunchGame);
    run_menu->addAction(tr("Launch ReCaver &Standalone"), QKeySequence(Qt::CTRL | Qt::Key_F5), this, &RubyMainWindow::onLaunchReCaverStandalone);
    run_menu->addAction(tr("&Stop ReCaver"), QKeySequence(Qt::SHIFT | Qt::Key_F5), this, &RubyMainWindow::onStopReCaver);
    run_menu->addSeparator();
    run_menu->addAction(tr("ReCaver &Executable…"), this, &RubyMainWindow::onConfigureReCaverPath);
    run_menu->addAction(tr("Game &Assets…"), this, [this] {
        auto& projects = ProjectManager::instance();
        const QString directory = QFileDialog::getExistingDirectory(this, tr("Choose ReCaver game assets"),
                                                                     projects.vanilla_resources_dir());
        if (directory.isEmpty()) return;
        if (!projects.set_game_resources(directory)) {
            QMessageBox::warning(this, tr("Game assets"), tr("Choose a ReCaver installation or its assets/resources folder."));
            return;
        }
        set_status_indication(tr("Game assets set to %1. Reopen scenes to use this folder.").arg(projects.vanilla_resources_dir()),
                              "#4ade80", 6000);
    });
    run_menu->addSeparator();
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
    view_menu->setObjectName("WorkspaceViewMenu");
    view_menu->addAction(tr("Frame 3D View"), QKeySequence(Qt::Key_F), this, [this] {
#if AEVORA_HAS_RECAVER
        if (auto* viewport = active_native_viewport()) {
            viewport->frameScene();
            return;
        }
        if (m_recaver_model_viewport && m_3d_stack &&
            m_3d_stack->currentWidget() == m_recaver_model_viewport) {
            m_recaver_model_viewport->resetCamera();
            return;
        }
#endif
        m_viewport_3d->reset_camera();
    });
    auto* act_effects = view_menu->addAction("In-Game Dynamic Effects (Water, Particles, Portals)", QKeySequence(Qt::Key_P), [this]() {
        m_viewport_3d->set_render_effects(!m_viewport_3d->render_effects());
    });
    act_effects->setCheckable(true);
    act_effects->setChecked(m_viewport_3d->render_effects());
#if AEVORA_HAS_RECAVER
    auto* meshLod = view_menu->addAction(tr("Preview Mesh LOD"));
    meshLod->setCheckable(true);
    meshLod->setChecked(QSettings().value("ruby/studio/meshLodPreview", false).toBool());
    connect(meshLod, &QAction::toggled, this, [this](bool enabled) {
        QSettings().setValue("ruby/studio/meshLodPreview", enabled);
        m_recaver_model_viewport->setMeshLodPreview(enabled);
        for (auto& tab : m_native_scenes)
            tab.viewport->setMeshLodPreview(enabled);
    });
#endif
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

    auto* filerift_menu = menu_bar->addMenu("&FileRift");
    filerift_menu->addAction("Decode Binary Protobuf to Markup", [this]() {
        if (m_script_ide->decode_current_binary()) {
            ruby::core::ProjectContext::instance().set_status("Decoded binary file to FileRift markup.");
        } else {
            ruby::core::ProjectContext::instance().set_status("Failed to decode binary file.");
        }
    });
    filerift_menu->addAction(tr("Format FileRift Source"), [this]() {
        QString error;
        if (!m_script_ide->format_filerift(error))
            QMessageBox::warning(this, tr("FileRift formatting"), error);
    });
    filerift_menu->addAction(tr("View Raw Protobuf…"), [this]() {
        try {
            const auto source = m_script_ide->full_text().toStdString();
            auto type = m_script_ide->current_filerift_type().toStdString();
            if (type.empty())
                type = ruby::filerift::DetectDocumentType(
                    m_script_ide->current_file_path().toStdString(), source.substr(0, 2048));
            if (type.empty())
                throw std::runtime_error("Open a FileRift asset first.");
            const auto bytes = ruby::filerift::EncodeDocument(source, type);
            QDialog dialog(this);
            dialog.setWindowTitle(tr("Raw Protobuf"));
            dialog.resize(880, 600);
            auto* layout = new QVBoxLayout(&dialog);
            auto* view = new ruby::editor::ScriptIDEWidget(&dialog);
            view->load_buffer(QString::fromStdString(ruby::filerift::RawProtobuf(bytes, type)), {}, {});
            view->setReadOnly(true);
            layout->addWidget(view);
            dialog.exec();
        } catch (const std::exception& e) {
            QMessageBox::warning(this, tr("Raw Protobuf"), QString::fromUtf8(e.what()));
        }
    });
    filerift_menu->addAction("Export FileRift Markdown…", [this]() {
        if (m_active_doc < 0 || m_active_doc >= m_docs.size()) return;
        const auto path = m_docs[m_active_doc].path;
        auto type = ruby::filerift::DetectDocumentType(path.toStdString());
        if (type.empty() && m_script_ide->current_file_path() == path)
            type = m_script_ide->current_filerift_type().toStdString();
        try {
            std::string markup;
            if (m_script_ide->current_file_path() == path)
                markup = m_script_ide->full_text().toStdString();
            if ((ruby::filerift::IsNativeDocument(markup, type) || ruby::filerift::HasLegacyBanner(markup)) && scene_has_user_text_edits(path)) {
                ruby::filerift::EncodeDocument(markup, type);
            } else {
                QByteArray bytes;
#if AEVORA_HAS_RECAVER
                const auto tab = m_native_scenes.constFind(path);
                if (tab != m_native_scenes.cend())
                    bytes = tab->viewport->sceneBytes();
#endif
                if (bytes.isEmpty()) {
                    QFile file(path);
                    if (!file.open(QIODevice::ReadOnly))
                        throw std::runtime_error(file.errorString().toStdString());
                    bytes = file.readAll();
                }
                const auto raw = bytes.toStdString();
                if (ruby::filerift::HasDocumentBanner(raw)) {
                    if (markup.empty() || m_script_ide->current_file_path() != path) markup = raw;
                    ruby::filerift::EncodeDocument(markup, type);
                } else if (!markup.empty() && m_script_ide->current_file_path() == path &&
                           (ruby::filerift::IsSourcePath(path.toStdString()) ||
                            m_script_ide->document()->isModified())) {
                    ruby::filerift::EncodeDocument(markup, type);
                } else {
                    if (type.empty())
                        throw std::runtime_error("Select a FileRift asset or a FileRift Markdown document.");
                    markup = ruby::filerift::DecodeDocument(raw, type);
                }
            }
            auto target = QFileDialog::getSaveFileName(this, tr("Export FileRift Markdown"),
                path + ".filerift.md", tr("FileRift Markdown (*.md)"));
            if (target.isEmpty()) return;
            if (QFileInfo(target).suffix().compare("md", Qt::CaseInsensitive) != 0) target += ".md";
            QSaveFile output(target);
            const auto data = QByteArray::fromStdString(ruby::filerift::MarkdownForSource(markup, type));
            if (!output.open(QIODevice::WriteOnly) || output.write(data) != data.size() || !output.commit())
                throw std::runtime_error(output.errorString().toStdString());
            set_status_indication(tr("Exported %1").arg(QFileInfo(target).fileName()), "#38bdf8", 4000);
        } catch (const std::exception& e) {
            QMessageBox::warning(this, tr("FileRift export"), QString::fromUtf8(e.what()));
        }
    });
    filerift_menu->addAction("Save FileRift as Binary…", [this]() {
        if (m_active_doc < 0 || m_active_doc >= m_docs.size()) return;
        const auto path = m_docs[m_active_doc].path;
        if (m_script_ide->current_file_path() != path) return;
        if (!filerift_type_for_path(path).isEmpty()) {
            onSaveFile();
            return;
        }
        const auto markup = m_script_ide->full_text().toStdString();
        auto type = m_script_ide->current_filerift_type().toStdString();
        if (type.empty())
            type = ruby::filerift::DetectDocumentType(path.toStdString(), markup.substr(0, 2048));
        if (type.empty()) {
            set_status_indication(tr("Open a typed FileRift document to save it as binary."), "#f87171", 4000);
            return;
        }
        try {
            const auto bytes = ruby::filerift::EncodeDocument(markup, type);
            if (bytes.empty() || ruby::filerift::DecodeDocument(bytes, type).empty())
                throw std::runtime_error("FileRift could not validate the output binary.");
            const auto extension = QString::fromStdString(type);
            auto target = QFileDialog::getSaveFileName(this, tr("Save FileRift as Binary"),
                QFileInfo(path).absolutePath() + "/" + QFileInfo(path).baseName() + "." + extension,
                tr("FileRift binary (*.%1)").arg(extension));
            if (target.isEmpty()) return;
            if (QFileInfo(target).suffix().isEmpty()) target += "." + extension;
            if (filerift_type_for_path(target) != extension)
                throw std::runtime_error("The output extension does not match the FileRift schema.");
            QSaveFile output(target);
            const auto data = QByteArray::fromStdString(bytes);
            if (!output.open(QIODevice::WriteOnly) || output.write(data) != data.size() || !output.commit())
                throw std::runtime_error(output.errorString().toStdString());
            set_status_indication(tr("Saved %1").arg(QFileInfo(target).fileName()), "#38bdf8", 4000);
        } catch (const std::exception& e) {
            QMessageBox::warning(this, tr("FileRift import"), QString::fromUtf8(e.what()));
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
#ifdef CAVER_NAVIGATION_BAKER
    tools_menu->addAction(tr("Bake 3D Navigation…"), this, [this] {
        auto* viewport = active_native_viewport();
        auto* session = viewport ? viewport->editorSession() : nullptr;
        auto* scene = session ? session->GetScene() : nullptr;
        if (!scene || !scene->Is3DSession() || m_active_doc < 0 || m_active_doc >= m_docs.size()) {
            QMessageBox::information(this, tr("Bake 3D Navigation"), tr("Open a native 3D scene first."));
            return;
        }
        const QFileInfo source(m_docs[m_active_doc].path);
        const QString suggested = source.dir().filePath(source.completeBaseName() + ".nav3d");
        const QString output = QFileDialog::getSaveFileName(this, tr("Bake 3D Navigation"), suggested,
                                                            tr("Navigation regions (*.nav3d)"));
        if (output.isEmpty())
            return;
        auto* world = scene->GetOrCreateWorld3DSession();
        auto geometry = world->CaptureNavigationGeometry();
        auto* job = new QFutureWatcher<QString>(this);
        connect(job, &QFutureWatcher<QString>::finished, this, [this, job, output] {
            const auto error = job->result();
            job->deleteLater();
            if (!error.isEmpty())
                QMessageBox::warning(this, tr("Bake 3D Navigation"), error);
            else {
                set_status_indication(tr("Baked %1. Reopen the scene to load it.").arg(QFileInfo(output).fileName()),
                                      "#4ade80", 7000);
                if (m_asset_browser)
                    m_asset_browser->refresh_now();
            }
        });
        job->setFuture(QtConcurrent::run([geometry = std::move(geometry), output]() -> QString {
            std::string error;
            auto bytes = Caver::BakeNavigation3D(geometry, {24, 72, 8, 45}, 10, 3, error);
            if (bytes.empty() && error == "Navigation voxel budget exceeded.")
                bytes = Caver::BakeNavigation3D(geometry, {24, 72, 8, 45}, 20, 3, error);
            if (bytes.empty())
                return QString::fromStdString(error);
            QSaveFile file(output);
            if (!file.open(QIODevice::WriteOnly) ||
                file.write(reinterpret_cast<const char*>(bytes.data()), qint64(bytes.size())) != qint64(bytes.size()) ||
                !file.commit())
                return file.errorString();
            return {};
        }));
    });
#endif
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

void RubyMainWindow::setup_dock_panels() {
    m_asset_dock = new QDockWidget(tr("Asset Browser"), this);
    m_asset_dock->setObjectName("AssetBrowserDock");
    m_asset_dock->setAccessibleName(tr("Asset Browser"));

    m_asset_browser = new ruby::panels::AssetBrowserPanel(m_asset_dock);
    m_asset_dock->setWidget(m_asset_browser);
    addDockWidget(Qt::LeftDockWidgetArea, m_asset_dock);

    connect(m_asset_browser, &ruby::panels::AssetBrowserPanel::fileSelected,
            this, &RubyMainWindow::onFileSelectedInBrowser);
    connect(m_asset_browser, &ruby::panels::AssetBrowserPanel::openFolderWorkspaceRequested,
            this, &RubyMainWindow::open_folder_workspace);
    connect(m_asset_browser, &ruby::panels::AssetBrowserPanel::newFileRequested,
            this, &RubyMainWindow::onNewFile);
    connect(m_asset_browser, &ruby::panels::AssetBrowserPanel::importAssetsRequested,
            this, &RubyMainWindow::onImportResources);
    connect(m_asset_browser, &ruby::panels::AssetBrowserPanel::blenderRequested,
            this, &RubyMainWindow::openModelInBlender);
#if AEVORA_HAS_RECAVER
    connect(m_asset_browser, &ruby::panels::AssetBrowserPanel::optimizeModelRequested,
            this, &RubyMainWindow::optimizeModelForRuntime);
#endif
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

        if (find_document(path) >= 0) return;
        if (!QFile::remove(path)) {
            set_status_indication(tr("Could not delete %1.").arg(QFileInfo(path).fileName()), "#EF4444", 5000);
            return;
        }

        ruby::core::ProjectContext::instance().set_status("Deleted: " + QFileInfo(path).fileName(), 3000);
        if (m_asset_browser) m_asset_browser->refresh_now();
    });

    m_scene_dock = new QDockWidget(tr("Scene Outliner"), this);
    m_scene_dock->setObjectName("SceneOutlinerDock");
    m_scene_dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_scene_hierarchy = new ruby::panels::SceneHierarchyPanel(m_scene_dock);

    m_inspector_dock = new QDockWidget(tr("Inspector"), this);
    m_inspector_dock->setObjectName("SceneInspectorDock");
    m_inspector_dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_inspector = new ruby::panels::InspectorPanel(m_inspector_dock);
#if AEVORA_HAS_RECAVER
    m_outliner_stack = new QStackedWidget(m_scene_dock);
    auto* outlinerHint = new QLabel(tr("Open a scene to browse its objects."), m_outliner_stack);
    outlinerHint->setAlignment(Qt::AlignCenter);
    outlinerHint->setWordWrap(true);
    m_outliner_stack->addWidget(outlinerHint);
    m_scene_hierarchy->hide();
    m_scene_dock->setWidget(m_outliner_stack);

    m_inspector_stack = new QStackedWidget(m_inspector_dock);
    auto* inspectorHint = new QLabel(tr("Open a scene or sketch a model to inspect its properties."),
                                    m_inspector_stack);
    inspectorHint->setAlignment(Qt::AlignCenter);
    inspectorHint->setWordWrap(true);
    m_inspector_stack->addWidget(inspectorHint);
    m_inspector->hide();
    m_model_sketch = new ModelSketchPanel(m_recaver_model_viewport, m_inspector_stack);
    m_inspector_stack->addWidget(m_model_sketch);
    connect(m_model_sketch, &ModelSketchPanel::blenderRequested, this, &RubyMainWindow::openModelInBlender);
    connect(m_model_sketch, &ModelSketchPanel::changed, this, &RubyMainWindow::refresh_tab_labels);
    connect(m_model_sketch, &ModelSketchPanel::assetSaved, this, [this](const QString& path) {
        if (QFileInfo(path).suffix().compare(QStringLiteral("glb"), Qt::CaseInsensitive) != 0) return;
        for (auto& tab : m_native_scenes) tab.refreshAssets = true;
    });


    // ── Contextual Terrain Outline Inspector (Option 1) ───────────────────────
    m_terrain_inspector = new QWidget(m_inspector_stack);
    auto* ti_layout = new QVBoxLayout(m_terrain_inspector);
    ti_layout->setContentsMargins(10, 10, 10, 10);
    ti_layout->setSpacing(10);

    auto* ti_header = new QLabel(tr("Terrain Outline"), m_terrain_inspector);
    ti_header->setStyleSheet("font-size: 13px; font-weight: 700; color: #F1F5F9;");
    auto* ti_sub = new QLabel(tr("Drag vertices in the viewport or edit coordinates below."), m_terrain_inspector);
    ti_sub->setWordWrap(true);
    ti_sub->setStyleSheet("font-size: 11px; color: #94A3B8;");
    ti_layout->addWidget(ti_header);
    ti_layout->addWidget(ti_sub);

    auto* terrainTabs = new QTabWidget(m_terrain_inspector);
    auto* outlinePage = new QWidget(terrainTabs);
    auto* outlineLayout = new QVBoxLayout(outlinePage);
    outlineLayout->setContentsMargins(0, 8, 0, 0);
    auto* recipePage = new QWidget(terrainTabs);
    auto* recipeLayout = new QVBoxLayout(recipePage);
    auto* recipeRows = new QListWidget(recipePage);
    recipeRows->setWordWrap(true);
    recipeRows->setSelectionMode(QAbstractItemView::NoSelection);
    recipeLayout->addWidget(recipeRows);
    auto* recipeHint = new QLabel(tr("Apply or cancel the outline edit to change the Generator and Texture Mapping settings in the object inspector. When both hat offsets are present, Caver uses the second field as the first offset."), recipePage);
    recipeHint->setWordWrap(true);
    recipeLayout->addWidget(recipeHint);
    terrainTabs->addTab(outlinePage, tr("Outline"));
    terrainTabs->addTab(recipePage, tr("Recipe"));
    ti_layout->addWidget(terrainTabs, 1);

    auto* materialOverlay = new QCheckBox(tr("Materials"), m_terrain_inspector);
    materialOverlay->setToolTip(tr("Tint front faces blue and surface faces green."));
    auto* collisionOverlay = new QCheckBox(tr("Collision"), m_terrain_inspector);
    collisionOverlay->setToolTip(tr("Show the 2D collision outline or the baked triangles used as input to Jolt."));
    auto* overlays = new QHBoxLayout();
    overlays->addWidget(materialOverlay);
    overlays->addWidget(collisionOverlay);
    overlays->addStretch();
    ti_layout->insertLayout(2, overlays);
    const auto applyOverlays = [this, materialOverlay, collisionOverlay] {
        if (auto* viewport = active_native_viewport())
            viewport->setTerrainOverlays(materialOverlay->isChecked(), collisionOverlay->isChecked());
    };
    connect(materialOverlay, &QCheckBox::toggled, this, applyOverlays);
    connect(collisionOverlay, &QCheckBox::toggled, this, applyOverlays);

    auto* ti_card = new QFrame(m_terrain_inspector);
    ti_card->setStyleSheet(
        "QFrame { background: #141926; border: 1px solid #232B3E; border-radius: 6px; }"
        "QLabel { border: none; background: transparent; color: #94A3B8; font-size: 11px; }"
        "QDoubleSpinBox { background: #0E121B; border: 1px solid #283248; border-radius: 4px; "
        "  padding: 3px 6px; color: #E2E8F0; font-size: 12px; }"
        "QDoubleSpinBox:disabled { color: #475569; }"
    );
    auto* card_lay = new QVBoxLayout(ti_card);
    card_lay->setContentsMargins(10, 10, 10, 10);
    card_lay->setSpacing(8);

    auto* ti_vert_title = new QLabel(tr("Selected Vertex"), ti_card);
    ti_vert_title->setStyleSheet("color: #38BDF8; font-weight: 600; font-size: 12px;");
    card_lay->addWidget(ti_vert_title);

    auto make_spin = [&](const QString& prefix) {
        auto* sb = new QDoubleSpinBox(ti_card);
        sb->setRange(-100000.0, 100000.0);
        sb->setDecimals(3);
        sb->setSingleStep(1.0);
        sb->setPrefix(prefix);
        return sb;
    };
    auto* spin_x = make_spin("X  ");
    auto* spin_y = make_spin("Y  ");
    auto* spin_fz = make_spin("Front Z  ");
    auto* spin_bz = make_spin("Back Z  ");

    auto* grid = new QGridLayout();
    grid->setSpacing(6);
    grid->addWidget(spin_x, 0, 0);
    grid->addWidget(spin_y, 0, 1);
    grid->addWidget(spin_fz, 1, 0);
    grid->addWidget(spin_bz, 1, 1);
    card_lay->addLayout(grid);
    outlineLayout->addWidget(ti_card);

    auto* ti_list_lbl = new QLabel(tr("Vertices"), m_terrain_inspector);
    ti_list_lbl->setStyleSheet("font-size: 11px; font-weight: 600; color: #CBD5E1;");
    outlineLayout->addWidget(ti_list_lbl);

    auto* ti_list = new QListWidget(m_terrain_inspector);
    ti_list->setStyleSheet(
        "QListWidget { background: #10141F; border: 1px solid #232B3E; border-radius: 6px; padding: 4px; }"
        "QListWidget::item { padding: 5px 8px; border-radius: 4px; color: #CBD5E1; font-size: 12px; }"
        "QListWidget::item:selected { background: rgba(56, 189, 248, 0.18); color: #F8FAFC; }"
    );
    outlineLayout->addWidget(ti_list, 1);

    auto apply_spin = [=]() {
        auto* vp = active_native_viewport();
        if (!vp || !vp->isEditingMesh()) return;
        const int idx = vp->selectedMeshVertex();
        if (idx < 0) return;
        vp->setMeshVertexCoords(idx,
            static_cast<float>(spin_x->value()),
            static_cast<float>(spin_y->value()),
            static_cast<float>(spin_fz->value()),
            static_cast<float>(spin_bz->value()));
    };
    connect(spin_x,  QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [=](double) { apply_spin(); });
    connect(spin_y,  QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [=](double) { apply_spin(); });
    connect(spin_fz, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [=](double) { apply_spin(); });
    connect(spin_bz, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [=](double) { apply_spin(); });
    connect(ti_list, &QListWidget::currentRowChanged, this, [this](int row) {
        if (auto* vp = active_native_viewport(); vp && vp->isEditingMesh() && row >= 0)
            vp->selectMeshVertex(row);
    });

    m_sync_terrain_inspector = [=]() {
        auto* vp = active_native_viewport();
        if (!vp || !vp->isEditingMesh()) return;
        const int count = vp->meshVertexCount();
        const int sel = vp->selectedMeshVertex();
        const int gen = vp->meshGenerator();
        const auto recipe = vp->meshRecipe() + vp->meshDiagnostics();
        if (recipeRows->property("recipe").toStringList() != recipe) {
            recipeRows->setProperty("recipe", recipe);
            recipeRows->clear();
            recipeRows->addItems(recipe);
            const auto firstDiagnostic = vp->meshRecipe().size();
            for (qsizetype i = firstDiagnostic; i < recipe.size(); ++i)
                recipeRows->item(i)->setForeground(QColor(255, 188, 88));
        }
        applyOverlays();
        ti_header->setText(tr("Terrain Outline (%1 vertices)").arg(count));
        {
            const QSignalBlocker bList(ti_list);
            ti_list->clear();
            for (int i = 0; i < count; ++i) {
                float vx = 0, vy = 0, vfz = 0, vbz = 0;
                vp->meshVertexCoords(i, vx, vy, vfz, vbz);
                ti_list->addItem(QString("#%1   (%2, %3)")
                    .arg(i + 1)
                    .arg(vx, 0, 'f', 2)
                    .arg(vy, 0, 'f', 2));
            }
            if (sel >= 0 && sel < count) ti_list->setCurrentRow(sel);
        }
        float x = 0, y = 0, fz = 0, bz = 0;
        const bool hasSel = sel >= 0 && vp->meshVertexCoords(sel, x, y, fz, bz);
        ti_vert_title->setText(hasSel ? tr("Vertex #%1").arg(sel + 1) : tr("No vertex selected"));
        const QSignalBlocker bx(spin_x), by(spin_y), bf(spin_fz), bb(spin_bz);
        spin_x->setEnabled(hasSel);
        spin_y->setEnabled(hasSel);
        spin_fz->setEnabled(hasSel && gen == 2);
        spin_bz->setEnabled(hasSel && gen == 2);
        if (hasSel) {
            spin_x->setValue(x);
            spin_y->setValue(y);
            spin_fz->setValue(fz);
            spin_bz->setValue(bz);
        }
    };

    m_inspector_stack->addWidget(m_terrain_inspector);
    m_inspector_dock->setWidget(m_inspector_stack);

    m_world_mesh_dock = new QDockWidget(tr("WorldMesh"), this);
    m_world_mesh_dock->setObjectName("WorldMeshDock");
    m_world_mesh_stack = new QStackedWidget(m_world_mesh_dock);
    auto* meshHint = new QLabel(tr("Open a scene and select a WorldMesh or Ground Mesh object."), m_world_mesh_stack);
    meshHint->setAlignment(Qt::AlignCenter);
    meshHint->setWordWrap(true);
    m_world_mesh_stack->addWidget(meshHint);
    m_world_mesh_dock->setWidget(m_world_mesh_stack);
    addDockWidget(Qt::RightDockWidgetArea, m_world_mesh_dock);

    m_runtime_dock = new QDockWidget(tr("Runtime"), this);
    m_runtime_dock->setObjectName("RecaverRuntimeDock");
    m_runtime_panel = new RecaverRuntimePanel(m_runtime_dock);
    m_runtime_dock->setWidget(m_runtime_panel);
    addDockWidget(Qt::RightDockWidgetArea, m_runtime_dock);
#else
    m_scene_dock->setWidget(m_scene_hierarchy);
    m_inspector_dock->setWidget(m_inspector);
#endif
    addDockWidget(Qt::LeftDockWidgetArea, m_scene_dock);
    tabifyDockWidget(m_asset_dock, m_scene_dock);
    addDockWidget(Qt::RightDockWidgetArea, m_inspector_dock);
#if AEVORA_HAS_RECAVER
    tabifyDockWidget(m_inspector_dock, m_world_mesh_dock);
    tabifyDockWidget(m_inspector_dock, m_runtime_dock);
#endif

    // Remove random useless right sidebar (Lighting dock is removed; lighting panel kept headless for defaults)
    m_lighting_dock = nullptr;
    m_lighting = new ruby::panels::LightingPanel(this);
    connect(m_lighting, &ruby::panels::LightingPanel::lightingChanged,
            m_viewport_3d, &ruby::viewport::Viewport3DWidget::set_lighting);
    m_viewport_3d->set_lighting(m_lighting->lighting());

    // Bottom: Animation Bar (visible only in POD / Model viewer)
    m_animation_dock = new QDockWidget("Animation", this);
    m_animation_dock->setObjectName("AnimationDock");
    m_animation_dock->setAllowedAreas(Qt::BottomDockWidgetArea);
    m_animation_controls = new ruby::panels::AnimationControlBar(m_animation_dock);
    m_animation_dock->setWidget(m_animation_controls);
    addDockWidget(Qt::BottomDockWidgetArea, m_animation_dock);
    m_animation_dock->setVisible(false);
#if AEVORA_HAS_RECAVER
    connect(m_animation_controls, &ruby::panels::AnimationControlBar::frameChanged,
            m_recaver_model_viewport, &RecaverModelViewport::setFrame);
    connect(m_animation_controls, &ruby::panels::AnimationControlBar::clipChanged,
            this, [this](int clip_idx) {
                if (m_recaver_model_viewport) {
                    m_recaver_model_viewport->setAnimationClip(clip_idx);
                    if (m_animation_controls) {
                        m_animation_controls->set_frame_count(m_recaver_model_viewport->frameCount());
                    }
                }
            });
#else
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
#endif

    // Templates share the asset browser dock area.
    m_template_palette_dock = new QDockWidget(tr("Templates"), this);
    m_template_palette_dock->setObjectName("TemplatePaletteDock");

    m_template_palette = new ruby::panels::TemplatePalettePanel(m_template_palette_dock);
    m_template_palette_dock->setWidget(m_template_palette);
    addDockWidget(Qt::LeftDockWidgetArea, m_template_palette_dock);
    tabifyDockWidget(m_asset_dock, m_template_palette_dock);
#if AEVORA_HAS_RECAVER
    connect(m_template_palette_dock, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        if (visible) refresh_native_template_palette();
    });
#endif
    connect(m_template_palette, &ruby::panels::TemplatePalettePanel::addTemplateRequested,
            this, &RubyMainWindow::on_template_add_requested);
    connect(m_template_palette, &ruby::panels::TemplatePalettePanel::addModelRequested,
            this, &RubyMainWindow::on_model_add_requested);

#if !AEVORA_HAS_RECAVER
    // Template Inspector tabified on Right Dock Area with Explorer
    m_template_inspector_dock = new QDockWidget(tr("Legacy Template"), this);
    m_template_inspector_dock->setObjectName("TemplateInspectorDock");
    m_template_inspector_dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    m_template_inspector = new ruby::panels::TemplateInspectorPanel(m_template_inspector_dock);
    m_template_inspector_dock->setWidget(m_template_inspector);
    addDockWidget(Qt::RightDockWidgetArea, m_template_inspector_dock);
    tabifyDockWidget(m_inspector_dock, m_template_inspector_dock);
    m_inspector_dock->raise();
    connect(m_template_inspector, &ruby::panels::TemplateInspectorPanel::templateChanged,
            this, &RubyMainWindow::on_template_changed);
    connect(m_template_inspector, &ruby::panels::TemplateInspectorPanel::materializeRequested,
            this, &RubyMainWindow::on_template_materialize);
    connect(m_template_inspector, &ruby::panels::TemplateInspectorPanel::resetToTemplateRequested,
            this, &RubyMainWindow::on_template_reset);
    connect(m_template_inspector, &ruby::panels::TemplateInspectorPanel::overrideComponentRequested,
            this, &RubyMainWindow::on_template_override);
#endif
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
                if (index >= 0 && m_inspector_dock && m_focused_workspace_state.isEmpty()) {
                    m_inspector_dock->setVisible(true);
                    m_inspector_dock->raise();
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
    m_console_dock = new QDockWidget(tr("Terminal"), this);
    m_console_dock->setObjectName("ConsoleDock");
    m_console_dock->setAllowedAreas(Qt::BottomDockWidgetArea);
    m_console = new ruby::panels::ConsolePanel(m_console_dock);
    m_console_dock->setWidget(m_console);
    addDockWidget(Qt::BottomDockWidgetArea, m_console_dock);
    tabifyDockWidget(m_animation_dock, m_console_dock);
    connect(m_console, &ruby::panels::ConsolePanel::openFileRequested,
            this, [this](const QString& path) { open_document(path); });
    connect(m_console, &ruby::panels::ConsolePanel::viewportLuaRequested, this, [this](const QString& code) {
#if AEVORA_HAS_RECAVER
        if (auto* viewport = active_native_viewport()) {
            QString output;
            const bool ok = viewport->evaluateSimulationLua(code, output);
            m_console->appendLuaResult(false, ok, output);
            return;
        }
#endif
        m_console->appendLuaResult(false, false, tr("Open and play a native scene first."));
    });
    connect(m_console, &ruby::panels::ConsolePanel::gameLuaRequested, this, [this](const QString& code) {
        if (!m_game_console_ready || !m_recaver_process || m_recaver_process->state() != QProcess::Running) {
            m_console->appendLuaResult(true, false, tr("The launched game's Lua console is unavailable."));
            return;
        }
        if (m_game_command_pending) {
            m_console->appendLuaResult(true, false, tr("Wait for the running SwLua command."));
            return;
        }
        m_game_command_pending = true;
        if (m_recaver_process->write("@ruby-lua:" + code.toUtf8().toHex() + '\n') < 0) {
            m_game_command_pending = false;
            m_console->appendLuaResult(true, false, m_recaver_process->errorString());
        }
    });
    connect(&ruby::core::ProjectContext::instance(), &ruby::core::ProjectContext::statusMessage,
            this, [this](const QString& msg, int ms) {
                if (m_console) m_console->append_line(msg);
                set_status_indication(msg, QString(), ms > 0 ? ms : 4000);
            });

    // Bottom: Local History (Git timeline & FileRift semantic diff)
    m_history_dock = new QDockWidget("Local History", this);
    m_history_dock->setObjectName("LocalHistoryDock");
    m_history_dock->setAllowedAreas(Qt::BottomDockWidgetArea);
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

    // Show the configured resource library when no project has been opened.
    auto& projects = ProjectManager::instance();
    const auto assets = projects.vanilla_resources_dir();
    if (projects.has_project())
        m_asset_browser->set_root_path(projects.current_project().local_path);
    else
        m_asset_browser->set_root_path(assets.isEmpty() ? projects.projects_base_dir() : assets);

    const QList<QDockWidget*> all_docks = { m_asset_dock, m_inspector_dock,
                                            m_lighting_dock, m_animation_dock,
                                            m_scene_dock, m_template_palette_dock,
                                            m_template_inspector_dock,
                                            m_console_dock,
                                            m_history_dock, m_scmap_inspector_dock,
                                            m_world_mesh_dock, m_runtime_dock };
    for (QDockWidget* d : all_docks) {
        if (!d) continue;
        const bool bottom = d == m_console_dock || d == m_history_dock || d == m_animation_dock;
        d->setFeatures(bottom ? QDockWidget::DockWidgetFeatures(QDockWidget::DockWidgetClosable)
                              : QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable |
                                    QDockWidget::DockWidgetClosable);
        if (bottom) {
            d->widget()->setMinimumHeight(145);
            d->widget()->setAutoFillBackground(true);
            connect(d, &QDockWidget::visibilityChanged, this, [this, d](bool visible) {
                if (!visible) return;
                QTimer::singleShot(0, d, [this, d] {
                    if (!d->isVisible()) return;
                    if (d->isFloating() || dockWidgetArea(d) != Qt::BottomDockWidgetArea) {
                        d->setFloating(false);
                        addDockWidget(Qt::BottomDockWidgetArea, d);
                        if (d != m_console_dock) tabifyDockWidget(m_console_dock, d);
                    }
                    if (d->height() < 165) resizeDocks({d}, {215}, Qt::Vertical);
                });
            });
        } else {
            d->setMinimumSize(220, 140);
        }
    }
    m_scene_dock->setMinimumWidth(185);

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
        auto* widget = qobject_cast<QWidget*>(watched);
        if (!widget || (widget != this && !isAncestorOf(widget)) || QApplication::activeModalWidget())
            return QMainWindow::eventFilter(watched, event);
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

        const bool is_undo_key = (ke->key() == Qt::Key_Z || ke->key() == Qt::Key_Y) &&
                                 ke->modifiers().testFlag(Qt::ControlModifier) &&
                                 !ke->modifiers().testFlag(Qt::AltModifier) &&
                                 !ke->modifiers().testFlag(Qt::MetaModifier);
        if (is_undo_key) {
            if (auto* edit = qobject_cast<QLineEdit*>(widget); edit && (edit->isUndoAvailable() || edit->isRedoAvailable()))
                return QMainWindow::eventFilter(watched, event);
            if (route_undo_shortcut(ke)) return true;
        }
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
    const QList<QDockWidget*> docks = findChildren<QDockWidget*>(QString{}, Qt::FindDirectChildrenOnly);
    for (QDockWidget* dock : docks) {
        if (!dock) continue;
        QAction* act = dock->toggleViewAction();
        act->setText(dock->windowTitle().isEmpty() ? "Panel" : dock->windowTitle());
        act->setToolTip(QString("Show or hide the %1 panel").arg(act->text()));
        panels->addAction(act);
    }
}

void RubyMainWindow::reset_panel_layout() {
    const QList<QDockWidget*> all = { m_asset_dock, m_scene_dock, m_inspector_dock,
                                      m_animation_dock, m_template_palette_dock,
                                      m_template_inspector_dock, m_console_dock, m_history_dock,
                                      m_lighting_dock, m_scmap_inspector_dock, m_world_mesh_dock,
                                      m_runtime_dock };
    // Tear down whatever the user did (closed, moved, tabified or floated).
    for (QDockWidget* d : all) {
        if (!d) continue;
        d->setFloating(false);
        removeDockWidget(d);
    }

    addDockWidget(Qt::LeftDockWidgetArea, m_asset_dock);
    addDockWidget(Qt::LeftDockWidgetArea, m_scene_dock);
    addDockWidget(Qt::LeftDockWidgetArea, m_template_palette_dock);
    tabifyDockWidget(m_asset_dock, m_scene_dock);
    tabifyDockWidget(m_asset_dock, m_template_palette_dock);
    addDockWidget(Qt::RightDockWidgetArea, m_inspector_dock);
    for (auto* dock : {m_world_mesh_dock, m_runtime_dock}) {
        if (!dock) continue;
        addDockWidget(Qt::RightDockWidgetArea, dock);
        tabifyDockWidget(m_inspector_dock, dock);
    }
    if (m_template_inspector_dock) {
        addDockWidget(Qt::RightDockWidgetArea, m_template_inspector_dock);
        tabifyDockWidget(m_inspector_dock, m_template_inspector_dock);
    }

    addDockWidget(Qt::RightDockWidgetArea, m_scmap_inspector_dock);
    tabifyDockWidget(m_inspector_dock, m_scmap_inspector_dock);

    addDockWidget(Qt::BottomDockWidgetArea, m_console_dock);
    addDockWidget(Qt::BottomDockWidgetArea, m_animation_dock);
    tabifyDockWidget(m_console_dock, m_animation_dock);

    addDockWidget(Qt::BottomDockWidgetArea, m_history_dock);
    tabifyDockWidget(m_console_dock, m_history_dock);
    if (m_lighting_dock) addDockWidget(Qt::RightDockWidgetArea, m_lighting_dock);
    m_focused_workspace_state.clear();
    m_focus_workspace_action->setChecked(false);
    show_default_panels();
    set_status_indication(tr("Panel layout reset."), "#38bdf8", 4000);
}

void RubyMainWindow::show_default_panels() {
    for (auto* dock : {m_template_palette_dock, m_template_inspector_dock, m_scmap_inspector_dock,
                       m_animation_dock, m_history_dock, m_lighting_dock,
                       m_world_mesh_dock, m_runtime_dock}) {
        if (dock) dock->hide();
    }
    m_asset_dock->show();
    m_scene_dock->show();
    m_inspector_dock->show();
    m_console_dock->show();
    m_asset_dock->raise();
    m_inspector_dock->raise();
    m_console_dock->raise();
    // QMainWindow lays out newly restored docks at the first visible size.
    // Applying the defaults after that pass keeps the outliner narrow.
    QTimer::singleShot(0, this, [this] {
        if (!m_focused_workspace_state.isEmpty()) return;
        resizeDocks({m_asset_dock}, {245}, Qt::Horizontal);
        resizeDocks({m_inspector_dock}, {390}, Qt::Horizontal);
        resizeDocks({m_console_dock}, {215}, Qt::Vertical);
    });
}

void RubyMainWindow::onNewProject() {
    NewProjectWizard wiz(this);
    if (wiz.exec() == QDialog::Accepted) {
        save_project_session();
        if (!close_all_documents(false)) return;
        ModProject proj = wiz.get_project();
        QString err;
        if (!ProjectManager::instance().create_project(proj, &err)) {
            QMessageBox::critical(this, tr("Project creation failed"), err);
            return;
        }
        m_folder_workspace.clear();
        m_asset_browser->set_root_path(proj.local_path);
        refresh_workspace_context();
        ruby::core::ProjectContext::instance().set_project_dir(proj.local_path.toStdString());
        ruby::git::RubyGit::init_or_open(proj.local_path);
        ruby::core::ProjectContext::instance().set_status("Created and opened project: " + proj.name);

        load_project_session();
    }
}

void RubyMainWindow::onCloseProject() {
    auto& projects = ProjectManager::instance();
    if (!projects.has_project() && m_folder_workspace.isEmpty()) {
        set_status_indication(tr("No workspace is open."), QString(), 3000);
        return;
    }
    save_project_session();
    if (!close_all_documents(false)) return;
    m_folder_workspace.clear();
    if (projects.has_project()) projects.close_project();
    QSettings settings;
    settings.remove("last_workspace_path");
    settings.remove("last_workspace_is_folder");
    settings.remove("last_project_path");
    ruby::git::RubyGit::init_or_open({});
    ruby::core::ProjectContext::instance().set_project_dir({});
    m_return_to_welcome = true;
    close();
}

void RubyMainWindow::onUndo() {
    QWidget* focus = QApplication::focusWidget();
    if (m_script_ide && (focus == m_script_ide || m_script_ide->isAncestorOf(focus))) {
        m_script_ide->undo();
        return;
    }
#if AEVORA_HAS_RECAVER
    if (m_active_doc >= 0 && m_docs[m_active_doc].kind == "model" &&
        m_model_sketch && m_model_sketch->editing()) {
        m_model_sketch->undo();
        return;
    }
    if (auto* viewport = active_native_viewport()) {
        viewport->undo();
        return;
    }
#endif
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
#if AEVORA_HAS_RECAVER
    if (m_active_doc >= 0 && m_docs[m_active_doc].kind == "model" &&
        m_model_sketch && m_model_sketch->editing()) {
        m_model_sketch->redo();
        return;
    }
    if (auto* viewport = active_native_viewport()) {
        viewport->redo();
        return;
    }
#endif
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
    if (auto* edit = qobject_cast<QLineEdit*>(focus)) {
        edit->cut();
        return;
    }
    if (auto* edit = qobject_cast<QTextEdit*>(focus)) {
        edit->cut();
        return;
    }
    if (auto* edit = qobject_cast<QPlainTextEdit*>(focus)) {
        edit->cut();
        return;
    }
#if AEVORA_HAS_RECAVER
    if (active_native_viewport()) {
        copy_native_selection(true);
        return;
    }
#endif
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
    if (auto* edit = qobject_cast<QLineEdit*>(focus)) {
        edit->copy();
        return;
    }
    if (auto* edit = qobject_cast<QTextEdit*>(focus)) {
        edit->copy();
        return;
    }
    if (auto* edit = qobject_cast<QPlainTextEdit*>(focus)) {
        edit->copy();
        return;
    }
#if AEVORA_HAS_RECAVER
    if (active_native_viewport()) {
        copy_native_selection();
        return;
    }
#endif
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
    if (auto* edit = qobject_cast<QLineEdit*>(focus)) {
        edit->paste();
        return;
    }
    if (auto* edit = qobject_cast<QTextEdit*>(focus)) {
        edit->paste();
        return;
    }
    if (auto* edit = qobject_cast<QPlainTextEdit*>(focus)) {
        edit->paste();
        return;
    }
#if AEVORA_HAS_RECAVER
    if (active_native_viewport()) {
        paste_native_selection();
        return;
    }
#endif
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
#if AEVORA_HAS_RECAVER
    if (active_native_viewport()) {
        paste_native_selection(true);
        return;
    }
#endif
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
#if AEVORA_HAS_RECAVER
    if (active_native_viewport()) {
        delete_native_selection();
        return;
    }
#endif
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
#if AEVORA_HAS_RECAVER
    if (auto* viewport = active_native_viewport(); viewport && !viewport->isSimulating()) {
        QList<int> indices;
        indices.reserve(viewport->objectCount());
        for (int index = 0; index < viewport->objectCount(); ++index) indices.append(index);
        viewport->selectObjects(indices, viewport->selectedObjectIndex());
    }
#endif
}

void RubyMainWindow::onOpenRecentProject(const QString& local_path) {
    auto& projects = ProjectManager::instance();
    const auto root = QDir(local_path).canonicalPath();
    if (root.isEmpty() || !projects.is_project_directory(root)) {
        set_status_indication(tr("That folder does not contain a Ruby project."), "#EF4444", 5000);
        return;
    }
    save_project_session();
    if (!close_all_documents(false)) return;
    if (!projects.open_project(root)) {
        set_status_indication(tr("Could not read project metadata in %1.").arg(root), "#EF4444", 5000);
        return;
    }
    m_folder_workspace.clear();
    m_asset_browser->set_root_path(root);
    ruby::core::ProjectContext::instance().set_project_dir(root.toStdString());
    const auto project = projects.current_project();
    const bool openGit = !project.folder_project || QFileInfo::exists(QDir(root).filePath(".git"));
    ruby::git::RubyGit::init_or_open(openGit ? root : QString());
    refresh_workspace_context();
    ruby::core::ProjectContext::instance().set_status(tr("Project loaded: %1").arg(root));
    load_project_session();
}

void RubyMainWindow::onImportResources(const QString& target_folder) {
    QString dest_dir;
    if (!target_folder.isEmpty() && QDir(target_folder).exists()) {
        dest_dir = target_folder;
    } else if (ProjectManager::instance().has_project()) {
        dest_dir = ProjectManager::resource_directory(workspace_root());
    } else if (!m_folder_workspace.isEmpty()) {
        dest_dir = ProjectManager::resource_directory(m_folder_workspace);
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
        tr("Import Assets"),
        QString(),
        tr("All Supported Assets (*.pod *.POD *.wmesh *.glb *.GLB *.gltf *.fbx *.obj *.pvr *.PVR *.tex *.TEX *.png *.PNG *.jpg *.JPG *.scene *.SCENE *.scmap *.SCMAP *.lua *.LUA *.scl *.SCL *.gdata *.GDATA *.gopt *.gplayer *.gstate *.swdm *.sounds *.fnt *.atlas *.fr);;3D Models (*.pod *.glb *.gltf *.fbx *.obj *.wmesh);;Textures (*.png *.pvr *.tex *.jpg);;All Files (*.*)")
    );
    if (files.isEmpty()) return;

    int imported_count = 0;
    QStringList failed_files;

    for (const QString& src : files) {
        QFileInfo fi(src);
        QString dest_file = QDir(dest_dir).filePath(fi.fileName());
        const auto source = fi.canonicalFilePath();
        if (!source.isEmpty() && source == QFileInfo(dest_file).canonicalFilePath()) continue;
        QFile input(src);
        QSaveFile output(dest_file);
        if (input.open(QIODevice::ReadOnly) && output.open(QIODevice::WriteOnly)) {
            bool copied = true;
            while (!input.atEnd()) {
                const auto chunk = input.read(65536);
                if (chunk.isEmpty() || output.write(chunk) != chunk.size()) {
                    copied = false;
                    break;
                }
            }
            if (copied && output.commit()) {
                ++imported_count;
                continue;
            }
        }
        failed_files.append(fi.fileName());
    }

    if (m_asset_browser) {
        m_asset_browser->refresh_now();
    }

    if (m_viewport_3d && m_viewport_3d->has_scene()) {
        m_viewport_3d->reload_scene_libraries();
        m_viewport_3d->update();
    }

    if (imported_count > 0) {
        const auto msg = tr("Imported %1 asset(s) into %2.").arg(imported_count).arg(QFileInfo(dest_dir).fileName());
        ruby::core::ProjectContext::instance().set_status(msg, 6000);
        if (m_console) m_console->append_line("[IMPORT] " + msg);
        set_status_indication(msg, "#4ade80", 6000);
    }
    if (!failed_files.isEmpty()) {
        QMessageBox::warning(this, tr("Import Notice"),
                             tr("Could not import the following files:\n%1").arg(failed_files.join("\n")));
    }
}

QString RubyMainWindow::workspace_root() const {
    const auto& projects = ProjectManager::instance();
    return projects.has_project() ? QDir(projects.current_project().local_path).canonicalPath()
                                  : m_folder_workspace;
}

void RubyMainWindow::save_project_session() {
    const auto root = workspace_root();
    if (root.isEmpty() || m_loading_doc) return;
    const auto& projects = ProjectManager::instance();
    const bool allowExternalFiles = projects.has_project() && !projects.current_project().folder_project;
    const QDir workspace(root);
    const auto sessionPath = workspace.filePath(".studio/session.json");
    const auto toStoredPath = [&](const QString& path) {
        const auto real = QFileInfo(path).canonicalFilePath();
        if (real.isEmpty()) return QString();
        if (ProjectManager::contains_path(root, real)) return workspace.relativeFilePath(real);
        return allowExternalFiles ? real : QString();
    };

    QJsonArray files;
    for (const auto& doc : m_docs) {
        const auto path = toStoredPath(doc.path);
        if (!path.isEmpty()) files.append(path);
    }
    const auto active = m_active_doc >= 0 && m_active_doc < m_docs.size()
        ? toStoredPath(m_docs[m_active_doc].path) : QString();
    const QJsonObject state{{"open_files", files}, {"active_file", active},
                            {"fly_speed", m_viewport_3d ? m_viewport_3d->fly_speed() : 40.0f}};
    const auto bytes = QJsonDocument(state).toJson(QJsonDocument::Indented);
    QFile old(sessionPath);
    bool saved = old.open(QIODevice::ReadOnly) && old.readAll() == bytes;
    old.close();
    if (!saved && !workspace.isRoot() && root != QDir::home().canonicalPath() && workspace.mkpath(".studio")) {
        QSaveFile file(sessionPath);
        saved = file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
    }
    QSettings settings;
    const auto fallback = "workspace_sessions/" + root;
    if (saved)
        settings.remove(fallback);
    else
        settings.setValue(fallback, bytes);
}

void RubyMainWindow::load_project_session() {
    const auto root = workspace_root();
    if (root.isEmpty()) return;
    const auto& projects = ProjectManager::instance();
    const bool traditional = projects.has_project() && !projects.current_project().folder_project;
    const QDir workspace(root);
    QSettings settings;

    auto state = QJsonDocument::fromJson(settings.value("workspace_sessions/" + root).toByteArray()).object();
    if (state.isEmpty()) {
        QFile file(workspace.filePath(".studio/session.json"));
        if (file.open(QIODevice::ReadOnly)) state = QJsonDocument::fromJson(file.readAll()).object();
    }
    QStringList files_to_open;
    for (const auto& value : state.value("open_files").toArray())
        if (value.isString()) files_to_open.append(value.toString());
    const auto legacyRoot = "project_sessions/" + projects.current_project().local_path;
    const bool firstOpen = state.isEmpty() && !settings.contains(legacyRoot + "/open_files");
    if (state.isEmpty() && traditional && !firstOpen) {
        files_to_open = settings.value(legacyRoot + "/open_files").toStringList();
        state.insert("active_file", settings.value(legacyRoot + "/active_file").toString());
        state.insert("fly_speed", settings.value(legacyRoot + "/fly_speed", 40.f).toFloat());
    }
    if (m_viewport_3d)
        m_viewport_3d->set_fly_speed(static_cast<float>(state.value("fly_speed").toDouble(40.0)));

    const auto active_target = state.value("active_file").toString();
    const auto resolve_path = [&](const QString& path) {
        if (path.isEmpty()) return QString();
        const QFileInfo file(workspace.filePath(path));
        if (!file.isFile()) return QString();
        const auto real = file.canonicalFilePath();
        return traditional || ProjectManager::contains_path(root, real) ? real : QString();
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
            if (m_docs[i].path == resolved_active) {
                active_idx = i;
                break;
            }
        }
    }

    if (traditional && firstOpen && m_docs.isEmpty()) {
        const QDir resources(ProjectManager::resource_directory(root));
        const auto map = resources.filePath("world.scmap");
        if (QFileInfo(map).isFile())
            open_document(map);
        else {
            const auto scenes = resources.entryList({"*.scene"}, QDir::Files);
            if (!scenes.isEmpty()) open_document(resources.filePath(scenes.first()));
        }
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
    auto& projects = ProjectManager::instance();
    DeleteModDialog dialog(this);
    const auto active = projects.has_project() ? QDir(projects.current_project().local_path).canonicalPath() : QString();
    dialog.set_before_delete([this, active](const QString& path) {
        return active != path || close_all_documents(false);
    });
    if (dialog.exec() != QDialog::Accepted) return;
    if (!active.isEmpty() && !projects.has_project()) {
        QSettings settings;
        if (settings.value("last_workspace_path").toString() == active) {
            settings.remove("last_workspace_path");
            settings.remove("last_workspace_is_folder");
        }
        settings.remove("last_project_path");
        ruby::core::ProjectContext::instance().set_project_dir("");
        m_asset_browser->set_root_path(projects.projects_base_dir());
    }
    if (m_idle_widget) m_idle_widget->refresh();
    set_status_indication(tr("Project deleted."), "#4ade80", 4000);
}

void RubyMainWindow::onOpenProjectStructure() {
    if (!ProjectManager::instance().has_project()) {
        ruby::core::ProjectContext::instance().set_status("Open a project to view structure & metadata.", 3000);
        return;
    }
    if (!m_proj_structure_dialog) {
        m_proj_structure_dialog = new ProjectStructureDialog(this);
    }
    m_proj_structure_dialog->load_project(ProjectManager::instance().current_project());
    m_proj_structure_dialog->exec();
}

void RubyMainWindow::populate_search_scene_objects() {
    if (!m_search_everywhere_dialog) return;
    std::vector<SearchEverywhereDialog::SceneObjectEntry> scene_objs;
#if AEVORA_HAS_RECAVER
    if (auto* viewport = active_native_viewport()) {
        for (int index = 0; index < viewport->objectCount(); ++index) {
            QVector3D position;
            if (!viewport->objectTransform(index, &position, nullptr, nullptr)) continue;
            SearchEverywhereDialog::SceneObjectEntry entry;
            entry.index = index;
            entry.name = viewport->objectName(index);
            if (entry.name.isEmpty()) entry.name = tr("Unnamed object %1").arg(index + 1);
            entry.role = tr("Object");
            entry.x = position.x();
            entry.y = position.y();
            entry.z = position.z();
            scene_objs.push_back(entry);
        }
        m_search_everywhere_dialog->set_scene_objects(scene_objs);
        return;
    }
#endif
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

void RubyMainWindow::ensure_search_dialog() {
    if (m_search_everywhere_dialog) return;
    m_search_everywhere_dialog = new SearchEverywhereDialog(this);
    connect(m_search_everywhere_dialog, &SearchEverywhereDialog::fileSelected,
            this, [this](const QString& path) { open_document(path); });
    connect(m_search_everywhere_dialog, &SearchEverywhereDialog::objectSelected, this, [this](int index) {
#if AEVORA_HAS_RECAVER
        if (auto* viewport = active_native_viewport()) {
            m_mode_tabs->setCurrentIndex(Tab3D);
            viewport->selectObject(index);
            viewport->frameScene();
            return;
        }
#endif
        if (m_viewport_3d && m_viewport_3d->has_scene()) {
            ruby::core::ProjectContext::instance().set_selected_object(index);
            m_viewport_3d->focus_object(index);
        }
    });
}

void RubyMainWindow::onJumpToObject() {
    int selected = -1;
#if AEVORA_HAS_RECAVER
    if (auto* viewport = active_native_viewport(); viewport && viewport->hasScene()) {
        selected = viewport->selectedObjectIndex();
    } else
#endif
    if (m_viewport_3d && m_viewport_3d->has_scene()) {
        selected = m_viewport_3d->selected_object();
    } else {
        set_status_indication(tr("Open a scene to jump to an object."), "#F59E0B", 3500);
        return;
    }
    ensure_search_dialog();
    populate_search_scene_objects();
    m_search_everywhere_dialog->open_for_scene_objects(selected);
}

void RubyMainWindow::onAddObject() {
#if AEVORA_HAS_RECAVER
    if (active_native_viewport()) {
        open_native_object_picker();
        return;
    }
#endif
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
    } else if (!m_folder_workspace.isEmpty()) {
        root_path = m_folder_workspace;
    } else if (m_active_doc >= 0 && m_active_doc < m_docs.size() && !m_docs[m_active_doc].path.isEmpty()) {
        root_path = QFileInfo(m_docs[m_active_doc].path).dir().absolutePath();
    } else {
        root_path = QDir::currentPath();
    }
    QString vanilla_path = ProjectManager::instance().vanilla_resources_dir();

    ensure_search_dialog();
    populate_search_scene_objects();
    m_search_everywhere_dialog->refresh_files(root_path, vanilla_path);
    m_search_everywhere_dialog->exec();
}

QString RubyMainWindow::get_recaver_executable() const {
    return ProjectManager::instance().recaver_executable();
}

void RubyMainWindow::onConfigureReCaverPath() {
    auto& projects = ProjectManager::instance();
    if (projects.choose_recaver_executable(this))
        set_status_indication(tr("ReCaver executable set to %1").arg(projects.recaver_executable()), "#22C55E", 4000);
}

std::shared_ptr<SceneResources> RubyMainWindow::resources_for_scene(const QString& path, bool requireGameResources, QString& error) const {
    const auto& projects = ProjectManager::instance();
    const auto root = ProjectManager::workspace_for_file(path, workspace_root());
    const auto projectResources = projects.is_project_directory(root) ? ProjectManager::resource_directory(root) : QString();
    auto view = std::make_shared<SceneResources>();
    return view->prepare(path, {projects.vanilla_resources_dir()}, projectResources, requireGameResources, error, root)
        ? view : nullptr;
}

#if AEVORA_HAS_RECAVER
RecaverViewport* RubyMainWindow::active_native_viewport() const {
    if (m_active_doc < 0 || m_active_doc >= m_docs.size()) return nullptr;
    const auto tab = m_native_scenes.constFind(m_docs[m_active_doc].path);
    return tab == m_native_scenes.cend() ? nullptr : tab->viewport;
}

void RubyMainWindow::onAddModel() {
    const auto* viewport = active_native_viewport();
    if (!viewport || !viewport->hasScene() || viewport->isSimulating()) {
        set_status_indication(tr("Open a scene in authoring mode to add a model."), "#F59E0B", 4000);
        return;
    }
    const auto path = QFileDialog::getOpenFileName(this, tr("Add Model"), {},
        tr("Models (*.glb *.pod *.gltf *.fbx *.obj *.wmesh)"));
    if (!path.isEmpty()) add_native_model(path, QFileInfo(path).completeBaseName());
}

void RubyMainWindow::onAddModelCollision() {
    auto* viewport = active_native_viewport();
    if (!viewport || m_mode_tabs->currentIndex() != Tab3D) return;
    const int index = viewport->selectedObjectIndex();
    const auto info = viewport->inspectObject(index);
    if (!native_scene_editable()) {
        set_status_indication(tr("Finish the current scene edit before adding collision."), "#F59E0B", 5000);
        return;
    }
    if (info && info->modelCollision) {
        set_status_indication(tr("This model already has static collision."), "#38BDF8", 4000);
        return;
    }
    if (!info || !info->canAddModelCollision) {
        set_status_indication(tr("Select an editable model with static geometry."), "#F59E0B", 5000);
        return;
    }

    if (viewport->sceneType() == 0) {
        while (true) {
            QMessageBox prompt(this);
            prompt.setWindowTitle(tr("Enable Jolt Physics?"));
            prompt.setIcon(QMessageBox::Question);
            prompt.setText(tr(
                "This scene uses Caver's Lightweight Physics Engine, which doesn't support "
                "advanced collision auto-generation or advanced physics components.\n\n"
                "Do you want to use Jolt physics in this scene?"));
            auto* yesBtn = prompt.addButton(QMessageBox::Yes);
            auto* noBtn = prompt.addButton(QMessageBox::No);
            auto* infoBtn = prompt.addButton(tr("i  More Info"), QMessageBox::HelpRole);
            prompt.setDefaultButton(yesBtn);
            prompt.exec();

            if (prompt.clickedButton() == infoBtn) {
                QMessageBox::information(
                    this,
                    tr("About Caver Physics & Scene Types"),
                    tr("<b>SceneOrg (Vanilla)</b><br>"
                       "Uses TouchFoo's original lightweight 2D/2.5D collision engine. "
                       "Static <code>_co</code> mesh collision and 3D Jolt bodies are disabled.<br><br>"
                       "<b>Scene25D (Jolt 2.5D)</b><br>"
                       "Enables full Jolt Physics (<code>_co</code> mesh collision, raycasts, Body3D) "
                       "while keeping the classic 2.5D Swordigo camera and controls.<br><br>"
                       "<b>Scene3D (Full 3D)</b><br>"
                       "Enables full Jolt Physics plus 3D orbit/follow camera, 3D hero controls, "
                       "3D sky, and <code>_3d</code> template resolution."));
                continue;
            }
            if (prompt.clickedButton() != yesBtn) {
                Q_UNUSED(noBtn);
                return;
            }
            break;
        }

        QDialog typeDialog(this);
        typeDialog.setWindowTitle(tr("Choose Scene Type"));
        typeDialog.setMinimumWidth(440);
        auto* layout = new QVBoxLayout(&typeDialog);
        auto* header = new QLabel(tr("What type of SceneType shall we use?"), &typeDialog);
        header->setStyleSheet("font-weight: 600; font-size: 13px;");
        layout->addWidget(header);

        auto* radio25D = new QRadioButton(tr("Scene25D — Jolt Physics + Classic 2.5D Session"), &typeDialog);
        auto* desc25D = new QLabel(
            tr("Uses all Jolt physics and _co collision features while keeping TouchFoo's "
               "classic 2.5D camera, controls, and gameplay feel."), &typeDialog);
        desc25D->setWordWrap(true);
        desc25D->setStyleSheet("color: #94A3B8; margin-left: 22px; margin-bottom: 6px;");

        auto* radio3D = new QRadioButton(tr("Scene3D — Full 3D Session"), &typeDialog);
        auto* desc3D = new QLabel(
            tr("Enables full Jolt physics along with 3D orbit/follow camera, "
               "3D hero movement/controls, and 3D sky rendering."), &typeDialog);
        desc3D->setWordWrap(true);
        desc3D->setStyleSheet("color: #94A3B8; margin-left: 22px; margin-bottom: 8px;");

        radio25D->setChecked(true);
        layout->addWidget(radio25D);
        layout->addWidget(desc25D);
        layout->addWidget(radio3D);
        layout->addWidget(desc3D);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &typeDialog);
        connect(buttons, &QDialogButtonBox::accepted, &typeDialog, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &typeDialog, &QDialog::reject);
        layout->addWidget(buttons);

        if (typeDialog.exec() != QDialog::Accepted)
            return;

        const int chosenType = radio3D->isChecked() ? 2 : 1;
        const QString scenePath = m_active_doc >= 0 && m_active_doc < m_docs.size()
            ? m_docs[m_active_doc].path : QString();
        if (!scenePath.isEmpty() && m_dirty_scripts.contains(scenePath)) {
            const auto saveChoice = QMessageBox::question(
                this,
                tr("Hot Save & Reload Scene"),
                tr("Scene will be hot saved. Shall we save your changes and reload the scene?"),
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::Yes);
            if (saveChoice != QMessageBox::Yes)
                return;
        }

        if (!viewport->setSceneType(chosenType)) {
            set_status_indication(tr("Could not update SceneType on this scene."), "#EF4444", 5000);
            return;
        }
        if (!scenePath.isEmpty())
            save_native_scene(scenePath);
    }

    if (!viewport->addModelCollision(index)) {
        set_status_indication(tr("Could not copy the template or create its Jolt collision."), "#EF4444", 5000);
        return;
    }
    set_status_indication(tr("Added static collision to %1.").arg(viewport->objectName(index)),
                          "#22C55E", 4000);
}

void RubyMainWindow::open_native_scene(const QString& path) {
    auto tab = m_native_scenes.find(path);
    if (tab == m_native_scenes.end()) {
        QString error;
        auto resources = resources_for_scene(path, false, error);
        if (!resources) {
            m_3d_notice->setText(error);
            set_status_indication(error, "#EF4444", 6000);
            return;
        }
        auto* viewport = new RecaverViewport(m_3d_stack);
        viewport->setMeshLodPreview(QSettings().value("ruby/studio/meshLodPreview", false).toBool());
        auto* browseTemplates = new QAction(tr("Browse Templates"), viewport);
        connect(browseTemplates, &QAction::triggered, this, [this] {
            m_template_palette_dock->show();
            m_template_palette_dock->raise();
        });
        auto* editSceneSource = new QAction(tr("Edit Scene Source"), viewport);
        editSceneSource->setToolTip(tr("Open the scene's FileRift source to edit authored component fields"));
        connect(editSceneSource, &QAction::triggered, this, [this] {
            m_mode_tabs->setCurrentIndex(TabIDE);
        });
        auto* editLibrary = new QAction(tr("Open Owning Library"), viewport);
        connect(editLibrary, &QAction::triggered, this, [this, viewport] {
            const auto object = viewport->inspectObject(viewport->selectedObjectIndex());
            if (!object || object->templateSourcePath.isEmpty()) return;
            open_document(object->templateSourcePath);
            m_mode_tabs->setCurrentIndex(TabIDE);
        });
        auto* inspector = new RecaverInspector(viewport, {m_add_object_act, m_add_model_act, browseTemplates},
                                               editSceneSource, editLibrary, m_add_model_collision_act,
                                               [this, viewport] {
                                                   return active_native_viewport() == viewport && native_scene_editable();
                                               }, m_inspector_stack, resources);
        m_3d_stack->addWidget(viewport);
        m_inspector_stack->addWidget(inspector);
        m_outliner_stack->addWidget(inspector->outliner());
        m_world_mesh_stack->addWidget(inspector->worldMesh());
        tab = m_native_scenes.insert(path, {std::move(resources), viewport, inspector, {}});
        connect(viewport, &RecaverViewport::errorOccurred, this, [this](const QString& message) {
            set_status_indication(message, "#EF4444", 6000);
            if (m_console) m_console->append_line(message, "error");
        });
        connect(viewport, &RecaverViewport::stateChanged, this, [this, viewport] {
            if (active_native_viewport() == viewport) m_console->setViewportLuaReady(viewport->isSimulating());
        });
        connect(viewport, &RecaverViewport::sceneModified, this, [this, path]() {
            auto scene = m_native_scenes.find(path);
            if (scene == m_native_scenes.end()) return;
            scene->edited = true;
            m_user_text_paths.remove(path);
            m_dirty_scripts.insert(path);
            m_scene_struct_dirty.insert(path);
            invalidate_graph_view();
            refresh_tab_labels();
        });
        connect(viewport, &RecaverViewport::templateDropped, this,
                [this, viewport](const QString& name, const QVector3D& position) {
            if (active_native_viewport() == viewport) add_native_template(name, position);
        });
        connect(viewport, &RecaverViewport::modelDropped, this,
                [this, viewport](const QString& model, const QVector3D& position) {
            if (active_native_viewport() == viewport)
                add_native_model(model, QFileInfo(model).completeBaseName(), position);
        });
        connect(viewport, &RecaverViewport::objectModelEditRequested, this, [this, viewport](int index, const QPoint& position) {
            if (active_native_viewport() != viewport) return;
            const auto path = native_object_glb(index);
            if (!path.isEmpty()) edit_native_model(path);
            else show_native_object_menu(index, position);
        });
        connect(viewport, &RecaverViewport::objectMenuRequested, this,
                [this, viewport](int index, const QPoint& position) {
            if (active_native_viewport() == viewport) show_native_object_menu(index, position);
        });
        connect(viewport, &RecaverViewport::stateChanged, this, [this, viewport] {
            if (active_native_viewport() == viewport) {
                refresh_native_template_palette();
                if (m_sync_viewport_toolbar) m_sync_viewport_toolbar();
            }
        });
        connect(viewport, &RecaverViewport::objectSelectionChanged, this, [this, viewport](int) {
            if (active_native_viewport() == viewport && m_sync_viewport_toolbar)
                m_sync_viewport_toolbar();
        });
        connect(viewport, &RecaverViewport::gameLightingChanged, this, [this, viewport](bool) {
            if (active_native_viewport() == viewport && m_sync_viewport_toolbar)
                m_sync_viewport_toolbar();
        });
        connect(viewport, &RecaverViewport::meshEditChanged, this, [this, viewport] {
            if (active_native_viewport() == viewport && m_sync_viewport_toolbar)
                m_sync_viewport_toolbar();
        });
        viewport->openScene(path, tab->resources->directory());
    } else if (tab->refreshAssets && tab->viewport->refreshSceneAssets()) {
        tab->refreshAssets = false;
    }
    if (m_mode_tabs->currentIndex() == Tab3D && scene_has_user_text_edits(path) &&
        !apply_unsaved_scene_text_to_viewport(path))
        set_status_indication(tr("The scene text could not be previewed. Your text edits are still open."), "#F59E0B", 5000);
}

bool RubyMainWindow::save_native_scene(const QString& path) {
    auto tab = m_native_scenes.find(path);
    if (tab == m_native_scenes.end() || !tab->viewport->hasScene()) {
        set_status_indication(tr("The scene has not finished loading."), "#F59E0B", 4000);
        return false;
    }
    const QByteArray bytes = tab->viewport->sceneBytes();
    std::string error;
    if (bytes.isNull() || !av::scene_save_bytes(QFile::encodeName(path).toStdString(),
            {bytes.constData(), static_cast<std::size_t>(bytes.size())}, &error)) {
        const auto detail = bytes.isNull() ? tr("The scene could not be serialized.") : QString::fromStdString(error);
        set_status_indication(tr("Scene save failed for %1. %2").arg(path, detail), "#EF4444", 5000);
        return false;
    }
    tab->edited = false;
    m_dirty_scripts.remove(path);
    m_user_text_paths.remove(path);
    m_scene_text_synced.remove(path);
    // A previously opened text buffer must be refreshed from the saved bytes.
    // Keep the redraw marker until the text tab next needs that representation.
    m_scene_struct_dirty.insert(path);
    if (m_script_ide->current_file_path() == path)
        m_script_ide->document()->setModified(false);
    refresh_tab_labels();
    finish_scene_save(path, bytes);
    return true;
}
#endif

void RubyMainWindow::onLaunchGame() {
    QString path;
    if (m_active_doc >= 0 && m_active_doc < m_docs.size() && m_docs[m_active_doc].kind == "scene") {
        path = m_docs[m_active_doc].path;
        snapshot_active_script();
        if (m_dirty_scripts.contains(path)) {
            onSaveFile();
            if (m_dirty_scripts.contains(path)) return;
        }
    }
    start_game(path);
}

void RubyMainWindow::onLaunchReCaverStandalone() {
    start_game({});
}

void RubyMainWindow::start_game(const QString& scenePath) {
    if (m_recaver_process && m_recaver_process->state() != QProcess::NotRunning) {
        set_status_indication(tr("ReCaver is already running."), "#F59E0B", 3000);
        return;
    }
    QString executable = get_recaver_executable();
    if (executable.isEmpty()) {
        onConfigureReCaverPath();
        executable = get_recaver_executable();
        if (executable.isEmpty()) return;
    }
    QStringList args;
    if (!scenePath.isEmpty()) {
        QString error;
        m_launch_resources = resources_for_scene(scenePath, true, error);
        if (!m_launch_resources) {
            set_status_indication(error, "#EF4444", 6000);
            return;
        }
        args << "--assets" << m_launch_resources->directory()
             << "--scene" << QFileInfo(scenePath).completeBaseName();
    } else {
        auto& projects = ProjectManager::instance();
        const auto local = ProjectManager::resource_directory(workspace_root());
        const QDir resources(local);
        const auto assets = !local.isEmpty() && resources.exists("menu.scene") &&
                            resources.exists("game_common_atlas.atlas")
            ? resources.absolutePath() : projects.vanilla_resources_dir();
        if (!assets.isEmpty()) args << "--assets" << assets;
    }
    if (!m_recaver_process) {
        m_recaver_process = new QProcess(this);
        connect(m_recaver_process, &QProcess::readyReadStandardOutput, this, &RubyMainWindow::read_game_console);
        connect(m_recaver_process, &QProcess::readyReadStandardError, this, [this] {
            const auto output = QString::fromUtf8(m_recaver_process->readAllStandardError()).trimmed();
            if (!output.isEmpty()) m_console->append_line("[ReCaver] " + output);
        });
        connect(m_recaver_process, &QProcess::started, this, [this]() {
            m_title_bar->set_running_state(true);
            set_status_indication(tr("Game launched."), "#22C55E", 3000);
            const auto pid = m_recaver_process->processId();
            QTimer::singleShot(5000, this, [this, pid] {
                if (m_recaver_process->processId() == pid && !m_game_console_ready)
                    m_console->setGameLuaStatus(tr("SwLua unavailable in this build"), false);
            });
        });
        connect(m_recaver_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) {
                set_status_indication(m_recaver_process->errorString(), "#EF4444", 5000);
                m_title_bar->set_running_state(false);
                m_launch_resources.reset();
                m_console->setGameLuaStatus(tr("Game could not start"), false);
            }
        });
        connect(m_recaver_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus) {
            read_game_console();
            if (m_game_command_pending) m_console->appendLuaResult(true, false, tr("Game exited before replying."));
            m_game_console_ready = false;
            m_game_command_pending = false;
            m_console->setGameLuaStatus(tr("Game stopped"), false);
            m_title_bar->set_running_state(false);
            m_launch_resources.reset();
            set_status_indication(tr("Game exited with code %1.").arg(code), "#8B949E", 4000);
        });
    }
    m_game_console_buffer.clear();
    m_game_console_ready = false;
    m_game_command_pending = false;
    m_console->setGameLuaStatus(tr("Connecting to game"), false);
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("RECAVER_STUDIO_CONSOLE"), QStringLiteral("1"));
    m_recaver_process->setProcessEnvironment(environment);
    m_recaver_process->setWorkingDirectory(QFileInfo(executable).absolutePath());
    m_recaver_process->start(executable, args);
}

void RubyMainWindow::read_game_console() {
    constexpr auto prefix = "@ruby-lua:";
    m_game_console_buffer += m_recaver_process->readAllStandardOutput();
    qsizetype start = 0;
    for (qsizetype end; (end = m_game_console_buffer.indexOf('\n', start)) >= 0; start = end + 1) {
        auto line = m_game_console_buffer.mid(start, end - start).trimmed();
        if (line.isEmpty()) continue;
        if (line == QByteArray(prefix) + "ready") {
            m_game_console_ready = true;
            m_console->setGameLuaStatus(tr("Game connected"), true);
        } else if (line.startsWith(prefix) && m_game_command_pending) {
            line.remove(0, static_cast<qsizetype>(strlen(prefix)));
            const bool ok = line.startsWith("ok:");
            const bool fail = line.startsWith("error:");
            if (ok || fail) {
                m_game_command_pending = false;
                m_console->appendLuaResult(true, ok, QString::fromUtf8(QByteArray::fromHex(line.mid(ok ? 3 : 6))));
            }
        } else {
            m_console->append_line("[ReCaver] " + QString::fromUtf8(line));
        }
    }
    if (start) m_game_console_buffer.remove(0, start);
    if (m_game_console_buffer.size() > 256 * 1024) m_game_console_buffer.clear();
}

void RubyMainWindow::onStopReCaver() {
    if (m_recaver_process && m_recaver_process->state() != QProcess::NotRunning) {
        auto* process = m_recaver_process;
        const auto pid = process->processId();
        process->terminate();
        set_status_indication(tr("Stopping ReCaver…"), "#8B949E", 3000);
        QTimer::singleShot(1000, process, [process, pid] {
            if (process->state() != QProcess::NotRunning && process->processId() == pid)
                process->kill();
        });
    }
}

void RubyMainWindow::set_status_indication(const QString& text, const QString& color_hex, int timeout_ms) {
    if (!m_status_label) return;

    QString color = color_hex;
    if (color.isEmpty()) {
        if (text.contains("success", Qt::CaseInsensitive)) {
            color = "#4ade80"; // green
        } else if (text.contains("fail", Qt::CaseInsensitive) || text.contains("error", Qt::CaseInsensitive) || text.contains("blocked", Qt::CaseInsensitive)) {
            color = "#f87171"; // red
        } else if (text.contains("Saved", Qt::CaseInsensitive)) {
            color = "#38bdf8"; // sky blue
        } else {
            color = "#cbd5e1"; // slate
        }
    }

    const QColor swatch(color);
    const int hue = swatch.hsvHue();
    const char* tone = "neutral";
    if (swatch.isValid() && swatch.saturation() > 70) {
        if (hue < 20 || hue >= 330) tone = "error";
        else if (hue < 70) tone = "warning";
        else if (hue < 170) tone = "success";
        else tone = "info";
    }
    if (m_status_label->property("tone").toString() != QLatin1StringView(tone)) {
        m_status_label->setProperty("tone", tone);
        m_status_label->style()->unpolish(m_status_label);
        m_status_label->style()->polish(m_status_label);
    }
    m_status_label->setText(text);
    m_status_label->setToolTip(text);

    if (m_status_timer) {
        m_status_timer->stop();
    }
    if (timeout_ms > 0) {
        if (!m_status_timer) {
            m_status_timer = new QTimer(this);
            m_status_timer->setSingleShot(true);
            connect(m_status_timer, &QTimer::timeout, this, [this]() {
                if (m_status_label) {
                    set_status_indication(tr("Ready"), QString(), 0);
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
        QString p = QDir(ProjectManager::resource_directory(workspace_root())).filePath(target);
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
    if (m_active_doc < 0) {
        set_status_indication(tr("Open a document to use Authoring Tools."), QString(), 3500);
        return;
    }
    m_mode_tabs->setTabVisible(TabTools, true);
    m_mode_tabs->setCurrentIndex(TabTools);
}

void RubyMainWindow::onOpenDesktopIntegration() {
    ruby::editor::DesktopIntegrationDialog dlg(this);
    dlg.exec();
}

void RubyMainWindow::onOpenProject() {
    const auto directory = QFileDialog::getExistingDirectory(this, tr("Open Project"));
    if (!directory.isEmpty()) onOpenRecentProject(directory);
}

void RubyMainWindow::onOpenFolder() {
    const auto path = QFileDialog::getExistingDirectory(this, tr("Open Folder"), workspace_root());
    if (!path.isEmpty()) open_folder_workspace(path);
}

void RubyMainWindow::onAddFolderProject() {
    const auto path = QFileDialog::getExistingDirectory(this, tr("Add Folder as Project"), workspace_root());
    if (path.isEmpty()) return;
    QString error;
    if (!ProjectManager::instance().add_folder_project(path, &error)) {
        set_status_indication(error, "#EF4444", 5000);
        return;
    }
    onOpenRecentProject(path);
}

void RubyMainWindow::open_folder_workspace(const QString& folder) {
    const QFileInfo info(folder);
    const auto root = info.canonicalFilePath();
    if (root.isEmpty() || !info.isDir() || !info.isReadable()) {
        set_status_indication(tr("Could not read folder %1.").arg(folder), "#EF4444", 5000);
        return;
    }
    auto& projects = ProjectManager::instance();
    const bool switching = root != m_folder_workspace || projects.has_project();
    if (switching) {
        save_project_session();
        if (!close_all_documents(false)) return;
        if (projects.has_project()) projects.close_project();
        m_folder_workspace = root;
        ruby::git::RubyGit::init_or_open({});
        ruby::core::ProjectContext::instance().set_project_dir(root.toStdString());
    }
    m_asset_browser->set_root_path(root);
    m_asset_dock->show();
    m_asset_dock->raise();
    refresh_workspace_context();
    projects.remember_workspace(root, true);
    if (switching) load_project_session();
    save_project_session();
    set_status_indication(tr("Opened folder %1.").arg(QDir::toNativeSeparators(root)), "#38bdf8", 4000);
}

void RubyMainWindow::onOpenFile() {
    QString file = QFileDialog::getOpenFileName(this, "Open Swordigo Asset", QString(),
        "Swordigo Assets (*.pod *.POD *.wmesh *.glb *.GLB *.gltf *.GLTF *.obj *.OBJ *.pvr *.PVR *.tex *.TEX *.png *.PNG *.jpg *.JPG *.scl *.SCL *.scene *.SCENE *.scn *.SCN *.lua *.LUA *.swdm *.SWDM *.gmesh *.gdata *.GDATA *.gopt *.GOPT *.gplayer *.GPLAYER *.gstate *.GSTATE *.scmap *.SCMAP *.sounds *.SOUNDS *.fnt *.FNT *.atlas *.ATLAS *.fr *.FR);;FileRift Markdown (*.md);;All Files (*)");
    if (!file.isEmpty()) {
        open_external_file(file);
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
#if AEVORA_HAS_RECAVER
    if (m_active_doc >= 0 && m_docs[m_active_doc].kind == "model" &&
        m_model_sketch && m_model_sketch->editing()) {
        m_model_sketch->save();
        return;
    }
#endif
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

    if (doc.kind == "scmap") {
        if (m_scmap_view) {
            QByteArray data = scmap::encode_bytes(m_scmap_view->get_map());
            QSaveFile f(doc.path);
            if (f.open(QIODevice::WriteOnly) && f.write(data) == data.size() && f.commit()) {
                m_dirty_scripts.remove(doc.path);
                refresh_tab_labels();
                set_status_indication(tr("Saved %1").arg(QFileInfo(doc.path).fileName()), "#38bdf8", 4000);
                return;
            }
            set_status_indication(tr("Could not save %1. %2").arg(QFileInfo(doc.path).fileName(), f.errorString()),
                                  "#EF4444", 5000);
            return;
        }
    }

    if (doc.kind == "gamedata") {
        if (m_gamedata_editor) {
            QByteArray data = m_gamedata_editor->encode_bytes();
            QSaveFile f(doc.path);
            if (f.open(QIODevice::WriteOnly) && f.write(data) == data.size() && f.commit()) {
                m_gamedata_editor->mark_clean();
                m_dirty_scripts.remove(doc.path);
                refresh_tab_labels();
                set_status_indication(tr("Saved %1").arg(QFileInfo(doc.path).fileName()), "#38bdf8", 4000);
                return;
            }
            set_status_indication(tr("Could not save %1. %2").arg(QFileInfo(doc.path).fileName(), f.errorString()),
                                  "#EF4444", 5000);
            return;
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
    const bool markdown = QFileInfo(doc.path).suffix().compare("md", Qt::CaseInsensitive) == 0;
    const bool is_binary_format = is_scene || !fr_type.isEmpty() ||
                                  (!markdown && !m_script_types.value(doc.path).isEmpty());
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
#if AEVORA_HAS_RECAVER
        if (!scene_has_user_text_edits(target)) {
            save_native_scene(target);
            return;
        }
#else
        const bool in_viewport_mode = (m_mode_tabs && m_mode_tabs->currentIndex() == 0);
        if (!in_viewport_mode && scene_has_user_text_edits(target)) {
            set_status_indication("Saving FileRift text edits; the 3D view reloads from disk after save.", "#38bdf8", 3000);
        } else {
            save_scene_doc_structured(idx);
            return;
        }
#endif
    }

    // Default path: persist the FileRift-encoded editor buffer (script or
    // scene markup). Re-encoding writes binary the engine can load.
    if (m_script_ide->current_file_path() != target) {
        snapshot_active_script();
        load_doc_into_ide(idx);
    }
    QByteArray savedScene;
    if (m_script_ide->save_file({}, is_scene ? &savedScene : nullptr)) {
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
#if AEVORA_HAS_RECAVER
        if (is_scene) {
            auto tab = m_native_scenes.find(path);
            if (tab != m_native_scenes.end()) {
                tab->edited = false;
                tab->previewedMarkup.clear();
                tab->viewport->openScene(path, tab->resources->directory());
            }
            m_scene_struct_dirty.remove(path);
        }
#endif
        if (is_scene) m_scene_text_synced.remove(path);
        if (m_scene_sync_timer) m_scene_sync_timer->stop();
        m_scene_sync_pending_path.clear();
        commit_pending_scene_undo();
        if (is_scene) {
            finish_scene_save(path, savedScene);
            return;
        }
        const QString repo = ruby::git::RubyGit::repo_path();
        const QString relative = repo.isEmpty() ? QString() : QDir(repo).relativeFilePath(path);
        if (!relative.isEmpty() && !QDir::isAbsolutePath(relative) && relative != ".." && !relative.startsWith("../")) {
            auto* completion = new QFutureWatcher<void>(this);
            connect(completion, &QFutureWatcher<void>::finished, this, [this, completion] {
                if (m_history) m_history->refresh();
                completion->deleteLater();
            });
            completion->setFuture(QtConcurrent::run([repo, relative] {
                if (ruby::git::RubyGit::repo_path() == repo)
                    ruby::git::RubyGit::commit_file(relative, "Save checkpoint: " + QFileInfo(relative).fileName());
            }));
        }

        set_status_indication(tr("Saved %1").arg(QFileInfo(path).fileName()), "#38bdf8", 4000);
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
    if (!m_script_buffers.contains(path)) return false;
    if (!scene_has_user_text_edits(path)) return true;   // nothing new to show

    QString markup = m_script_buffers.value(path);
#if AEVORA_HAS_RECAVER
    auto tab = m_native_scenes.find(path);
    if (tab == m_native_scenes.end()) return false;
    if (tab->previewedMarkup == markup) return true;
#endif
    std::string binary;
    try {
        binary = ruby::filerift::EncodeDocument(markup.toStdString(), "scene");
        if (binary.empty()) return false;   // never preview an empty re-encode
        const std::string roundtrip = ruby::filerift::DecodeDocument(binary, "scene");
        if (roundtrip.empty()) return false;
    } catch (...) {
        return false;
    }

#if AEVORA_HAS_RECAVER
    if (!tab->viewport->openSceneBytes(path, tab->resources->directory(), QByteArray::fromStdString(binary))) return false;
    tab->previewedMarkup = m_script_buffers.value(path);
    return true;
#else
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
#endif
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
#if AEVORA_HAS_RECAVER
    if (auto* viewport = active_native_viewport()) {
        const auto path = m_docs[m_active_doc].path;
        if (!viewport->hasScene() || viewport->isSimulating() || scene_has_user_text_edits(path)) {
            set_status_indication(tr("Return to authoring and save scene text edits before adding terrain."),
                                  "#F59E0B", 5000);
            return;
        }
        const QVector3D position(static_cast<float>(pos_x), static_cast<float>(pos_y), static_cast<float>(depth));
        if (!viewport->appendObject(scene_bytes, identifier, position))
            set_status_indication(tr("Could not add this terrain to the scene."), "#EF4444", 5000);
        return;
    }
#endif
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
    const bool redo = event->key() == Qt::Key_Y ||
        (event->key() == Qt::Key_Z && event->modifiers().testFlag(Qt::ShiftModifier));
#if AEVORA_HAS_RECAVER
    if (auto* viewport = active_native_viewport()) {
        if (redo) viewport->redo();
        else viewport->undo();
        return true;
    }
#endif
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) return false;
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
#if AEVORA_HAS_RECAVER
    if (active_native_viewport()) {
        add_native_template(template_name);
        return;
    }
#endif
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
#if AEVORA_HAS_RECAVER
    if (active_native_viewport()) {
        add_native_model(pod_path, display_name);
        return;
    }
#endif
    if (!m_viewport_3d || !m_viewport_3d->has_scene()) return;
    const int idx = m_viewport_3d->add_model_object(pod_path, display_name);
    if (idx >= 0) {
        refresh_scene_templates();
        ruby::core::ProjectContext::instance().set_selected_object(idx);
    }
}

#if AEVORA_HAS_RECAVER
void RubyMainWindow::add_native_model(const QString& path, const QString& displayName,
                                      std::optional<QVector3D> placement) {
    auto* viewport = active_native_viewport();
    if (!viewport) return;
    const auto scenePath = m_docs[m_active_doc].path;
    if (!native_scene_editable()) {
        set_status_indication(tr("Return to authoring and save scene text edits before adding a model."),
                              "#F59E0B", 5000);
        return;
    }
    const auto resources = m_native_scenes.value(scenePath).resources;
    const QFileInfo input(path);
    const QString name = displayName.isEmpty() ? input.completeBaseName() : displayName;
    const QString extension = input.suffix().toLower();
    if (extension == "wmesh") {
        boost::shared_ptr<Caver::WorldMeshAsset> mesh(new Caver::WorldMeshAsset);
        if (!mesh->LoadFromWMesh(path.toStdString()) || mesh->IsEmpty() ||
            !viewport->appendWorldMeshObject({}, mesh, name, false, placement)) {
            set_status_indication(tr("Couldn't place WorldMesh %1.").arg(input.fileName()), "#EF4444", 6000);
        } else {
            set_status_indication(tr("Added %1 as a local WorldMesh.").arg(name), "#22C55E", 4000);
        }
        return;
    }
    QString modelFile = path;
    QMap<QString, QString> sidecars;
    std::optional<QTemporaryDir> conversion;
    if (extension == "fbx" || extension == "obj" || extension == "gltf") {
        conversion.emplace();
        if (!conversion->isValid()) {
            set_status_indication(tr("Could not create a model conversion directory."), "#EF4444", 5000);
            return;
        }
        modelFile = conversion->filePath(input.completeBaseName() + ".pod");
        std::vector<std::string> textures;
        std::string error;
        const av::PodConvertOptions options;
        const auto source = path.toStdString();
        const auto output = modelFile.toStdString();
        const bool ok = extension == "fbx" ? av::fbx_to_pod(source, output, options, &textures, &error) :
                        extension == "obj" ? av::obj_to_pod(source, output, options, &textures, &error) :
                        av::glb_to_pod(source, output, options, &textures, nullptr, &error);
        if (!ok) {
            set_status_indication(tr("Model conversion failed. %1").arg(QString::fromStdString(error)),
                                  "#EF4444", 6000);
            return;
        }
        for (const auto& texture : textures) {
            const QString relative = QString::fromStdString(texture);
            sidecars.insert(relative, conversion->filePath(relative));
        }
    } else if (extension == "pod") {
        const auto model = av::pod_load(path.toStdString());
        if (model.meshes.empty()) {
            set_status_indication(tr("This POD has no model geometry."), "#EF4444", 5000);
            return;
        }
        for (const auto& texture : model.texture_filenames) {
            const QString relative = QDir::cleanPath(QString::fromStdString(texture));
            if (relative.isEmpty() || QDir::isAbsolutePath(relative) ||
                relative.startsWith("../") || relative == ".." || relative.contains('\\'))
                continue;
            const auto dot = relative.lastIndexOf('.');
            const QString stem = dot > relative.lastIndexOf('/') ? relative.left(dot) : relative;
            const QString nativeTex = stem + ".tex.png";
            const QString nativePvr = stem + ".pvr";
            const QString png = input.dir().filePath(stem + ".png");
            if (QFileInfo(input.dir().filePath(nativeTex)).isFile()) {
                sidecars.insert(nativeTex, input.dir().filePath(nativeTex));
            } else if (QFileInfo(input.dir().filePath(nativePvr)).isFile()) {
                sidecars.insert(nativePvr, input.dir().filePath(nativePvr));
            } else if (QFileInfo(png).isFile()) {
                if (!conversion) conversion.emplace();
                const auto encoded = conversion->filePath(nativeTex);
                std::string reason;
                if (!conversion->isValid() ||
                    !av::png_to_model_texture(png.toStdString(), encoded.toStdString(), &reason)) {
                    set_status_indication(tr("Could not prepare %1. %2")
                        .arg(QFileInfo(png).fileName(), QString::fromStdString(reason)), "#EF4444", 5000);
                    return;
                }
                sidecars.insert(nativeTex, encoded);
            }
        }
    }
    QStringList created;
    QString error;
    const auto key = resources->publishModel(modelFile, sidecars, created, error);
    if (key.isEmpty()) {
        set_status_indication(error, "#EF4444", 6000);
        return;
    }
    const auto position = placement.value_or(viewport->placementPoint());
    bool placed;
    if (extension == "glb") {
        placed = viewport->appendGLB(key, name, position);
    } else {
        av::SceneData single;
        single.objects.push_back(av::scene_build_model_object(key.toStdString(), name.toStdString()));
        placed = viewport->appendObject(QByteArray::fromStdString(av::scene_serialize(single)),
                                        name, position, true);
    }
    if (!placed) {
        for (const auto& file : created)
            QFile::remove(file);
        set_status_indication(tr("ReCaver could not load model geometry from %1.").arg(input.fileName()),
                              "#EF4444", 6000);
        return;
    }
    set_status_indication(tr("Added %1 to the scene.").arg(name), "#22C55E", 4000);
}
#endif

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
#if AEVORA_HAS_RECAVER
            cache_file = cache_dir + "filerift/source-v2-" + QString::fromLatin1(hash) + ".txt";
#else
            cache_file = cache_dir + "filerift/" + QString::fromLatin1(hash) + ".txt";
#endif
            QFile cf(cache_file);
            if (cf.open(QIODevice::ReadOnly | QIODevice::Text)) {
                return QString::fromUtf8(cf.readAll());
            }
        }

        const QString content = QString::fromStdString(ruby::filerift::DecodeDocument(binary, "scene"));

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

    const auto bytes = QByteArray::fromStdString(av::scene_serialize(m_viewport_3d->scene()));
    std::string error;
    if (!av::scene_save_bytes(QFile::encodeName(path).toStdString(),
            {bytes.constData(), static_cast<std::size_t>(bytes.size())}, &error)) {
        set_status_indication(tr("Scene save failed. %1").arg(QString::fromStdString(error)), "#f87171", 5000);
        return;
    }
    m_viewport_3d->mark_scene_saved(path.toStdString());
    m_user_text_paths.remove(path);
    m_scene_struct_dirty.remove(path);
    m_dirty_scripts.remove(path);
    m_scene_text_synced.remove(path);
    sync_scene_text_buffer(path, /*from_disk=*/true);
    refresh_tab_labels();
    finish_scene_save(path, bytes);
}

void RubyMainWindow::finish_scene_save(const QString& path, const QByteArray& bytes) {
    auto& project = ProjectManager::instance();
    const QString name = QFileInfo(path).fileName();
    const QString repo = ruby::git::RubyGit::repo_path();
    const QString relative = repo.isEmpty() ? QString() : QDir(repo).relativeFilePath(path);
    const bool canCheckpoint = !relative.isEmpty() && !QDir::isAbsolutePath(relative) &&
                               relative != ".." && !relative.startsWith("../");
    const QString cache = project.studio_cache_dir();
    const QString backupFolder = QDir(cache).filePath("backups");
    const bool backup = !cache.isEmpty() && QDir().mkpath(backupFolder);
    set_status_indication(tr("Saved %1").arg(name), "#38bdf8", 4000);
    if (m_console) m_console->append_line(tr("Saved scene %1").arg(path));
    if (m_asset_browser) m_asset_browser->refresh_now();

    auto* completion = new QFutureWatcher<void>(this);
    connect(completion, &QFutureWatcher<void>::finished, this, [this, completion] {
        if (m_history) m_history->refresh();
        completion->deleteLater();
    });
    completion->setFuture(QtConcurrent::run([bytes, backup, backupFolder, name, repo, relative, canCheckpoint]() {
        if (backup)
            av::scene_save_bytes(QFile::encodeName(QDir(backupFolder).filePath(name + ".bak")).toStdString(),
                                 {bytes.constData(), static_cast<std::size_t>(bytes.size())});
        if (canCheckpoint && ruby::git::RubyGit::repo_path() == repo)
            ruby::git::RubyGit::commit_file(relative, "Save checkpoint: " + name);
    }));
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

#if AEVORA_HAS_RECAVER
void RubyMainWindow::optimizeModelForRuntime(const QString& path) {
    const QFileInfo model(path);
    if (m_runtime_cook_active || !model.isFile() || model.suffix().compare("glb", Qt::CaseInsensitive) != 0)
        return;
    const QString source = model.absoluteFilePath();
    if (m_model_sketch && m_model_sketch->dirty(source)) {
        set_status_indication(tr("Save the source GLB before optimizing it."), "#F59E0B", 5000);
        return;
    }
    const QString output = model.absoluteDir().filePath(model.completeBaseName() + ".glbo");
    const QFileInfo existing(output);
    if (existing.isSymLink() || (existing.exists() && !existing.isFile())) {
        set_status_indication(tr("The GLBO output path is already in use."), "#EF4444", 6000);
        return;
    }
    if (existing.exists() && QMessageBox::question(this, tr("Replace Runtime Asset"),
            tr("Replace %1 with a fresh runtime build from %2?").arg(existing.fileName(), model.fileName()),
            QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes)
        return;

    struct CookResult {
        bool success;
        QString report;
    };
    m_runtime_cook_active = true;
    if (m_model_optimize_btn)
        m_model_optimize_btn->setEnabled(false);
    set_status_indication(tr("Optimizing %1 for ReCaver…").arg(model.fileName()), QString(), 0);

    auto* completion = new QFutureWatcher<CookResult>(this);
    connect(completion, &QFutureWatcher<CookResult>::finished, this, [this, completion, output] {
        const CookResult result = completion->result();
        completion->deleteLater();
        m_runtime_cook_active = false;
        if (m_model_optimize_btn)
            m_model_optimize_btn->setEnabled(true);
        const auto message = result.success
            ? tr("Built %1").arg(QFileInfo(output).fileName())
            : tr("Runtime optimization failed");
        const auto details = result.report.isEmpty() ? message : tr("%1. %2").arg(message, result.report);
        set_status_indication(details, result.success ? "#4ade80" : "#EF4444", 8000);
        if (m_console)
            m_console->append_line(tr("%1 (%2)").arg(details, output));
        if (result.success && m_asset_browser)
            m_asset_browser->refresh_now();
    });
    completion->setFuture(QtConcurrent::run([source, output] {
        std::string report;
#ifdef CAVER_BASIS_ENCODER
        const bool success = Caver::GLBLoader::CookRuntimeAssetV2(
            source.toStdString(), output.toStdString(), Caver::BasisTexture::EncodeForRuntime, &report);
#else
        const bool success = Caver::GLBLoader::CookRuntimeAsset(
            source.toStdString(), output.toStdString(), &report);
#endif
        return CookResult{success, QString::fromStdString(report)};
    }));
}
#endif

void RubyMainWindow::openModelInBlender(const QString& path) {
#if AEVORA_HAS_RECAVER
    if (m_model_sketch->dirty(path) && !m_model_sketch->saveDocument(path))
        return;
#endif
    QString resources = ProjectManager::resource_directory(
        ProjectManager::workspace_for_file(path, workspace_root()));
    if (resources.isEmpty())
        resources = ProjectManager::instance().vanilla_resources_dir();
    ruby::openBlenderBridge(this, path, resources, [this](const QString& target) {
#if AEVORA_HAS_RECAVER
        const int document = find_document(target);
        return !m_model_sketch->dirty(document >= 0 ? m_docs[document].path : target);
#else
        (void)target;
        return true;
#endif
    }, [this](const QString& saved) {
        const int document = find_document(saved);
#if AEVORA_HAS_RECAVER
        for (auto& tab : m_native_scenes) tab.refreshAssets = true;
        if (document >= 0) m_model_sketch->finish(m_docs[document].path);
#endif
        if (document >= 0 && m_active_doc == document)
            activate_document(document);
    }, [this](const QString& message, bool error) {
        set_status_indication(message, error ? QStringLiteral("#ec776f") : QStringLiteral("#65c18c"), 8000);
    });
}

void RubyMainWindow::onFileSelectedInBrowser(const QString& file_path) {
    open_document(file_path);
}

// ── IDE-style multi-document layer ─────────────────────────────────────────
QString RubyMainWindow::kind_of_file(const QString& path) const {
    const QString ext = QFileInfo(path).suffix().toLower();
    if (ext == "scmap") return "scmap";
    if (ext == "gdata" || ext == "gamedata") return "gamedata";
#if AEVORA_HAS_RECAVER
    if (ext == "wmesh") return "model";
#endif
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

void RubyMainWindow::open_external_file(const QString& path) {
    const QFileInfo file(path);
    const auto absolute = file.canonicalFilePath();
    if (absolute.isEmpty()) return;
    auto& projects = ProjectManager::instance();
    if (file.isDir()) {
        if (projects.is_project_directory(absolute))
            onOpenRecentProject(absolute);
        else
            open_folder_workspace(absolute);
        return;
    }
    if (workspace_root().isEmpty() && !m_loading_doc) {
        const auto root = ProjectManager::workspace_for_file(absolute);
        if (projects.is_project_directory(root))
            onOpenRecentProject(root);
        else
            open_folder_workspace(root);
    }
    open_document(absolute);
    if (m_asset_browser) m_asset_browser->select_and_reveal_file(absolute);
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
    QString path = QDir::cleanPath(raw_path);
    const QFileInfo asset(path);
    if (asset.suffix().compare("glbo", Qt::CaseInsensitive) == 0) {
        const QString sourceName = asset.completeBaseName() + ".glb";
        const QDir directory = asset.absoluteDir();
        QString source = directory.filePath(sourceName);
        if (!QFileInfo(source).isFile()) {
            source.clear();
            for (const auto& sibling : directory.entryInfoList(QDir::Files)) {
                if (sibling.fileName().compare(sourceName, Qt::CaseInsensitive) == 0) {
                    source = sibling.absoluteFilePath();
                    break;
                }
            }
        }
        if (source.isEmpty()) {
            set_status_indication(tr("Open the source GLB to edit this runtime model."), "#F59E0B", 5000);
            return;
        }
        path = QDir::cleanPath(source);
    }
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
#if AEVORA_HAS_RECAVER
    if (is_scene && m_scene_struct_dirty.contains(doc.path) && !m_user_text_paths.contains(doc.path)) {
        auto tab = m_native_scenes.constFind(doc.path);
        if (tab != m_native_scenes.cend()) {
            const QByteArray bytes = tab->viewport->sceneBytes();
            std::string error;
            const auto text = ruby::filerift::DecodeDocument(bytes.toStdString(), "scene", &error);
            if (!bytes.isNull() && error.empty()) {
                m_script_types[doc.path] = QStringLiteral("scene");
                m_script_buffers[doc.path] = QString::fromStdString(text);
                m_scene_struct_dirty.remove(doc.path);
            }
        }
    }
#endif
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
    if (m_central_stack)
        m_central_stack->setCurrentIndex(m_docs.isEmpty() ? 0 : 1);
    refresh_workspace_context();

    ViewerCaps caps;
    QString active_kind = "none";
    if (m_active_doc >= 0 && m_active_doc < m_docs.size()) {
        active_kind = m_docs[m_active_doc].kind;
        caps = caps_for(active_kind);
    } else {
        // Empty studio: show every editor.
        caps.viewport = caps.ide = caps.texture = caps.audio = true;
    }

#if AEVORA_HAS_RECAVER
    refresh_native_template_palette();
    const auto tab = m_active_doc >= 0 && m_active_doc < m_docs.size()
        ? m_native_scenes.constFind(m_docs[m_active_doc].path) : m_native_scenes.cend();
    const bool nativeScene = active_kind == "scene" && tab != m_native_scenes.cend();
    if (nativeScene)
        m_3d_stack->setCurrentWidget(tab->viewport);
    else if (active_kind == "model" || active_kind == "texture")
        m_3d_stack->setCurrentWidget(m_recaver_model_viewport);
    else
        m_3d_stack->setCurrentIndex(StackNotice);
    if (nativeScene && m_mode_tabs->currentIndex() == Tab3D) {
        m_inspector_stack->setCurrentWidget(tab->inspector);
        m_outliner_stack->setCurrentWidget(tab->inspector->outliner());
        m_world_mesh_stack->setCurrentWidget(tab->inspector->worldMesh());
    } else {
        if (active_kind == "model" && m_model_sketch && m_model_sketch->editing()) {
            m_inspector_stack->setCurrentWidget(m_model_sketch);
            m_model_sketch->show();
        } else {
            m_inspector_stack->setCurrentIndex(0);
        }
        m_outliner_stack->setCurrentIndex(0);
        m_world_mesh_stack->setCurrentIndex(0);
    }
    m_runtime_panel->setViewport(nativeScene ? tab->viewport : nullptr);
    m_console->setViewportLuaReady(nativeScene && tab->viewport->isSimulating());
#else
    m_3d_stack->setCurrentIndex(caps.viewport ? StackView : StackNotice);
#endif
    m_ide_stack->setCurrentIndex(caps.ide ? StackView : StackNotice);
    m_tex_stack->setCurrentIndex(caps.texture ? StackView : StackNotice);
    m_audio_stack->setCurrentIndex(caps.audio ? StackView : StackNotice);

    if (!AEVORA_HAS_RECAVER || active_kind != "scene") m_3d_notice->setText(notice_for(active_kind, 0));
    if (m_sync_viewport_toolbar) m_sync_viewport_toolbar();
    m_ide_notice->setText(notice_for(active_kind, 1));
    m_tex_notice->setText(notice_for(active_kind, 2));
    m_audio_notice->setText(notice_for(active_kind, 4));
    m_graph_notice->setText(notice_for(active_kind, TabGraph));

    // A graph of a real scene is not free to build (it parses the whole
    // document), so it is only built while the tab is actually on screen. The
    // notice text above is cheap and always current.
    if (m_mode_tabs->currentIndex() == TabGraph) refresh_graph_view();

    if (m_scmap_inspector_dock && active_kind != "scmap")
        m_scmap_inspector_dock->hide();

    // Animation bar & Model Top Bar are visible when viewing a 3D model in the viewport
    bool is_pod_view = (m_active_doc >= 0 && m_active_doc < m_docs.size()
                        && m_docs[m_active_doc].kind == "model"
                        && m_mode_tabs && m_mode_tabs->currentIndex() == 0);
    if (m_animation_dock) {
        m_animation_dock->setVisible(is_pod_view && m_focused_workspace_state.isEmpty());
    }
    if (m_model_top_bar) {
        m_model_top_bar->setVisible(is_pod_view);
        if (is_pod_view) {
            const QString path = m_docs[m_active_doc].path;
            const QFileInfo fi(path);
            const QString ext = fi.suffix().toLower();
            if (m_model_name_label) m_model_name_label->setText(fi.fileName());
            if (m_model_format_badge) m_model_format_badge->setText(ext.toUpper());
            if (m_model_blender_btn) m_model_blender_btn->setVisible(ruby::blenderSupports(path));
#if AEVORA_HAS_RECAVER
            if (m_model_optimize_btn) m_model_optimize_btn->setVisible(ext == "glb");
#endif
            if (m_model_stats_label) m_model_stats_label->clear();
#if AEVORA_HAS_RECAVER
            if (m_model_stats_label && m_recaver_model_viewport && m_recaver_model_viewport->hasModel()) {
                const QVector3D bMin = m_recaver_model_viewport->boundsMin();
                const QVector3D bMax = m_recaver_model_viewport->boundsMax();
                const float w = std::max(0.0f, bMax.x() - bMin.x());
                const float h = std::max(0.0f, bMax.y() - bMin.y());
                const float d = std::max(0.0f, bMax.z() - bMin.z());
                const int meshes = m_recaver_model_viewport->meshCount();
                const int verts = m_recaver_model_viewport->vertexCount();
                m_model_stats_label->setText(QString(
                    "%1×%2×%3  |  %4 %5, %6 Verts")
                    .arg(QString::number(w, 'f', 1))
                    .arg(QString::number(h, 'f', 1))
                    .arg(QString::number(d, 'f', 1))
                    .arg(meshes)
                    .arg(meshes == 1 ? "Mesh" : "Meshes")
                    .arg(verts));
            }
#else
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
#endif
        }
    }

    if (m_ide_status) {
        QString file = m_active_doc >= 0 && m_active_doc < m_docs.size()
            ? QFileInfo(m_docs[m_active_doc].path).fileName() : QString();
        if (m_ide_status->text().startsWith("No file") || !file.isEmpty())
            m_ide_status->setText(file.isEmpty() ? "No file open"
                : file);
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
#if AEVORA_HAS_RECAVER
        if (auto* viewport = active_native_viewport(); viewport && viewport->hasScene()) {
            const QByteArray bytes = viewport->sceneBytes();
            const auto* begin = reinterpret_cast<const uint8_t*>(bytes.constData());
            g = ruby::graph::build_graph_from_binary({begin, begin + bytes.size()}, path, {}, style);
        } else
#endif
        {
            g = ruby::graph::build_graph_from_file(path, {}, style);
        }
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
        bool dirty = m_dirty_scripts.contains(doc.path);
#if AEVORA_HAS_RECAVER
        dirty = dirty || (m_model_sketch && m_model_sketch->dirty(doc.path));
#endif
        const QString marker = dirty ? "● " : QString();
        if (m_doc_tabs->tabText(i) != marker + name)
            m_doc_tabs->setTabText(i, marker + name);
    }
    refresh_workspace_context();
}

#if AEVORA_HAS_RECAVER
void RubyMainWindow::edit_native_model(const QString& path) {
    open_document(path);
    if (m_active_doc >= 0 && QFileInfo(m_docs[m_active_doc].path) == QFileInfo(path) &&
        m_model_sketch->begin()) {
        m_model_sketch_button->setText(tr("Exit Sketch"));
        sync_views();
        m_inspector_dock->show();
        m_inspector_dock->raise();
    }
}
#endif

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
    ruby::core::ProjectContext::instance().set_project_dir(
        ProjectManager::workspace_for_file(doc.path, workspace_root()).toStdString());
    ruby::core::ProjectContext::instance().set_active_file(doc.path.toStdString());
    if (m_history) {
        m_history->set_target_file(doc.path);
    }

    const bool is_scene = (doc.kind == "scene");
    update_document_modes(m_docs[index], caps);
    const QString sceneLabel = AEVORA_HAS_RECAVER ? tr("Scene") : tr("Legacy Scene");
    m_mode_tabs->setTabText(Tab3D, is_scene ? sceneLabel : tr("3D Preview"));

    // ── 3D Viewport ──
#if AEVORA_HAS_RECAVER
    if (doc.kind != "model") m_recaver_model_viewport->cancelPendingModelLoad();
#endif
    if (caps.viewport) {
        if (doc.kind == "model") {
#if AEVORA_HAS_RECAVER
            auto& projects = ProjectManager::instance();
            const QString localRes = ProjectManager::resource_directory(workspace_root());
            const QString resDir = !localRes.isEmpty() ? localRes : projects.vanilla_resources_dir();
            const bool modelLoaded = m_recaver_model_viewport->openModel(doc.path, resDir);
            m_model_sketch->activate(doc.path, resDir);
            m_model_sketch_button->show();
            m_model_convert_btn->setVisible(!doc.path.endsWith(QStringLiteral(".wmesh"), Qt::CaseInsensitive));
            m_model_sketch_button->setEnabled(ModelSketchPanel::supports(doc.path));
            m_model_sketch_button->setText(m_model_sketch->editing() ? tr("Exit Sketch") : tr("Sketch"));
            m_model_sketch_button->setToolTip(ModelSketchPanel::supports(doc.path)
                ? tr("Open the model for editing") : tr("This model format is view only"));
            if (modelLoaded && m_recaver_model_viewport->modelLoading()) {
                m_animation_controls->set_clips({}, -1);
                m_animation_controls->set_frame_count(0);
                ruby::core::ProjectContext::instance().set_status("Loading 3D Model: " + doc.path);
            } else if (modelLoaded) {
                QStringList clips = m_recaver_model_viewport->animationClips();
                m_animation_controls->set_clips(clips, m_recaver_model_viewport->activeAnimationClip());
                m_animation_controls->set_frame_count(m_recaver_model_viewport->frameCount());
                ruby::core::ProjectContext::instance().set_status("Loaded 3D Model: " + doc.path);
            } else {
                ruby::core::ProjectContext::instance().set_status("Could not load model: " + doc.path);
            }
#else
            if (m_viewport_3d->load_model(doc.path.toStdString())) {
                QStringList clips = m_viewport_3d->animation_clips();
                m_animation_controls->set_clips(clips, m_viewport_3d->active_animation_clip());
                m_animation_controls->set_frame_count(m_viewport_3d->frame_count());
                ruby::core::ProjectContext::instance().set_status("Loaded 3D Model: " + doc.path);
            } else ruby::core::ProjectContext::instance().set_status("Could not load model: " + doc.path);
#endif
        } else if (doc.kind == "scene") {
#if AEVORA_HAS_RECAVER
            open_native_scene(doc.path);
#else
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
#endif
        } else if (doc.kind == "texture") {
#if AEVORA_HAS_RECAVER
            auto& projects = ProjectManager::instance();
            const QString localRes = ProjectManager::resource_directory(workspace_root());
            const QString resDir = !localRes.isEmpty() ? localRes : projects.vanilla_resources_dir();
            m_model_sketch->activate({}, {});
            m_model_sketch_button->hide();
            if (m_recaver_model_viewport->openTexture(doc.path, resDir))
                ruby::core::ProjectContext::instance().set_status("Texture in 3D: " + doc.path);
            else
                ruby::core::ProjectContext::instance().set_status("Could not decode texture: " + doc.path);
#else
            if (m_viewport_3d->load_texture_preview(doc.path.toStdString()))
                ruby::core::ProjectContext::instance().set_status("Texture in 3D: " + doc.path);
            else ruby::core::ProjectContext::instance().set_status("Could not decode texture: " + doc.path);
#endif
        }
        if (doc.has_camera_state && doc.kind != "model" && (!is_scene || !AEVORA_HAS_RECAVER)) {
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
                if (m_scmap_inspector_dock && m_focused_workspace_state.isEmpty()) {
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
            const QSignalBlocker block(m_gamedata_editor);
            if (m_gamedata_editor->load_bytes(f.readAll(), doc.path))
                m_gamedata_editor->mark_clean();
            ruby::core::ProjectContext::instance().set_status("Loaded Game Data: " + doc.path);
        }
    }

    sync_views();
    refresh_tab_labels();
    if (!m_loading_doc) save_project_session();
}

bool RubyMainWindow::close_all_documents(bool persistSession) {
    while (!m_docs.isEmpty()) {
        const auto count = m_docs.size();
        close_document(0, persistSession);
        if (count == m_docs.size()) return false;
    }
    return true;
}

void RubyMainWindow::close_document(int index, bool persist_session) {
    if (index < 0 || index >= m_docs.size()) return;
    snapshot_active_script();
    if (!persist_session) ++m_loading_doc;
    const RubyDocEntry doc = m_docs[index];
#if AEVORA_HAS_RECAVER
    if (m_model_sketch && !m_model_sketch->finish(doc.path)) {
        if (!persist_session && m_loading_doc > 0) --m_loading_doc;
        return;
    }
#endif
    if (m_dirty_scripts.contains(doc.path)) {
        const auto choice = QMessageBox::question(
            this, "Unsaved changes",
            QString("Save changes to %1 before closing?").arg(QFileInfo(doc.path).fileName()),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        if (choice == QMessageBox::Cancel) {
            if (!persist_session && m_loading_doc > 0) --m_loading_doc;
            return;
        }
        if (choice == QMessageBox::Save) {
            m_doc_tabs->setCurrentIndex(index);
            onSaveFile();
            if (m_dirty_scripts.contains(doc.path)) {
                if (!persist_session && m_loading_doc > 0) --m_loading_doc;
                return;
            }
        }
    }

    {
        const QSignalBlocker blocker(m_doc_tabs);
        m_doc_tabs->removeTab(index);
    }
    m_docs.removeAt(index);
#if AEVORA_HAS_RECAVER
    auto tab = m_native_scenes.find(doc.path);
    if (tab != m_native_scenes.end()) {
        delete tab->inspector;
        delete tab->viewport;
        m_native_scenes.erase(tab);
    }
#endif
    m_script_buffers.remove(doc.path);
    m_script_types.remove(doc.path);
    m_dirty_scripts.remove(doc.path);
    m_scene_struct_dirty.remove(doc.path);
    m_scene_text_synced.remove(doc.path);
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
        m_active_doc = -1;
        activate_document(m_doc_tabs->currentIndex());
    }
    refresh_tab_labels();
    if (!persist_session && m_loading_doc > 0) --m_loading_doc;
    if (!m_loading_doc && persist_session) save_project_session();
}

void RubyMainWindow::onModelLoaded(const QString& name, int meshCount, int vertCount) {
    m_inspector->inspect_model_info(name, meshCount, vertCount);
#if AEVORA_HAS_RECAVER
    if (m_model_stats_label && m_recaver_model_viewport && m_recaver_model_viewport->hasModel()) {
        m_animation_controls->set_clips(m_recaver_model_viewport->animationClips(),
                                        m_recaver_model_viewport->activeAnimationClip());
        m_animation_controls->set_frame_count(m_recaver_model_viewport->frameCount());
        ruby::core::ProjectContext::instance().set_status("Loaded 3D Model: " + m_recaver_model_viewport->currentPath());
        const QVector3D bMin = m_recaver_model_viewport->boundsMin();
        const QVector3D bMax = m_recaver_model_viewport->boundsMax();
        const float w = std::max(0.0f, bMax.x() - bMin.x());
        const float h = std::max(0.0f, bMax.y() - bMin.y());
        const float d = std::max(0.0f, bMax.z() - bMin.z());
        if (h > 0.001f || w > 0.001f || d > 0.001f) {
            m_model_stats_label->setText(QString(
                "%1×%2×%3  |  %4 %5, %6 Verts")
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
        return;
    }
#endif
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
    const QString fr_type = filerift_type_for_path(doc.path);
    const bool is_filerift = (doc.kind == "scene" || !fr_type.isEmpty() ||
                              !m_script_types.value(doc.path).isEmpty());

    m_filerift_toggle->setVisible(is_filerift);
    const QSignalBlocker block(m_filerift_toggle);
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
    }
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

