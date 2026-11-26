// ============================================================================
// project_tree_panel.cpp — Android Studio-style project tree panel
// ============================================================================

#include "project_tree_panel.h"
#include "studio/studio_theme.h"
#include <QLabel>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMenu>
#include <QTimer>
#include <QToolButton>
#include <QFileInfo>
#include <QDesktopServices>
#include <QUrl>
#include <QInputDialog>
#include <QMessageBox>
#include <QFile>
#include <QSortFilterProxyModel>
#include <QRegularExpression>
#include <QPainter>
#include <QPolygonF>
#include "ruby/editor/new_file_dialog.h"
#include "ruby/editor/model_convert_dialog.h"

class ProjectTreeView : public QTreeView {
public:
    using QTreeView::QTreeView;

protected:
    void drawBranches(QPainter* painter, const QRect& rect, const QModelIndex& index) const override {
        if (!model()) return;
        if (model()->hasChildren(index)) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            const bool expanded = isExpanded(index);
            const int ind = indentation();
            const int cx = rect.right() - ind / 2;
            const int cy = rect.center().y();

            const QColor arrow_color = expanded ? QColor("#4D9DE0") : QColor("#9DA5B4");
            painter->setBrush(arrow_color);
            painter->setPen(Qt::NoPen);

            if (expanded) {
                // Downward pointing arrow ▼ (width 8, height 5)
                const QPointF pts[3] = {
                    QPointF(cx - 4.5f, cy - 2.5f),
                    QPointF(cx + 4.5f, cy - 2.5f),
                    QPointF(cx, cy + 3.0f)
                };
                painter->drawPolygon(pts, 3);
            } else {
                // Rightward pointing arrow ▶ (width 5, height 8)
                const QPointF pts[3] = {
                    QPointF(cx - 2.5f, cy - 4.5f),
                    QPointF(cx + 3.5f, cy),
                    QPointF(cx - 2.5f, cy + 4.5f)
                };
                painter->drawPolygon(pts, 3);
            }
            painter->restore();
        }
    }
};

class ProjectFilterProxyModel : public QSortFilterProxyModel {
public:
    explicit ProjectFilterProxyModel(QObject* parent = nullptr) : QSortFilterProxyModel(parent) {
        setFilterCaseSensitivity(Qt::CaseInsensitive);
    }

    void set_root_path(const QString& root) {
        m_root_path = QDir::cleanPath(root);
        invalidate();
    }

protected:
    bool filterAcceptsRow(int source_row, const QModelIndex& source_parent) const override {
        auto* fs = qobject_cast<QFileSystemModel*>(sourceModel());
        if (!fs) return true;

        QModelIndex index = fs->index(source_row, 0, source_parent);
        QString name = fs->fileName(index);
        QString path = QDir::cleanPath(fs->filePath(index));

        // Hide properties.toml (managed by Project Structure Ctrl+Shift+S)
        if (name.compare("properties.toml", Qt::CaseInsensitive) == 0) {
            return false;
        }

        // Hide mod icon at project root (managed by Project Structure Ctrl+Shift+S)
        if (!m_root_path.isEmpty() && path == (m_root_path + "/icon.png")) {
            return false;
        }

        // Hide internal metadata, git, out, build, temp
        if (name == ".studio" || name == ".git" || name == "build" || name == "out" || name.startsWith("temp_")) {
            return false;
        }

        // Query filter
        const QString pattern = filterRegularExpression().pattern();
        if (!pattern.isEmpty()) {
            if (fs->isDir(index)) {
                int children = fs->rowCount(index);
                for (int i = 0; i < children; ++i) {
                    if (filterAcceptsRow(i, index)) return true;
                }
            }
            return name.contains(pattern, Qt::CaseInsensitive);
        }

        return true;
    }

private:
    QString m_root_path;
};

ProjectTreePanel::ProjectTreePanel(QWidget* parent) : QWidget(parent) {
    auto* root_layout = new QVBoxLayout(this);
    root_layout->setContentsMargins(0, 0, 0, 0);
    root_layout->setSpacing(0);

    // Header bar
    auto* header = new QWidget;
    header->setFixedHeight(34);
    header->setStyleSheet("background: #101520; border-bottom: 1px solid #1F2838;");
    auto* hl = new QHBoxLayout(header);
    hl->setContentsMargins(10, 0, 8, 0);
    hl->setSpacing(4);

    auto* hlab = new QLabel("PROJECT");
    hlab->setStyleSheet("font-size: 11px; font-weight: 800; letter-spacing: 0.8px; color: #F0F6FC;");
    hl->addWidget(hlab);
    hl->addStretch();

    m_refresh_btn = new QToolButton;
    m_refresh_btn->setToolTip("Refresh (F5)");
    m_refresh_btn->setIcon(StudioTheme::fa_icon("\xef\x80\xa1", QColor(0x8B, 0x94, 0x9E), 13)); // refresh icon
    m_refresh_btn->setStyleSheet("QToolButton { border: none; background: transparent; padding: 4px; border-radius: 4px; }"
                                  "QToolButton:hover { background: #1C2535; }");
    connect(m_refresh_btn, &QToolButton::clicked, this, &ProjectTreePanel::refresh_now);
    hl->addWidget(m_refresh_btn);
    root_layout->addWidget(header);

    // Filter bar
    m_filter = new QLineEdit;
    m_filter->setPlaceholderText("Filter files…");
    m_filter->setStyleSheet(
        "QLineEdit { background: #0C1018; border: none; border-bottom: 1px solid #1F2838; "
        "padding: 6px 10px; border-radius: 0; color: #F0F6FC; font-size: 11px; }"
        "QLineEdit:focus { border-bottom: 1px solid #E94560; background: #0E131E; }"
    );
    connect(m_filter, &QLineEdit::textChanged, this, &ProjectTreePanel::on_filter_changed);
    root_layout->addWidget(m_filter);

    // Tree Model & Filter Proxy
    m_model = new QFileSystemModel(this);
    m_model->setRootPath(QDir::homePath());
    m_model->setFilter(QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot);

    m_proxy = new ProjectFilterProxyModel(this);
    m_proxy->setSourceModel(m_model);

    m_tree = new ProjectTreeView;
    m_tree->setModel(m_proxy);
    m_tree->setHeaderHidden(true);
    m_tree->setAnimated(true);
    m_tree->setIndentation(18);
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    m_tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tree->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tree->setDragDropMode(QAbstractItemView::NoDragDrop);

    // Hide size, type, date columns
    m_tree->hideColumn(1);
    m_tree->hideColumn(2);
    m_tree->hideColumn(3);

    m_tree->setStyleSheet(
        "QTreeView { background: #0A0D14; border: none; color: #BCBEC4; font-size: 11px; outline: none; }"
        "QTreeView::item { padding: 4px 6px; border-radius: 4px; }"
        "QTreeView::item:hover { background: #161D2A; color: #F0F6FC; }"
        "QTreeView::item:selected { background: #1E283A; color: #FFFFFF; font-weight: bold; }"
    );

    connect(m_tree, &QTreeView::doubleClicked, this, &ProjectTreePanel::on_double_clicked);
    connect(m_tree, &QTreeView::customContextMenuRequested, this, &ProjectTreePanel::on_context_menu);
    root_layout->addWidget(m_tree, 1);

    // File watcher
    m_watcher = new QFileSystemWatcher(this);
    m_refresh_timer = new QTimer(this);
    m_refresh_timer->setSingleShot(true);
    m_refresh_timer->setInterval(500);
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, &ProjectTreePanel::on_directory_changed);
    connect(m_refresh_timer, &QTimer::timeout, this, &ProjectTreePanel::on_debounced_refresh);
}

void ProjectTreePanel::set_root_path(const QString& path) {
    m_root_path = path;
    if (path.isEmpty()) return;

    m_model->setRootPath(path);
    m_proxy->set_root_path(path);

    QModelIndex src_idx = m_model->index(path);
    QModelIndex proxy_idx = m_proxy->mapFromSource(src_idx);
    m_tree->setRootIndex(proxy_idx);

    // Watch the directory
    if (!m_watcher->directories().isEmpty())
        m_watcher->removePaths(m_watcher->directories());
    m_watcher->addPath(path);

    // Expand first level
    m_tree->setExpanded(proxy_idx, true);

    // Unfold "resources" folder by default
    auto expand_resources = [this, path]() {
        if (path.isEmpty() || !m_tree || !m_model || !m_proxy) return;
        QString res_path = path + "/resources";
        if (QDir(res_path).exists()) {
            QModelIndex res_src = m_model->index(res_path);
            if (res_src.isValid()) {
                QModelIndex res_proxy = m_proxy->mapFromSource(res_src);
                if (res_proxy.isValid()) {
                    m_tree->setExpanded(res_proxy, true);
                }
            }
        }
    };
    expand_resources();

    // Directory loads asynchronously in QFileSystemModel, so listen to directoryLoaded and retry with timers
    connect(m_model, &QFileSystemModel::directoryLoaded, this, [this](const QString& dir) {
        if (dir == m_root_path || dir == m_root_path + "/resources") {
            QString res_path = m_root_path + "/resources";
            QModelIndex res_src = m_model->index(res_path);
            if (res_src.isValid()) {
                QModelIndex res_proxy = m_proxy->mapFromSource(res_src);
                if (res_proxy.isValid()) {
                    m_tree->setExpanded(res_proxy, true);
                }
            }
        }
    });

    QTimer::singleShot(150, this, expand_resources);
    QTimer::singleShot(400, this, expand_resources);
}

void ProjectTreePanel::refresh_now() {
    if (m_root_path.isEmpty()) return;
    QString root = m_root_path;
    m_model->setRootPath(QString());
    m_model->setRootPath(root);
    m_proxy->set_root_path(root);
    QModelIndex src_idx = m_model->index(root);
    QModelIndex proxy_idx = m_proxy->mapFromSource(src_idx);
    m_tree->setRootIndex(proxy_idx);
    m_tree->setExpanded(proxy_idx, true);

    auto expand_resources = [this, root]() {
        if (root.isEmpty() || !m_tree || !m_model || !m_proxy) return;
        QString res_path = root + "/resources";
        if (QDir(res_path).exists()) {
            QModelIndex res_src = m_model->index(res_path);
            if (res_src.isValid()) {
                QModelIndex res_proxy = m_proxy->mapFromSource(res_src);
                if (res_proxy.isValid()) {
                    m_tree->setExpanded(res_proxy, true);
                }
            }
        }
    };
    QTimer::singleShot(150, this, expand_resources);
}

void ProjectTreePanel::on_double_clicked(const QModelIndex& index) {
    QModelIndex src_idx = m_proxy->mapToSource(index);
    QString path = m_model->filePath(src_idx);
    QFileInfo info(path);
    if (info.isFile())
        emit fileActivated(path);
    else
        m_tree->setExpanded(index, !m_tree->isExpanded(index));
}

void ProjectTreePanel::on_context_menu(const QPoint& pt) {
    QModelIndex proxy_idx = m_tree->indexAt(pt);
    if (!proxy_idx.isValid()) return;

    QModelIndex src_idx = m_proxy->mapToSource(proxy_idx);
    QString path = m_model->filePath(src_idx);
    QFileInfo info(path);
    QMenu menu(this);

    if (info.isDir()) {
        menu.addAction(StudioTheme::fa_icon("\xef\x81\xa7", QColor(0x22, 0xC5, 0x5E), 14), "New File…", [this, path]() {
            ruby::editor::NewFileDialog dlg(this, path);
            if (dlg.exec() == QDialog::Accepted) {
                QString created = dlg.created_file_path();
                refresh_now();
                if (!created.isEmpty() && QFile::exists(created)) {
                    emit fileActivated(created);
                }
            }
        });
        menu.addAction("New Folder…", [this, path]() {
            bool ok;
            QString name = QInputDialog::getText(this, "New Folder", "Folder name:", QLineEdit::Normal, "new_folder", &ok);
            if (ok && !name.trimmed().isEmpty()) {
                QDir(path).mkdir(name.trimmed());
                refresh_now();
            }
        });
        menu.addSeparator();
    }

    if (info.isFile()) {
        menu.addAction(StudioTheme::fa_icon("\xef\x82\xbb", QColor(0xBC, 0xBE, 0xC4), 14), "Open",
            [this, path]() { emit fileActivated(path); });
        menu.addAction(StudioTheme::fa_icon("\xef\x91\xa1", QColor(0x4F, 0xC3, 0xF7), 14), "Push to Device",
            [this, path]() { emit pushFileRequested(path); });

        QString ext = info.suffix().toLower();
        if (ext == "scene" || ext == "scl") {
            menu.addAction(StudioTheme::fa_icon("\xef\x84\xa6", QColor(0x00, 0xD2, 0xFF), 14), "Open as Node Graph…",
                [this, path]() { emit openNodeGraphRequested(path); });
        }
        if (ext == "gltf" || ext == "glb" || ext == "obj" || ext == "fbx") {
            menu.addAction(StudioTheme::fa_icon("\xef\x86\xb2", QColor(0xE5, 0xA4, 0x3A), 14), "Convert to POD Model…", [this, path]() {
                auto* dlg = new ruby::editor::ModelConvertDialog(this, path);
                connect(dlg, &ruby::editor::ModelConvertDialog::conversionSucceeded, this, [this](const QString& out_pod) {
                    refresh_now();
                    emit pushFileRequested(out_pod);
                });
                dlg->exec();
            });
        }
        menu.addSeparator();
    }

    menu.addAction("Rename…", [this, path]() {
        bool ok;
        QString new_name = QInputDialog::getText(this, "Rename", "New name:",
            QLineEdit::Normal, QFileInfo(path).fileName(), &ok);
        if (!ok || new_name.isEmpty()) return;
        QDir dir = QFileInfo(path).absoluteDir();
        dir.rename(QFileInfo(path).fileName(), new_name);
        refresh_now();
    });

    menu.addAction(StudioTheme::fa_icon("\xef\x87\xb8", QColor(0xEF, 0x44, 0x44), 14), "Delete",
        [this, path]() {
            if (QMessageBox::question(this, "Delete", QString("Delete '%1'?").arg(QFileInfo(path).fileName()),
                QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes) return;
            if (QFileInfo(path).isDir())
                QDir(path).removeRecursively();
            else
                QFile::remove(path);
            refresh_now();
        });

    menu.addSeparator();
    menu.addAction("Show in File Manager", [path]() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absoluteDir().absolutePath()));
    });

    menu.exec(m_tree->viewport()->mapToGlobal(pt));
}

void ProjectTreePanel::on_filter_changed(const QString& text) {
    if (text.isEmpty()) {
        m_proxy->setFilterRegularExpression(QRegularExpression());
    } else {
        m_proxy->setFilterRegularExpression(QRegularExpression(QRegularExpression::escape(text), QRegularExpression::CaseInsensitiveOption));
    }
}

void ProjectTreePanel::on_directory_changed(const QString& path) {
    Q_UNUSED(path)
    m_refresh_timer->start();
}

void ProjectTreePanel::on_debounced_refresh() {
    refresh_now();
}
