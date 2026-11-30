#include "ruby_main_window.h"
#include "ruby/panels/console_panel.h"
#if AEVORA_HAS_RECAVER
#include "recaver_inspector.h"
#endif

#include "ruby/graph/graphy_scene_builder.h"
#include "studio/project_manager.h"
#include "studio/studio_theme.h"

#include <QDir>
#include <QFileInfo>
#include <QLabel>
#include <QShortcut>
#include <QSignalBlocker>

namespace ruby {

void RubyMainWindow::setup_workspace_navigation(QMenu* viewMenu) {
    auto* rail = new QToolBar(tr("Activity Bar"), this);
    rail->setObjectName("StudioLeftRail");
    rail->setMovable(false);
    rail->setFloatable(false);
    rail->setAllowedAreas(Qt::LeftToolBarArea);
    rail->setIconSize(QSize(17, 17));
    addToolBar(Qt::LeftToolBarArea, rail);

    const QColor iconColor("#8191a9");
    const auto panel = [this, rail, iconColor](QDockWidget* dock, int key, const char* glyph = nullptr) {
        if (!dock) return;
        const auto toggle = [dock] {
            if (dock->toggleViewAction()->isChecked() && !dock->visibleRegion().isEmpty()) {
                dock->hide();
            } else {
                dock->show();
                dock->raise();
            }
        };
        auto* shortcut = new QShortcut(QKeySequence(Qt::CTRL | key), this, toggle);
        if (!glyph) return;

        auto* action = rail->addAction(StudioTheme::fa_icon(glyph, iconColor), dock->windowTitle(), this, toggle);
        action->setCheckable(true);
        action->setToolTip(tr("%1 (%2)").arg(dock->windowTitle(), shortcut->key().toString(QKeySequence::NativeText)));
        connect(dock, &QDockWidget::visibilityChanged, action, &QAction::setChecked);
    };

    panel(m_asset_dock, Qt::Key_1, "\uf07b");
    panel(m_scene_dock, Qt::Key_2, "\uf0e8");
    panel(m_inspector_dock, Qt::Key_3, "\uf0db");
    panel(m_template_palette_dock, Qt::Key_4, "\uf1b3");
    panel(m_console_dock, Qt::Key_5, "\uf120");
    auto* terminalShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+`")), this);
    connect(terminalShortcut, &QShortcut::activated, this, [this] {
        if (m_console_dock->isVisible() && !m_console_dock->visibleRegion().isEmpty()) {
            m_console_dock->hide();
        } else {
            m_console_dock->show();
            m_console_dock->raise();
            m_console->focusCommand();
        }
    });
    panel(m_animation_dock, Qt::Key_6);
#if AEVORA_HAS_RECAVER
    panel(m_runtime_dock, Qt::Key_7, "\uf188");
    if (viewMenu) {
        auto* workspaces = viewMenu->addMenu(tr("Workspaces"));
        workspaces->addAction(tr("Scene"), this, [this] {
            if (!active_native_viewport()) return;
            m_mode_tabs->setCurrentIndex(Tab3D);
            m_scene_dock->show();
            m_inspector_dock->show();
            m_inspector_dock->raise();
        });
        workspaces->addAction(tr("WorldMesh"), this, [this] {
            if (!active_native_viewport()) {
                set_status_indication(tr("Open a scene to edit WorldMesh."), QString(), 3500);
                return;
            }
            m_mode_tabs->setCurrentIndex(Tab3D);
            m_world_mesh_dock->show();
            m_world_mesh_dock->raise();
        });
        workspaces->addAction(tr("Components"), QKeySequence(Qt::CTRL | Qt::Key_8), this, [this] {
            if (!active_native_viewport()) {
                set_status_indication(tr("Open a scene to inspect its components."), QString(), 3500);
                return;
            }
            m_mode_tabs->setCurrentIndex(Tab3D);
            m_inspector_dock->show();
            m_inspector_dock->raise();
            m_native_scenes.value(m_docs[m_active_doc].path).inspector->showComponents();
            if (!m_inspector_dock->isFloating() && m_inspector_dock->width() < 400)
                resizeDocks({m_inspector_dock}, {400}, Qt::Horizontal);
        });
        workspaces->addAction(tr("Source"), this, [this] {
            if (m_mode_tabs->isTabVisible(TabIDE)) m_mode_tabs->setCurrentIndex(TabIDE);
        });
        workspaces->addAction(tr("Debug"), this, [this] {
            if (active_native_viewport()) m_mode_tabs->setCurrentIndex(Tab3D);
            m_console_dock->show();
            m_console_dock->raise();
            m_runtime_dock->show();
            m_runtime_dock->raise();
        });
    }
#else
    panel(m_template_inspector_dock, Qt::Key_8);
#endif
    panel(m_history_dock, Qt::Key_9, "\uf1da");

    auto* spacer = new QWidget(rail);
    spacer->setObjectName("ActivityBarSpacer");
    spacer->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    rail->addWidget(spacer);
    m_focus_workspace_action = rail->addAction(StudioTheme::fa_icon("\uf065", iconColor), tr("Focus Workspace"));
    m_focus_workspace_action->setCheckable(true);
    m_focus_workspace_action->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F12));
    m_focus_workspace_action->setToolTip(tr("Focus Workspace (%1)").arg(
        m_focus_workspace_action->shortcut().toString(QKeySequence::NativeText)));
    connect(m_focus_workspace_action, &QAction::toggled, this, &RubyMainWindow::set_workspace_focused);
    if (viewMenu) viewMenu->addAction(m_focus_workspace_action);

    m_workspace_context = new QLabel(this);
    m_workspace_context->setObjectName("WorkspaceContext");
    m_workspace_context->setTextFormat(Qt::PlainText);
    m_workspace_context->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    statusBar()->addPermanentWidget(m_workspace_context);
    auto& projects = ProjectManager::instance();
    connect(&projects, &ProjectManager::projectOpened, this, &RubyMainWindow::refresh_workspace_context);
    connect(&projects, &ProjectManager::projectClosed, this, &RubyMainWindow::refresh_workspace_context);
    refresh_workspace_context();
}

void RubyMainWindow::set_workspace_focused(bool focused) {
    if (focused) {
        m_focused_workspace_state = saveState();
        for (auto* dock : findChildren<QDockWidget*>(QString(), Qt::FindDirectChildrenOnly))
            dock->hide();
    } else if (!m_focused_workspace_state.isEmpty()) {
        restoreState(m_focused_workspace_state);
        m_focused_workspace_state.clear();
    }
}

void RubyMainWindow::update_document_modes(RubyDocEntry& doc, const ViewerCaps& caps) {
    const bool tools = (doc.kind == "scene" && !AEVORA_HAS_RECAVER) || doc.active_mode_tab == TabTools;
    const bool graph = ruby::graph::is_graphable_document(doc.path.toStdString());
    const bool visible[] = {
        caps.viewport, caps.ide, caps.texture, tools, caps.audio, graph,
        doc.kind == "scmap", doc.kind == "gamedata"
    };

    const QSignalBlocker block(m_mode_tabs);
    for (int tab = Tab3D; tab <= TabGameData; ++tab) {
        if (visible[tab]) m_mode_tabs->setTabVisible(tab, true);
    }
    int target = doc.active_mode_tab;
    if (target < Tab3D || target > TabGameData || !visible[target])
        target = caps.default_tab;
    if (target >= Tab3D) m_mode_tabs->setCurrentIndex(target);
    for (int tab = Tab3D; tab <= TabGameData; ++tab) {
        if (!visible[tab]) m_mode_tabs->setTabVisible(tab, false);
    }
    doc.active_mode_tab = m_mode_tabs->currentIndex();
}

void RubyMainWindow::refresh_workspace_context() {
    if (!m_workspace_context) return;
    const auto& projects = ProjectManager::instance();
    const auto project = projects.current_project();
    const auto root = projects.has_project() ? project.local_path : m_folder_workspace;
    if (m_console) {
        auto directory = root;
        if (directory.isEmpty() && m_active_doc >= 0 && m_active_doc < m_docs.size())
            directory = QFileInfo(m_docs[m_active_doc].path).absolutePath();
        m_console->setWorkingDirectory(directory);
    }
    auto context = projects.has_project() ? project.name : QFileInfo(root).fileName();
    if (context.isEmpty()) context = root.isEmpty() ? tr("No workspace") : QDir::cleanPath(root);
    m_workspace_context->setToolTip(QDir::toNativeSeparators(root));
    if (m_active_doc >= 0 && m_active_doc < m_docs.size()) {
        const auto& doc = m_docs[m_active_doc];
        const QString extension = QFileInfo(doc.path).suffix().toUpper();
        if (!extension.isEmpty()) context += QStringLiteral("   ·   ") + extension;
        if (m_dirty_scripts.contains(doc.path)) context += tr("   ·   Unsaved");
    }
    m_workspace_context->setText(context);
}

} // namespace ruby
