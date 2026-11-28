#include "studio_welcome_dialog.h"
#include "delete_mod_dialog.h"
#include "new_project_wizard.h"
#include "project_manager.h"
#include "studio_theme.h"

#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QStyle>
#include <QFileInfo>
#include <QTabWidget>
#include <QTabBar>
#include <QVBoxLayout>

namespace ruby::editor {

StudioWelcomeDialog::StudioWelcomeDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(tr("RubyGX"));
    resize(740, 485);
    setMinimumSize(490, 380);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 22, 24, 22);
    root->setSpacing(16);

    auto* header = new QHBoxLayout;
    auto* logo = new QLabel(this);
    logo->setPixmap(StudioTheme::app_logo(36));
    auto* title = new QLabel(tr("RubyGX"), this);
    title->setProperty("role", "heading");
    header->addWidget(logo);
    header->addWidget(title);
    header->addStretch();
    root->addLayout(header);

    auto* pages = new QTabWidget(this);
    pages->setDocumentMode(true);
    pages->tabBar()->setDrawBase(false);
    root->addWidget(pages, 1);

    auto* projectPage = new QWidget(pages);
    auto* projectsLayout = new QVBoxLayout(projectPage);
    projectsLayout->setContentsMargins(0, 12, 0, 0);
    projectsLayout->setSpacing(10);
    auto* actions = new QHBoxLayout;
    auto* create = new QPushButton(tr("New Project…"), projectPage);
    create->setProperty("class", "primary");
    auto* openProject = new QPushButton(tr("Open Project…"), projectPage);
    auto* openFolder = new QPushButton(tr("Open Folder…"), projectPage);
    auto* openFile = new QPushButton(tr("Open File…"), projectPage);
    auto* addFolder = new QPushButton(tr("Add Folder as Project…"), projectPage);
    actions->addWidget(create);
    actions->addWidget(openProject);
    actions->addWidget(openFolder);
    actions->addWidget(openFile);
    actions->addWidget(addFolder);
    actions->addStretch();
    projectsLayout->addLayout(actions);
    m_filter = new QLineEdit(projectPage);
    m_filter->setPlaceholderText(tr("Find recent projects and folders"));
    m_filter->setAccessibleName(tr("Filter recent projects and folders"));
    m_filter->setClearButtonEnabled(true);
    projectsLayout->addWidget(m_filter);
    m_projects = new QListWidget(projectPage);
    m_projects->setAlternatingRowColors(true);
    m_projects->setSpacing(2);
    projectsLayout->addWidget(m_projects, 1);
    auto* manage = new QHBoxLayout;
    auto* openRecent = new QPushButton(tr("Open Selected"), projectPage);
    auto* deleteRecent = new QPushButton(tr("Delete Project…"), projectPage);
    manage->addWidget(openRecent);
    manage->addWidget(deleteRecent);
    manage->addStretch();
    projectsLayout->addLayout(manage);
    pages->addTab(projectPage, tr("Projects"));

    auto* settingsPage = new QWidget(pages);
    auto* settings = new QFormLayout(settingsPage);
    settings->setContentsMargins(14, 18, 14, 18);
    settings->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    settings->setSpacing(14);
    const auto pathRow = [&](QLabel*& value, const QString& label, const QString& action) {
        auto* row = new QHBoxLayout;
        value = new QLabel(settingsPage);
        value->setWordWrap(true);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        auto* browse = new QPushButton(action, settingsPage);
        row->addWidget(value, 1);
        row->addWidget(browse);
        settings->addRow(label, row);
        return browse;
    };
    auto* chooseRuntime = pathRow(m_runtime, tr("ReCaver"), tr("Choose Executable…"));
    auto* chooseAssets = pathRow(m_assets, tr("Game assets"), tr("Choose Folder…"));
    pages->addTab(settingsPage, tr("Engine Settings"));

    connect(create, &QPushButton::clicked, this, &StudioWelcomeDialog::create_project);
    connect(openProject, &QPushButton::clicked, this, &StudioWelcomeDialog::open_project);
    connect(openFolder, &QPushButton::clicked, this, [this] {
        const auto path = QFileDialog::getExistingDirectory(this, tr("Open Folder"));
        if (path.isEmpty()) return;
        m_open_as_folder = true;
        m_selected_project_path = path;
        accept();
    });
    connect(openFile, &QPushButton::clicked, this, &StudioWelcomeDialog::open_file);
    connect(m_filter, &QLineEdit::textChanged, this, &StudioWelcomeDialog::refresh_projects);
    connect(addFolder, &QPushButton::clicked, this, [this] {
        const auto path = QFileDialog::getExistingDirectory(this, tr("Add Folder as Project"));
        if (path.isEmpty()) return;
        QString error;
        if (!ProjectManager::instance().add_folder_project(path, &error)) {
            QMessageBox::warning(this, tr("Add Folder as Project"), error);
            return;
        }
        use_project(path);
    });
    const auto openItem = [this](const QListWidgetItem* item) {
        if (!item || !item->flags().testFlag(Qt::ItemIsEnabled)) return;
        const auto path = item->data(Qt::UserRole).toString();
        if (item->data(Qt::UserRole + 1).toBool()) {
            m_selected_project_path = path;
            m_open_as_folder = true;
            accept();
        } else {
            use_project(path);
        }
    };
    connect(m_projects, &QListWidget::itemActivated, this, openItem);
    connect(openRecent, &QPushButton::clicked, this, [this, openItem] { openItem(m_projects->currentItem()); });
    connect(deleteRecent, &QPushButton::clicked, this, [this] {
        DeleteModDialog dialog(this);
        if (auto* item = m_projects->currentItem())
            dialog.set_selected_mod(item->data(Qt::UserRole).toString());
        if (dialog.exec() == QDialog::Accepted) refresh_projects();
    });
    connect(m_projects, &QListWidget::currentItemChanged, this, [openRecent, deleteRecent](QListWidgetItem* item) {
        const bool selected = item && item->flags().testFlag(Qt::ItemIsEnabled);
        openRecent->setEnabled(selected);
        deleteRecent->setEnabled(selected && !item->data(Qt::UserRole + 1).toBool() &&
                                 !item->data(Qt::UserRole + 2).toBool());
    });
    openRecent->setEnabled(false);
    deleteRecent->setEnabled(false);
    connect(chooseRuntime, &QPushButton::clicked, this, [this] {
        if (ProjectManager::instance().choose_recaver_executable(this)) refresh_runtime();
    });
    connect(chooseAssets, &QPushButton::clicked, this, [this] {
        auto& projects = ProjectManager::instance();
        const auto path = QFileDialog::getExistingDirectory(this, tr("Choose ReCaver Game Assets"),
                                                             projects.vanilla_resources_dir());
        if (path.isEmpty()) return;
        if (!projects.set_game_resources(path)) {
            QMessageBox::warning(this, tr("Game assets"), tr("Choose a ReCaver installation or its assets/resources folder."));
            return;
        }
        refresh_runtime();
    });
    refresh_projects();
    refresh_runtime();
}

void StudioWelcomeDialog::refresh_projects() {
    m_projects->clear();
    const auto query = m_filter->text().trimmed();
    for (const auto& project : ProjectManager::instance().list_recent_projects()) {
        if (!project.name.contains(query, Qt::CaseInsensitive) &&
            !project.id.contains(query, Qt::CaseInsensitive))
            continue;
        auto* item = new QListWidgetItem(QIcon(StudioTheme::app_logo(20)),
                                         project.name.isEmpty() ? project.id : project.name, m_projects);
        item->setData(Qt::UserRole, project.local_path);
        item->setData(Qt::UserRole + 2, project.folder_project);
        item->setToolTip(QDir::toNativeSeparators(project.local_path));
        item->setSizeHint(QSize(0, 34));
    }
    for (const auto& path : ProjectManager::instance().recent_folders()) {
        const auto label = QFileInfo(path).fileName();
        if (!path.contains(query, Qt::CaseInsensitive)) continue;
        auto* item = new QListWidgetItem(style()->standardIcon(QStyle::SP_DirIcon),
                                         tr("%1 (Folder)").arg(label.isEmpty() ? path : label), m_projects);
        item->setData(Qt::UserRole, path);
        item->setData(Qt::UserRole + 1, true);
        item->setToolTip(QDir::toNativeSeparators(path));
        item->setSizeHint(QSize(0, 34));
    }
    if (m_projects->count()) {
        m_projects->setCurrentRow(0);
    } else {
        auto* empty = new QListWidgetItem(query.isEmpty() ? tr("No recent workspaces.") :
                                                            tr("No workspaces match your search."), m_projects);
        empty->setFlags(Qt::NoItemFlags);
    }
}

void StudioWelcomeDialog::refresh_runtime() {
    auto& projects = ProjectManager::instance();
    const auto executable = projects.recaver_executable();
    const auto assets = projects.vanilla_resources_dir();
    m_runtime->setText(executable.isEmpty() ? tr("Choose an executable to use Launch Game.") : executable);
    m_assets->setText(assets.isEmpty() ? tr("Choose game assets to preview stock models and textures.") : assets);
}

void StudioWelcomeDialog::create_project() {
    NewProjectWizard wizard(this);
    if (wizard.exec() != QDialog::Accepted) return;
    auto project = wizard.get_project();
    QString error;
    if (!ProjectManager::instance().create_project(project, &error)) {
        QMessageBox::critical(this, tr("Project creation failed"), error);
        return;
    }
    m_selected_project_path = project.local_path;
    accept();
}

void StudioWelcomeDialog::use_project(const QString& path) {
    if (!ProjectManager::instance().is_project_directory(path)) {
        QMessageBox::warning(this, tr("Open Project"), tr("That folder does not contain a Ruby project."));
        refresh_projects();
        return;
    }
    m_selected_project_path = path;
    accept();
}

void StudioWelcomeDialog::open_project() {
    const auto path = QFileDialog::getExistingDirectory(this, tr("Open Project"));
    if (!path.isEmpty()) use_project(path);
}

void StudioWelcomeDialog::open_file() {
    const auto path = QFileDialog::getOpenFileName(this, tr("Open File"), {},
        tr("Ruby files (*.scene *.scmap *.gdata *.scl *.lua *.glb *.gltf *.pod);;All Files (*)"));
    if (path.isEmpty()) return;
    m_selected_project_path = path;
    accept();
}

} // namespace ruby::editor
