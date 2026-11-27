#pragma once

#include "native_object_inspection.h"
#include <QWidget>

class QAction;
class QLabel;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;

namespace ruby {

class RecaverComponentsPanel final : public QWidget {
public:
    explicit RecaverComponentsPanel(QAction* editSource, QAction* addCollision, QWidget* parent = nullptr);
    void inspect(const std::optional<InspectedSceneObject>& object);

private:
    void expandFields(QTreeWidgetItem* item);

    QLabel* m_template;
    QLabel* m_hint;
    QTreeWidget* m_tree;
    QToolButton* m_editSource;
};

}
