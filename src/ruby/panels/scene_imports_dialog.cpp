#include "scene_imports_dialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QLabel>
#include <QFileDialog>
#include <QMessageBox>
#include <QFileInfo>
#include <unordered_set>

namespace ruby::panels {

SceneImportsDialog::SceneImportsDialog(QWidget* parent, av::SceneData& scene,
                                       const std::vector<std::string>& extra_roots)
    : QDialog(parent)
    , m_scene(scene)
    , m_extra_roots(extra_roots)
{
    setWindowTitle(QString("Scene Library Imports — %1")
                   .arg(m_scene.filename.empty() ? QStringLiteral("scene") : QString::fromStdString(m_scene.filename)));
    resize(700, 420);

    auto* main_lay = new QVBoxLayout(this);
    main_lay->setContentsMargins(12, 12, 12, 12);
    main_lay->setSpacing(8);

    m_status_label = new QLabel(this);
    m_status_label->setProperty("role", "muted");
    main_lay->addWidget(m_status_label);

    m_table = new QTableWidget(0, 3, this);
    m_table->setHorizontalHeaderLabels({tr("Library (.scl)"), tr("Status"), tr("Resolved Path")});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->verticalHeader()->setVisible(false);
    main_lay->addWidget(m_table, 1);

    auto* btn_row = new QWidget(this);
    auto* btn_lay = new QHBoxLayout(btn_row);
    btn_lay->setContentsMargins(0, 0, 0, 0);
    btn_lay->setSpacing(8);

    m_add_btn = new QPushButton(tr("Add Import…"), btn_row);
    m_add_btn->setProperty("class", "primary");
    connect(m_add_btn, &QPushButton::clicked, this, &SceneImportsDialog::on_add_clicked);
    btn_lay->addWidget(m_add_btn);

    m_remove_btn = new QPushButton(tr("Remove"), btn_row);
    m_remove_btn->setProperty("class", "danger");
    connect(m_remove_btn, &QPushButton::clicked, this, &SceneImportsDialog::on_remove_clicked);
    btn_lay->addWidget(m_remove_btn);

    m_reload_btn = new QPushButton(tr("Reload Libraries"), btn_row);
    connect(m_reload_btn, &QPushButton::clicked, this, &SceneImportsDialog::on_reload_clicked);
    btn_lay->addWidget(m_reload_btn);

    btn_lay->addStretch();

    auto* close_btn = new QPushButton(tr("Close"), btn_row);
    connect(close_btn, &QPushButton::clicked, this, &QDialog::accept);
    btn_lay->addWidget(close_btn);

    main_lay->addWidget(btn_row);

    refresh_table();
}

void SceneImportsDialog::refresh_table() {
    m_table->setRowCount(0);

    const auto imported = av::scene_get_imported_libraries(m_scene);
    m_status_label->setText(QString("Scene declares %1 library import(s). Templates from imported libraries are merged for scene object resolution.")
                            .arg(imported.size()));

    // Map resolved paths
    std::unordered_map<std::string, std::string> resolved_paths;
    for (size_t i = 0; i < m_scene.imported_library_names.size(); ++i) {
        if (i < m_scene.imported_library_paths.size()) {
            resolved_paths[m_scene.imported_library_names[i]] = m_scene.imported_library_paths[i];
        }
    }

    std::unordered_set<std::string> missing(m_scene.missing_libraries.begin(), m_scene.missing_libraries.end());

    int row = 0;
    for (const auto& name : imported) {
        m_table->insertRow(row);

        auto* name_item = new QTableWidgetItem(QString::fromStdString(name));
        name_item->setFont(QFont("JetBrains Mono", 10));
        m_table->setItem(row, 0, name_item);

        bool is_missing = missing.count(name) != 0;
        auto pit = resolved_paths.find(name);
        if (pit == resolved_paths.end() || pit->second.empty()) {
            is_missing = true;
        }

        auto* status_item = new QTableWidgetItem();
        if (is_missing) {
            status_item->setText(tr("⚠️ Missing"));
            status_item->setForeground(QColor("#f59e0b"));
        } else {
            status_item->setText(tr("✅ Active"));
            status_item->setForeground(QColor("#98c379"));
        }
        m_table->setItem(row, 1, status_item);

        QString path_str = (pit != resolved_paths.end()) ? QString::fromStdString(pit->second) : tr("(not found in asset roots)");
        auto* path_item = new QTableWidgetItem(path_str);
        path_item->setForeground(is_missing ? QColor("#7d8492") : QColor("#4d9de0"));
        m_table->setItem(row, 2, path_item);

        ++row;
    }
}

void SceneImportsDialog::on_add_clicked() {
    QString start_dir;
    if (!m_extra_roots.empty()) {
        start_dir = QString::fromStdString(m_extra_roots.front());
    } else if (!m_scene.filepath.empty()) {
        start_dir = QFileInfo(QString::fromStdString(m_scene.filepath)).absolutePath();
    }

    QString file = QFileDialog::getOpenFileName(
        this,
        tr("Select .scl Template Library to Import"),
        start_dir,
        tr("Swordigo Component Library (*.scl);;All Files (*)")
    );
    if (file.isEmpty()) return;

    QFileInfo fi(file);
    QString lib_name = fi.completeBaseName();
    if (lib_name.isEmpty()) return;

    if (av::scene_add_imported_library(m_scene, lib_name.toStdString(), m_extra_roots)) {
        m_modified = true;
        refresh_table();
    } else {
        QMessageBox::warning(this, tr("Import Failed"), tr("Could not import '%1' into scene.").arg(lib_name));
    }
}

void SceneImportsDialog::on_remove_clicked() {
    int row = m_table->currentRow();
    if (row < 0 || row >= m_table->rowCount()) return;

    QString lib_name = m_table->item(row, 0)->text();
    auto reply = QMessageBox::question(
        this,
        tr("Remove Library Import"),
        tr("Are you sure you want to remove '%1' from this scene's library imports?").arg(lib_name),
        QMessageBox::Yes | QMessageBox::No
    );
    if (reply != QMessageBox::Yes) return;

    if (av::scene_remove_imported_library(m_scene, lib_name.toStdString(), m_extra_roots)) {
        m_modified = true;
        refresh_table();
    }
}

void SceneImportsDialog::on_reload_clicked() {
    av::scene_reload_libraries(m_scene, m_extra_roots);
    m_modified = true;
    refresh_table();
}

} // namespace ruby::panels
