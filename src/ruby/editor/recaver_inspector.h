#pragma once

#include <QWidget>
#include <QPointer>
#include <array>
#include <functional>
#include <memory>

class QAction;
class QLineEdit;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QScrollArea;
class QCheckBox;
class QGroupBox;
class RecaverViewport;

namespace ruby {

class RecaverComponentsPanel;
class SceneResources;
class WorldMeshPanel;

class RecaverInspector final : public QWidget {
public:
    explicit RecaverInspector(RecaverViewport* viewport, const QList<QAction*>& addActions,
                              QAction* editSource, QAction* editLibrary, QAction* addCollision,
                              std::function<bool()> authoring, QWidget* parent,
                              std::shared_ptr<SceneResources> resources);
    void reload();
    void showComponents();
    ~RecaverInspector() override;
    QWidget* outliner() const { return m_outliner; }
    QWidget* worldMesh() const;
private:
    void showTransform(int row);
    void refreshComponents();
    void filterObjects();
    void syncSelection(const QList<int>& indices, int primary);
    void exportSelection();
    RecaverViewport* m_viewport;
    QPointer<QWidget> m_outliner;
    QTreeWidget* m_objects;
    QList<QTreeWidgetItem*> m_objectRows;
    QLineEdit* m_filter;
    QToolButton* m_add;
    QLabel* m_objectCount;
    QLabel* m_objectName;
    QLabel* m_objectSummary;
    QLabel* m_templateName;
    QToolButton* m_templateSource;
    QLineEdit* m_name;
    QCheckBox* m_hidden;
    QLabel* m_identityError;
    QLabel* m_meshes;
    QLabel* m_textures;
    QLabel* m_backgrounds;
    QGroupBox* m_componentSection;
    QToolButton* m_componentHeader = nullptr;
    QWidget* m_transformPanel;
    QFormLayout* m_form;
    QLabel* m_selectionHint;
    QScrollArea* m_details;
    int m_inspectedObject = -1;
    RecaverComponentsPanel* m_components;
    QPointer<WorldMeshPanel> m_worldMesh;
    std::function<bool()> m_authoring;
    std::array<QDoubleSpinBox*, 7> m_fields{};
    std::array<QDoubleSpinBox*, 2> m_modelRotation{};
};

}
