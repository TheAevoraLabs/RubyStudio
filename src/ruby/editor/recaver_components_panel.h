#pragma once

#include "native_object_inspection.h"
#include <QWidget>
#include <functional>
#include <memory>

class QAction;
class QLabel;
class QComboBox;
class QLineEdit;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;
class RecaverViewport;

namespace ruby {

class SceneResources;

class RecaverComponentsPanel final : public QWidget {
public:
    RecaverComponentsPanel(RecaverViewport* viewport, QAction* editSource, QAction* editLibrary,
                           QAction* addCollision,
                           std::function<bool()> authoring, QWidget* parent = nullptr,
                           std::shared_ptr<SceneResources> resources = {});
    void inspect(const std::optional<InspectedSceneObject>& object);
    void editTemplate();

protected:
    bool eventFilter(QObject* object, QEvent* event) override;

private:
    std::optional<InspectedComponent> selection() const;
    bool canEdit() const;
    void filter();
    void addComponent();
    void expandFields(QTreeWidgetItem* item);
    void editField(QTreeWidgetItem* item, bool reset);
    void editSource(const InspectedComponent& component);
    void writeComponent(const InspectedComponent& component, const QByteArray& replacement);
    void copySelection();
    void pasteComponents(bool batch);
    void changeTemplate(bool unlink);
    void createTemplate();
    void showActions(const QPoint& point);
    void report(const QString& text);

    RecaverViewport* m_viewport;
    QAction* m_addCollision;
    QAction* m_editLibrary;
    QAction* m_editSceneSource;
    std::function<bool()> m_authoring;
    std::shared_ptr<SceneResources> m_resources;
    std::optional<InspectedSceneObject> m_object;
    QLabel* m_hint;
    QLineEdit* m_filter;
    QTreeWidget* m_tree;
    QToolButton* m_add;
    QToolButton* m_actions;
    QToolButton* m_paste;
    QToolButton* m_override;
    QToolButton* m_script;
    QToolButton* m_source;
    QComboBox* m_classes;
};

}
