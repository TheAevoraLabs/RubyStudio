#pragma once

#include <QPointer>
#include <QStringList>
#include <QWidget>

class QComboBox;
class QLabel;
class QTimer;
class QTreeWidget;
class RecaverViewport;

namespace ruby {

class RecaverRuntimePanel final : public QWidget {
public:
    explicit RecaverRuntimePanel(QWidget* parent = nullptr);
    void setViewport(RecaverViewport* viewport);

protected:
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void refresh();

    QPointer<RecaverViewport> m_viewport;
    QLabel* m_status;
    QComboBox* m_target;
    QTreeWidget* m_tree;
    QTimer* m_timer;
    QStringList m_namedObjects;
};

}
