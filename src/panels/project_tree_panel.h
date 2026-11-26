#pragma once
// ============================================================================
// project_tree_panel.h — Android Studio-style project tree panel
// ============================================================================

#include <QWidget>
#include <QTreeView>
#include <QFileSystemModel>
#include <QFileSystemWatcher>
#include <QVBoxLayout>
#include <QLineEdit>

class QTimer;
class QToolButton;
class ProjectFilterProxyModel;

class ProjectTreePanel : public QWidget {
    Q_OBJECT

public:
    explicit ProjectTreePanel(QWidget* parent = nullptr);
    ~ProjectTreePanel() override = default;

    void set_root_path(const QString& path);
    void refresh_now();

signals:
    void fileActivated(const QString& path);
    void pushFileRequested(const QString& path);
    void openNodeGraphRequested(const QString& path);

private slots:
    void on_double_clicked(const QModelIndex& index);
    void on_context_menu(const QPoint& pt);
    void on_filter_changed(const QString& text);
    void on_directory_changed(const QString& path);
    void on_debounced_refresh();

private:
    QFileSystemModel*        m_model      = nullptr;
    ProjectFilterProxyModel* m_proxy      = nullptr;
    QTreeView*               m_tree       = nullptr;
    QLineEdit*         m_filter     = nullptr;
    QToolButton*       m_refresh_btn= nullptr;
    QFileSystemWatcher* m_watcher   = nullptr;
    QTimer*            m_refresh_timer = nullptr;
    QString            m_root_path;
};
