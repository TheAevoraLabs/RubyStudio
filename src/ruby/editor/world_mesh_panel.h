#pragma once

#include "caver/core/Vector3.h"
#include "caver/render/WorldMeshAsset.h"
#include <QWidget>
#include <boost/shared_ptr.hpp>
#include <vector>

class QButtonGroup;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class RecaverViewport;

namespace Caver {
class SceneObject;
class WorldMeshComponent;
} // namespace Caver

namespace ruby {

class WorldMeshPanel final : public QWidget {
    Q_OBJECT

public:
    explicit WorldMeshPanel(RecaverViewport* viewport, QWidget* parent = nullptr);
    void refreshFromSelection();

private:
    enum ShapeKind {
        ShapeBox = 0,
        ShapeSphere,
        ShapeCylinder,
        ShapePrism,
        ShapeSplineBridge
    };

    Caver::WorldMeshComponent* selectedComponent(Caver::SceneObject** outObj = nullptr) const;
    Caver::WorldMeshComponent* editableComponent() const;
    boost::shared_ptr<Caver::WorldMeshAsset> buildProceduralAsset() const;
    void applyGeneratedAsset(bool createNewObject);
    void refreshMaterialUI(Caver::WorldMeshComponent* comp);
    void refreshSplineList();
    void syncSplineToViewport();

    void onImportGLB();
    void onRebuildCollision();
    void onSaveWMesh();
    void onLoadWMesh();
    void onTemplateModeChanged(int index);
    void onMaterialSelected(int index);
    void onPickTintColor();
    void onApplyMaterial();

    RecaverViewport* m_viewport = nullptr;
    bool m_updating = false;

    // 3D Viewport tools
    QButtonGroup* m_toolGroup = nullptr;
    QDoubleSpinBox* m_brushRadius = nullptr;
    QDoubleSpinBox* m_brushStrength = nullptr;
    QCheckBox* m_brushLower = nullptr;
    QDoubleSpinBox* m_extrudeDist = nullptr;
    QDoubleSpinBox* m_bevelInset = nullptr;
    QCheckBox* m_collisionOverlay = nullptr;
    QPushButton* m_rebuildCollisionBtn = nullptr;

    // Selected WorldMesh & Template Mode
    QLabel* m_statusLabel = nullptr;
    QLabel* m_statsLabel = nullptr;
    QPushButton* m_attachBtn = nullptr;
    QComboBox* m_templateMode = nullptr;
    QLineEdit* m_templateNameEdit = nullptr;
    QLineEdit* m_localPathEdit = nullptr;
    QPushButton* m_saveWMeshBtn = nullptr;
    QPushButton* m_loadWMeshBtn = nullptr;
    QCheckBox* m_collisionEnabled = nullptr;

    // Import .glb -> .wmesh
    QLineEdit* m_glbPathEdit = nullptr;
    QLineEdit* m_wmeshOutEdit = nullptr;
    QLineEdit* m_importTemplateEdit = nullptr;
    QCheckBox* m_spawnAfterImport = nullptr;

    // Procedural & Curvature Generator
    QComboBox* m_shapeKind = nullptr;
    QDoubleSpinBox* m_sizeX = nullptr;
    QDoubleSpinBox* m_sizeY = nullptr;
    QDoubleSpinBox* m_sizeZ = nullptr;
    QSpinBox* m_subdivX = nullptr;
    QSpinBox* m_subdivY = nullptr;
    QSpinBox* m_subdivZ = nullptr;
    QDoubleSpinBox* m_prismRatio = nullptr;
    QCheckBox* m_hemisphere = nullptr;
    QCheckBox* m_capEnds = nullptr;
    QDoubleSpinBox* m_splineWidth = nullptr;
    QDoubleSpinBox* m_splineThickness = nullptr;
    QSpinBox* m_splineSegments = nullptr;
    QComboBox* m_splineCurveType = nullptr;
    QCheckBox* m_splineClosed = nullptr;
    QLineEdit* m_genTexEdit = nullptr;
    QDoubleSpinBox* m_genUvU = nullptr;
    QDoubleSpinBox* m_genUvV = nullptr;
    QCheckBox* m_livePreview = nullptr;
    QLabel* m_splineInfoLabel = nullptr;

    std::vector<Caver::Vector3> m_splinePoints;

    // Material & Texture Editor
    QComboBox* m_submeshCombo = nullptr;
    QLineEdit* m_matTexEdit = nullptr;
    QPushButton* m_tintBtn = nullptr;
    QDoubleSpinBox* m_uvTileU = nullptr;
    QDoubleSpinBox* m_uvTileV = nullptr;
    QDoubleSpinBox* m_uvOffU = nullptr;
    QDoubleSpinBox* m_uvOffV = nullptr;
    QDoubleSpinBox* m_roughness = nullptr;
    QCheckBox* m_doubleSided = nullptr;
};

} // namespace ruby
