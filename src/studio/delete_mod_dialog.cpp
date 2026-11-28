#include "delete_mod_dialog.h"
#include "project_manager.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSet>
#include <QVBoxLayout>

DeleteModDialog::DeleteModDialog(QWidget* parent)
    : QDialog(parent), m_projects(new QComboBox(this)), m_path(new QLabel(this)) {
    setWindowTitle(tr("Delete Project"));
    setMinimumWidth(460);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(22, 22, 22, 20);
    layout->setSpacing(12);
    layout->addWidget(m_projects);
    m_path->setWordWrap(true);
    m_path->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_path);

    auto& projects = ProjectManager::instance();
    QSet<QString> added;
    const auto append = [&](const QString& path, const QString& name) {
        const auto folder = QDir(path).canonicalPath();
        if (folder.isEmpty() || added.contains(folder) || !projects.is_project_directory(folder) ||
            projects.is_folder_project(folder)) return;
        added.insert(folder);
        m_projects->addItem(name, folder);
    };
    for (const auto& project : projects.list_recent_projects())
        append(project.local_path, project.name.isEmpty() ? project.id : project.name);
    const QDir base(projects.projects_base_dir());
    for (const auto& folder : base.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks))
        append(base.filePath(folder), folder);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    m_delete = buttons->addButton(tr("Delete Project"), QDialogButtonBox::DestructiveRole);
    m_delete->setProperty("class", "danger");
    buttons->button(QDialogButtonBox::Cancel)->setDefault(true);
    layout->addWidget(buttons);
    const auto refresh = [this] {
        m_path->setText(m_projects->count() ? m_projects->currentData().toString() : tr("No local projects found."));
        m_delete->setEnabled(m_projects->currentIndex() >= 0);
    };
    connect(m_projects, &QComboBox::currentIndexChanged, this, refresh);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_delete, &QPushButton::clicked, this, &DeleteModDialog::delete_selected);
    if (projects.has_project()) set_selected_mod(projects.current_project().local_path);
    refresh();
}

void DeleteModDialog::set_selected_mod(const QString& id_or_path) {
    if (id_or_path.isEmpty()) return;
    const auto path = QDir(id_or_path).canonicalPath();
    for (int i = 0; i < m_projects->count(); ++i) {
        const auto folder = m_projects->itemData(i).toString();
        if (folder == path || QDir(folder).dirName() == id_or_path) {
            m_projects->setCurrentIndex(i);
            return;
        }
    }
}

void DeleteModDialog::delete_selected() {
    const auto path = m_projects->currentData().toString();
    if (path.isEmpty()) return;
    if (QMessageBox::warning(this, tr("Delete Project"),
           tr("Permanently delete this folder and its files?\n\n%1").arg(path),
           QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes)
        return;
    if (m_before_delete && !m_before_delete(path)) return;
    QString error;
    if (!ProjectManager::instance().delete_mod(path, &error)) {
        QMessageBox::critical(this, tr("Could not delete project"), error);
        return;
    }
    accept();
}
