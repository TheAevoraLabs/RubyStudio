#include "studio_idle_widget.h"
#include "studio/project_manager.h"
#include "studio/studio_theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

namespace ruby::editor {

StudioIdleWidget::StudioIdleWidget(QWidget* parent)
    : QWidget(parent), m_recent(new QListWidget(this)) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    auto* row = new QHBoxLayout;
    row->addStretch();
    auto* panel = new QWidget(this);
    panel->setMaximumWidth(520);
    auto* layout = new QVBoxLayout(panel);
    layout->setSpacing(12);

    auto* logo = new QLabel(panel);
    logo->setPixmap(StudioTheme::app_logo(40));
    layout->addWidget(logo);

    auto* title = new QLabel(tr("RubyGX"), panel);
    title->setProperty("role", "heading");
    layout->addWidget(title);
    auto* actions = new QHBoxLayout;
    auto* create = new QPushButton(tr("New Project…"), panel);
    create->setProperty("class", "primary");
    auto* open = new QPushButton(tr("Open Project…"), panel);
    auto* folder = new QPushButton(tr("Open Folder…"), panel);
    auto* search = new QPushButton(tr("Find Files…"), panel);
    actions->addWidget(create);
    actions->addWidget(open);
    actions->addWidget(folder);
    actions->addWidget(search);
    actions->addStretch();
    layout->addLayout(actions);

    auto* recent = new QLabel(tr("Recent projects"), panel);
    recent->setProperty("role", "section");
    layout->addWidget(recent);
    m_recent->setAlternatingRowColors(true);
    m_recent->setMaximumHeight(220);
    m_recent->setAccessibleName(tr("Recent projects"));
    layout->addWidget(m_recent);
    row->addWidget(panel, 6);
    row->addStretch();
    root->addStretch();
    root->addLayout(row);
    root->addStretch();

    connect(create, &QPushButton::clicked, this, &StudioIdleWidget::newProjectRequested);
    connect(open, &QPushButton::clicked, this, &StudioIdleWidget::openProjectRequested);
    connect(folder, &QPushButton::clicked, this, &StudioIdleWidget::openFolderRequested);
    connect(search, &QPushButton::clicked, this, &StudioIdleWidget::searchEverywhereRequested);
    connect(m_recent, &QListWidget::itemActivated, this, [this](QListWidgetItem* item) {
        if (item) emit openRecentProjectRequested(item->data(Qt::UserRole).toString());
    });
    refresh();
}

void StudioIdleWidget::refresh() {
    m_recent->clear();
    for (const auto& project : ProjectManager::instance().list_recent_projects()) {
        auto* item = new QListWidgetItem(QIcon(StudioTheme::app_logo(18)),
                                         project.name.isEmpty() ? project.id : project.name, m_recent);
        item->setData(Qt::UserRole, project.local_path);
        item->setToolTip(project.local_path);
        item->setSizeHint(QSize(0, 33));
    }
    if (!m_recent->count()) {
        auto* item = new QListWidgetItem(tr("No recent projects."), m_recent);
        item->setFlags(Qt::NoItemFlags);
    }
}

} // namespace ruby::editor
