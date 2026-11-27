#pragma once

#include <QWidget>
#include <array>

class QAction;
class QLineEdit;
class QToolButton;
class QListWidget;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QScrollArea;
class QTabWidget;
class RecaverViewport;

namespace ruby {

class RecaverComponentsPanel;
class WorldMeshPanel;

class RecaverInspector final : public QWidget {
public:
    explicit RecaverInspector(RecaverViewport* viewport, const QList<QAction*>& addActions,
                              QAction* editSource, QAction* addCollision, QWidget* parent);
    void reload();
    void showComponents();
private:
    void showTransform(int row);
    void refreshComponents();
    void filterObjects();
    void syncSelection(const QList<int>& indices, int primary);
    void exportSelection();
    RecaverViewport* m_viewport;
    QListWidget* m_objects;
    QLineEdit* m_filter;
    QToolButton* m_add;
    QLabel* m_objectCount;
    QLabel* m_objectName;
    QWidget* m_transformPanel;
    QFormLayout* m_form;
    QLabel* m_selectionHint;
    QScrollArea* m_details;
    QTabWidget* m_propertyTabs;
    RecaverComponentsPanel* m_components;
    WorldMeshPanel* m_worldMesh;
    bool m_componentsDirty = true;
    std::array<QDoubleSpinBox*, 7> m_fields{};
    std::array<QDoubleSpinBox*, 2> m_modelRotation{};
};

}
