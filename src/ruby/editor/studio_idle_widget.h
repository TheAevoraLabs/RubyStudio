#pragma once

#include <QWidget>

class QListWidget;

namespace ruby::editor {

class StudioIdleWidget : public QWidget {
    Q_OBJECT

public:
    explicit StudioIdleWidget(QWidget* parent = nullptr);
    void refresh();

signals:
    void newProjectRequested();
    void openProjectRequested();
    void openFolderRequested();
    void searchEverywhereRequested();
    void openRecentProjectRequested(const QString& path);

private:
    QListWidget* m_recent;
};

} // namespace ruby::editor
