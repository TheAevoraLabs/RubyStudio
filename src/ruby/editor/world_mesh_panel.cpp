#include "world_mesh_panel.h"
#include <QSaveFile>
#include "caver/proto/Scene.pb.h"

#include "studio/recaver_viewport.h"
#include "studio/world_mesh_viewport_tool.h"

#include "caver/component/WorldMeshComponent.h"
#include "caver/editor/EditorSession.h"
#include "caver/render/WorldMeshAsset.h"
#include "caver/scene/Scene.h"
#include "caver/scene/SceneObject.h"
#include "caver/scene/WorldTemplateRegistry.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace ruby {
namespace {

std::vector<Caver::Vector3> evaluateCubicBezierStrip(const std::vector<Caver::Vector3>& ctrl,
                                                     int totalSamples) {
    if (ctrl.size() < 4) return ctrl;
    std::vector<Caver::Vector3> out;
    const int n = std::max(4, totalSamples);
    out.reserve(static_cast<size_t>(n + 1));
    const Caver::Vector3& p0 = ctrl[0];
    const Caver::Vector3& p1 = ctrl[1];
    const Caver::Vector3& p2 = ctrl[2];
    const Caver::Vector3& p3 = ctrl[3];
    for (int i = 0; i <= n; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(n);
        float u = 1.0f - t;
        float b0 = u * u * u;
        float b1 = 3.0f * u * u * t;
        float b2 = 3.0f * u * t * t;
        float b3 = t * t * t;
        out.push_back({
            b0 * p0.x + b1 * p1.x + b2 * p2.x + b3 * p3.x,
            b0 * p0.y + b1 * p1.y + b2 * p2.y + b3 * p3.y,
            b0 * p0.z + b1 * p1.z + b2 * p2.z + b3 * p3.z
        });
    }
    return out;
}

} // namespace

WorldMeshPanel::WorldMeshPanel(RecaverViewport* viewport, QWidget* parent)
    : QWidget(parent), m_viewport(viewport) {
    m_splinePoints = {
        {-120.0f, 0.0f, 0.0f},
        {-40.0f, 45.0f, 0.0f},
        {40.0f, 45.0f, 0.0f},
        {120.0f, 0.0f, 0.0f}
    };

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    outer->addWidget(scroll);

    auto* content = new QWidget(scroll);
    scroll->setWidget(content);
    auto* mainLayout = new QVBoxLayout(content);
    mainLayout->setContentsMargins(6, 6, 6, 10);
    mainLayout->setSpacing(8);

    // ── 1. Viewport 3D Tools & Collision ──────────────────────────────────────
    auto* toolsBox = new QGroupBox(tr("3D Viewport Tools & Collision"), content);
    auto* toolsLayout = new QVBoxLayout(toolsBox);

    auto* toolGrid = new QGridLayout;
    m_toolGroup = new QButtonGroup(this);
    m_toolGroup->setExclusive(true);
    const struct { const char* label; WorldMeshToolMode mode; } toolDefs[] = {
        {"Object", WorldMeshToolMode::None},
        {"Vertex", WorldMeshToolMode::VertexSelect},
        {"Extrude", WorldMeshToolMode::FaceExtrude},
        {"Bevel", WorldMeshToolMode::FaceBevel},
        {"Brush", WorldMeshToolMode::TerrainBrush},
        {"Spline", WorldMeshToolMode::SplineHandles}
    };
    for (int i = 0; i < 6; ++i) {
        auto* btn = new QToolButton(toolsBox);
        btn->setText(tr(toolDefs[i].label));
        btn->setCheckable(true);
        btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        if (i == 0) btn->setChecked(true);
        m_toolGroup->addButton(btn, static_cast<int>(toolDefs[i].mode));
        toolGrid->addWidget(btn, i / 3, i % 3);
    }
    toolsLayout->addLayout(toolGrid);
    connect(m_toolGroup, &QButtonGroup::idClicked, this, [this](int id) {
        if (!m_viewport) return;
        const auto mode = static_cast<WorldMeshToolMode>(id);
        m_viewport->setWorldMeshToolMode(mode);
        if (mode == WorldMeshToolMode::SplineHandles) syncSplineToViewport();
    });

    auto* toolParams = new QFormLayout;
    m_brushRadius = new QDoubleSpinBox(toolsBox);
    m_brushRadius->setRange(1.0, 1000.0);
    m_brushRadius->setValue(40.0);
    m_brushStrength = new QDoubleSpinBox(toolsBox);
    m_brushStrength->setRange(0.5, 200.0);
    m_brushStrength->setValue(10.0);
    m_brushLower = new QCheckBox(tr("Lower instead of Raise"), toolsBox);
    m_extrudeDist = new QDoubleSpinBox(toolsBox);
    m_extrudeDist->setRange(-500.0, 500.0);
    m_extrudeDist->setValue(15.0);
    m_bevelInset = new QDoubleSpinBox(toolsBox);
    m_bevelInset->setRange(0.05, 0.90);
    m_bevelInset->setSingleStep(0.05);
    m_bevelInset->setValue(0.25);

    toolParams->addRow(tr("Brush Radius"), m_brushRadius);
    toolParams->addRow(tr("Brush Strength"), m_brushStrength);
    toolParams->addRow(QString(), m_brushLower);
    toolParams->addRow(tr("Extrude Dist"), m_extrudeDist);
    toolParams->addRow(tr("Bevel Inset"), m_bevelInset);
    toolsLayout->addLayout(toolParams);

    auto syncToolSettings = [this]() {
        if (!m_viewport || !m_viewport->worldMeshTool()) return;
        auto& bs = m_viewport->worldMeshTool()->brushSettings();
        bs.radius = static_cast<float>(m_brushRadius->value());
        bs.strength = static_cast<float>(m_brushStrength->value());
        bs.brushLower = m_brushLower->isChecked();
        bs.extrudeDistance = static_cast<float>(m_extrudeDist->value());
        bs.bevelInset = static_cast<float>(m_bevelInset->value());
    };
    connect(m_brushRadius, &QDoubleSpinBox::valueChanged, this, syncToolSettings);
    connect(m_brushStrength, &QDoubleSpinBox::valueChanged, this, syncToolSettings);
    connect(m_brushLower, &QCheckBox::toggled, this, syncToolSettings);
    connect(m_extrudeDist, &QDoubleSpinBox::valueChanged, this, syncToolSettings);
    connect(m_bevelInset, &QDoubleSpinBox::valueChanged, this, syncToolSettings);

    auto* colRow = new QHBoxLayout;
    m_collisionOverlay = new QCheckBox(tr("Collision Wireframe"), toolsBox);
    m_rebuildCollisionBtn = new QPushButton(tr("Rebuild Collision"), toolsBox);
    colRow->addWidget(m_collisionOverlay);
    colRow->addWidget(m_rebuildCollisionBtn);
    toolsLayout->addLayout(colRow);
    connect(m_collisionOverlay, &QCheckBox::toggled, this, [this](bool checked) {
        if (m_viewport) m_viewport->setCollisionOverlayVisible(checked);
    });
    connect(m_rebuildCollisionBtn, &QPushButton::clicked, this, &WorldMeshPanel::onRebuildCollision);
    mainLayout->addWidget(toolsBox);

    // ── 2. Selected WorldMesh & Template Mode ─────────────────────────────────
    auto* selBox = new QGroupBox(tr("WorldMesh Instance & Template Mode"), content);
    auto* selLayout = new QVBoxLayout(selBox);
    m_statusLabel = new QLabel(tr("No scene object selected."), selBox);
    m_statusLabel->setWordWrap(true);
    m_statsLabel = new QLabel(selBox);
    m_statsLabel->setProperty("role", "muted");
    m_statsLabel->setWordWrap(true);
    m_attachBtn = new QPushButton(tr("Attach WorldMeshComponent"), selBox);
    selLayout->addWidget(m_statusLabel);
    selLayout->addWidget(m_statsLabel);
    selLayout->addWidget(m_attachBtn);

    auto* selForm = new QFormLayout;
    m_templateMode = new QComboBox(selBox);
    m_templateMode->addItems({tr("Linked Template (Shared .wmesh)"), tr("Local Copy (Per-Scene)")});
    m_templateNameEdit = new QLineEdit(selBox);
    m_localPathEdit = new QLineEdit(selBox);
    m_collisionEnabled = new QCheckBox(tr("Collision Enabled"), selBox);
    selForm->addRow(tr("Mode"), m_templateMode);
    selForm->addRow(tr("Template"), m_templateNameEdit);
    selForm->addRow(tr("Local .wmesh"), m_localPathEdit);
    selForm->addRow(QString(), m_collisionEnabled);
    selLayout->addLayout(selForm);

    auto* ioRow = new QHBoxLayout;
    m_saveWMeshBtn = new QPushButton(tr("Save .wmesh"), selBox);
    m_loadWMeshBtn = new QPushButton(tr("Load .wmesh"), selBox);
    ioRow->addWidget(m_saveWMeshBtn);
    ioRow->addWidget(m_loadWMeshBtn);
    selLayout->addLayout(ioRow);

    connect(m_attachBtn, &QPushButton::clicked, this, [this]() {
        if (!m_viewport || !m_viewport->editorSession()) return;
        const int idx = m_viewport->selectedObjectIndex();
        if (idx < 0) return;
        auto* obj = m_viewport->editorSession()->FindObject(
            m_viewport->editorSession()->ObjectAt(static_cast<size_t>(idx)));
        if (!obj) return;
        if (!obj->ComponentWithInterface(Caver::WorldMeshComponent::Interface())) {
            Caver::WorldMeshComponent mesh;
            mesh.SetLocalAsset(buildProceduralAsset(), {});
            Caver::Proto::Component encoded;
            mesh.SaveToProtobufMessage(&encoded);
            QString error;
            if (!m_viewport->appendComponents({idx}, {QByteArray::fromStdString(encoded.SerializeAsString())}, error))
                QMessageBox::warning(this, tr("Attach WorldMesh"), error);
            refreshFromSelection();
        }
    });
    connect(m_templateMode, &QComboBox::currentIndexChanged, this, &WorldMeshPanel::onTemplateModeChanged);
    connect(m_saveWMeshBtn, &QPushButton::clicked, this, &WorldMeshPanel::onSaveWMesh);
    connect(m_loadWMeshBtn, &QPushButton::clicked, this, &WorldMeshPanel::onLoadWMesh);
    connect(m_collisionEnabled, &QCheckBox::toggled, this, [this](bool enabled) {
        if (m_updating) return;
        if (auto* comp = editableComponent()) {
            comp->SetCollisionEnabled(enabled);
            if (m_viewport) m_viewport->commitWorldMeshEdit();
        }
    });
    mainLayout->addWidget(selBox);

    // ── 3. Import .glb -> .wmesh ──────────────────────────────────────────────
    auto* importBox = new QGroupBox(tr("Import .glb -> .wmesh"), content);
    auto* importLayout = new QVBoxLayout(importBox);
    auto* importForm = new QFormLayout;
    auto* glbRow = new QHBoxLayout;
    m_glbPathEdit = new QLineEdit(importBox);
    m_glbPathEdit->setPlaceholderText(tr("Path to .glb model..."));
    auto* browseGlb = new QPushButton(tr("..."), importBox);
    browseGlb->setFixedWidth(32);
    glbRow->addWidget(m_glbPathEdit, 1);
    glbRow->addWidget(browseGlb);

    m_wmeshOutEdit = new QLineEdit(importBox);
    m_wmeshOutEdit->setPlaceholderText(tr("Output .wmesh path"));
    m_importTemplateEdit = new QLineEdit(importBox);
    m_importTemplateEdit->setPlaceholderText(tr("Template name"));
    m_spawnAfterImport = new QCheckBox(tr("Spawn in Scene after Import"), importBox);
    m_spawnAfterImport->setChecked(true);

    importForm->addRow(tr("Source .glb"), glbRow);
    importForm->addRow(tr("Output .wmesh"), m_wmeshOutEdit);
    importForm->addRow(tr("Template Name"), m_importTemplateEdit);
    importForm->addRow(QString(), m_spawnAfterImport);
    importLayout->addLayout(importForm);

    auto* importBtn = new QPushButton(tr("Import .glb -> .wmesh && Register"), importBox);
    importLayout->addWidget(importBtn);
    connect(browseGlb, &QPushButton::clicked, this, [this]() {
        const QString path = QFileDialog::getOpenFileName(this, tr("Select .glb Model"), {}, tr("glTF Binary (*.glb)"));
        if (path.isEmpty()) return;
        m_glbPathEdit->setText(path);
        const QFileInfo fi(path);
        if (m_importTemplateEdit->text().trimmed().isEmpty())
            m_importTemplateEdit->setText(fi.completeBaseName());
        if (m_wmeshOutEdit->text().trimmed().isEmpty())
            m_wmeshOutEdit->setText(fi.dir().filePath(fi.completeBaseName() + ".wmesh"));
    });
    connect(importBtn, &QPushButton::clicked, this, &WorldMeshPanel::onImportGLB);
    mainLayout->addWidget(importBox);

    // ── 4. Procedural Shape & Curvature Generator ─────────────────────────────
    auto* genBox = new QGroupBox(tr("Procedural & Curvature Generator"), content);
    auto* genLayout = new QVBoxLayout(genBox);
    auto* genForm = new QFormLayout;

    m_shapeKind = new QComboBox(genBox);
    m_shapeKind->addItems({tr("Box"), tr("Sphere"), tr("Cylinder"), tr("Ramp / Prism"), tr("Spline / Bezier Bridge")});
    m_sizeX = new QDoubleSpinBox(genBox); m_sizeX->setRange(1.0, 5000.0); m_sizeX->setValue(120.0);
    m_sizeY = new QDoubleSpinBox(genBox); m_sizeY->setRange(1.0, 5000.0); m_sizeY->setValue(80.0);
    m_sizeZ = new QDoubleSpinBox(genBox); m_sizeZ->setRange(1.0, 5000.0); m_sizeZ->setValue(120.0);
    m_subdivX = new QSpinBox(genBox); m_subdivX->setRange(0, 64); m_subdivX->setValue(1);
    m_subdivY = new QSpinBox(genBox); m_subdivY->setRange(0, 64); m_subdivY->setValue(1);
    m_subdivZ = new QSpinBox(genBox); m_subdivZ->setRange(0, 64); m_subdivZ->setValue(1);
    m_prismRatio = new QDoubleSpinBox(genBox); m_prismRatio->setRange(0.0, 1.0); m_prismRatio->setSingleStep(0.05); m_prismRatio->setValue(0.5);
    m_hemisphere = new QCheckBox(tr("Hemisphere (Sphere)"), genBox);
    m_capEnds = new QCheckBox(tr("Cap Top & Bottom (Cylinder)"), genBox); m_capEnds->setChecked(true);
    m_splineWidth = new QDoubleSpinBox(genBox); m_splineWidth->setRange(2.0, 1000.0); m_splineWidth->setValue(80.0);
    m_splineThickness = new QDoubleSpinBox(genBox); m_splineThickness->setRange(1.0, 500.0); m_splineThickness->setValue(18.0);
    m_splineSegments = new QSpinBox(genBox); m_splineSegments->setRange(2, 64); m_splineSegments->setValue(12);
    m_splineCurveType = new QComboBox(genBox);
    m_splineCurveType->addItems({tr("Catmull-Rom Spline"), tr("Cubic Bezier (4 pts)")});
    m_splineClosed = new QCheckBox(tr("Closed Spline Loop"), genBox);
    m_genTexEdit = new QLineEdit(QStringLiteral("fire_grass"), genBox);
    m_genUvU = new QDoubleSpinBox(genBox); m_genUvU->setRange(0.01, 100.0); m_genUvU->setValue(1.0);
    m_genUvV = new QDoubleSpinBox(genBox); m_genUvV->setRange(0.01, 100.0); m_genUvV->setValue(1.0);
    m_livePreview = new QCheckBox(tr("Live Preview on Selected"), genBox);

    genForm->addRow(tr("Shape"), m_shapeKind);
    genForm->addRow(tr("Size X / Radius"), m_sizeX);
    genForm->addRow(tr("Size Y / Height"), m_sizeY);
    genForm->addRow(tr("Size Z"), m_sizeZ);
    genForm->addRow(tr("Subdiv W / Radial"), m_subdivX);
    genForm->addRow(tr("Subdiv H / Rings"), m_subdivY);
    genForm->addRow(tr("Subdiv D"), m_subdivZ);
    genForm->addRow(tr("Prism Apex Ratio"), m_prismRatio);
    genForm->addRow(QString(), m_hemisphere);
    genForm->addRow(QString(), m_capEnds);
    genForm->addRow(tr("Spline Width"), m_splineWidth);
    genForm->addRow(tr("Spline Thickness"), m_splineThickness);
    genForm->addRow(tr("Curve Segments"), m_splineSegments);
    genForm->addRow(tr("Curve Type"), m_splineCurveType);
    genForm->addRow(QString(), m_splineClosed);
    genForm->addRow(tr("Texture"), m_genTexEdit);
    genForm->addRow(tr("UV Scale U"), m_genUvU);
    genForm->addRow(tr("UV Scale V"), m_genUvV);
    genForm->addRow(QString(), m_livePreview);
    genLayout->addLayout(genForm);

    m_splineInfoLabel = new QLabel(genBox);
    m_splineInfoLabel->setProperty("role", "muted");
    m_splineInfoLabel->setWordWrap(true);
    genLayout->addWidget(m_splineInfoLabel);

    auto* splineBtnRow = new QHBoxLayout;
    auto* addCtrlPt = new QPushButton(tr("+ Control Pt"), genBox);
    auto* resetCtrlPts = new QPushButton(tr("Reset Curve"), genBox);
    splineBtnRow->addWidget(addCtrlPt);
    splineBtnRow->addWidget(resetCtrlPts);
    genLayout->addLayout(splineBtnRow);

    auto* genBtnRow = new QHBoxLayout;
    auto* spawnBtn = new QPushButton(tr("Spawn New Object"), genBox);
    auto* applySelBtn = new QPushButton(tr("Apply to Selected"), genBox);
    genBtnRow->addWidget(spawnBtn);
    genBtnRow->addWidget(applySelBtn);
    genLayout->addLayout(genBtnRow);

    auto maybeLivePreview = [this]() {
        if (m_livePreview->isChecked() && selectedComponent())
            applyGeneratedAsset(false);
    };
    connect(m_shapeKind, &QComboBox::currentIndexChanged, this, maybeLivePreview);
    connect(m_sizeX, &QDoubleSpinBox::valueChanged, this, maybeLivePreview);
    connect(m_sizeY, &QDoubleSpinBox::valueChanged, this, maybeLivePreview);
    connect(m_sizeZ, &QDoubleSpinBox::valueChanged, this, maybeLivePreview);
    connect(m_subdivX, &QSpinBox::valueChanged, this, maybeLivePreview);
    connect(m_subdivY, &QSpinBox::valueChanged, this, maybeLivePreview);
    connect(m_subdivZ, &QSpinBox::valueChanged, this, maybeLivePreview);
    connect(m_prismRatio, &QDoubleSpinBox::valueChanged, this, maybeLivePreview);
    connect(m_hemisphere, &QCheckBox::toggled, this, maybeLivePreview);
    connect(m_capEnds, &QCheckBox::toggled, this, maybeLivePreview);
    connect(m_splineWidth, &QDoubleSpinBox::valueChanged, this, maybeLivePreview);
    connect(m_splineThickness, &QDoubleSpinBox::valueChanged, this, maybeLivePreview);
    connect(m_splineSegments, &QSpinBox::valueChanged, this, maybeLivePreview);
    connect(m_splineCurveType, &QComboBox::currentIndexChanged, this, maybeLivePreview);
    connect(m_splineClosed, &QCheckBox::toggled, this, maybeLivePreview);
    connect(m_genUvU, &QDoubleSpinBox::valueChanged, this, maybeLivePreview);
    connect(m_genUvV, &QDoubleSpinBox::valueChanged, this, maybeLivePreview);

    connect(addCtrlPt, &QPushButton::clicked, this, [this]() {
        const auto& back = m_splinePoints.empty() ? Caver::Vector3{0, 0, 0} : m_splinePoints.back();
        m_splinePoints.push_back({back.x + 80.0f, back.y, back.z});
        refreshSplineList();
        syncSplineToViewport();
        if (m_livePreview->isChecked() && selectedComponent()) applyGeneratedAsset(false);
    });
    connect(resetCtrlPts, &QPushButton::clicked, this, [this]() {
        m_splinePoints = {{-120, 0, 0}, {-40, 45, 0}, {40, 45, 0}, {120, 0, 0}};
        refreshSplineList();
        syncSplineToViewport();
        if (m_livePreview->isChecked() && selectedComponent()) applyGeneratedAsset(false);
    });
    connect(spawnBtn, &QPushButton::clicked, this, [this]() { applyGeneratedAsset(true); });
    connect(applySelBtn, &QPushButton::clicked, this, [this]() { applyGeneratedAsset(false); });
    mainLayout->addWidget(genBox);

    // ── 5. Material & Texture Editor ──────────────────────────────────────────
    auto* matBox = new QGroupBox(tr("Material & Texture Editor"), content);
    auto* matLayout = new QVBoxLayout(matBox);
    auto* matForm = new QFormLayout;

    m_submeshCombo = new QComboBox(matBox);
    auto* texRow = new QHBoxLayout;
    m_matTexEdit = new QLineEdit(matBox);
    auto* browseTex = new QPushButton(tr("..."), matBox);
    browseTex->setFixedWidth(32);
    texRow->addWidget(m_matTexEdit, 1);
    texRow->addWidget(browseTex);

    m_tintBtn = new QPushButton(tr("Pick Tint Color"), matBox);
    m_uvTileU = new QDoubleSpinBox(matBox); m_uvTileU->setRange(0.01, 100.0); m_uvTileU->setValue(1.0);
    m_uvTileV = new QDoubleSpinBox(matBox); m_uvTileV->setRange(0.01, 100.0); m_uvTileV->setValue(1.0);
    m_uvOffU = new QDoubleSpinBox(matBox); m_uvOffU->setRange(-100.0, 100.0); m_uvOffU->setValue(0.0);
    m_uvOffV = new QDoubleSpinBox(matBox); m_uvOffV->setRange(-100.0, 100.0); m_uvOffV->setValue(0.0);
    m_roughness = new QDoubleSpinBox(matBox); m_roughness->setRange(0.0, 1.0); m_roughness->setSingleStep(0.05); m_roughness->setValue(0.8);
    m_doubleSided = new QCheckBox(tr("Double-Sided"), matBox);

    matForm->addRow(tr("Submesh"), m_submeshCombo);
    matForm->addRow(tr("Texture"), texRow);
    matForm->addRow(tr("Tint"), m_tintBtn);
    matForm->addRow(tr("UV Tiling U"), m_uvTileU);
    matForm->addRow(tr("UV Tiling V"), m_uvTileV);
    matForm->addRow(tr("UV Offset U"), m_uvOffU);
    matForm->addRow(tr("UV Offset V"), m_uvOffV);
    matForm->addRow(tr("Roughness"), m_roughness);
    matForm->addRow(QString(), m_doubleSided);
    matLayout->addLayout(matForm);

    auto* applyMatBtn = new QPushButton(tr("Apply Material & UVs"), matBox);
    matLayout->addWidget(applyMatBtn);

    connect(browseTex, &QPushButton::clicked, this, [this]() {
        const QString path = QFileDialog::getOpenFileName(this, tr("Select Texture"), {},
            tr("Textures (*.png *.pvr *.jpg *.jpeg)"));
        if (!path.isEmpty()) m_matTexEdit->setText(QFileInfo(path).completeBaseName());
    });
    connect(m_submeshCombo, &QComboBox::currentIndexChanged, this, &WorldMeshPanel::onMaterialSelected);
    connect(m_tintBtn, &QPushButton::clicked, this, &WorldMeshPanel::onPickTintColor);
    connect(applyMatBtn, &QPushButton::clicked, this, &WorldMeshPanel::onApplyMaterial);
    mainLayout->addWidget(matBox);
    mainLayout->addStretch();

    if (m_viewport && m_viewport->worldMeshTool()) {
        m_viewport->worldMeshTool()->setOnSplineChanged([this](const std::vector<Caver::Vector3>& pts) {
            m_splinePoints = pts;
            refreshSplineList();
            if (selectedComponent()) applyGeneratedAsset(false);
        });
    }

    refreshSplineList();
    refreshFromSelection();
}

Caver::WorldMeshComponent* WorldMeshPanel::selectedComponent(Caver::SceneObject** outObj) const {
    if (!m_viewport || !m_viewport->editorSession()) return nullptr;
    const int idx = m_viewport->selectedObjectIndex();
    if (idx < 0 || static_cast<size_t>(idx) >= m_viewport->editorSession()->ObjectCount())
        return nullptr;
    auto* obj = m_viewport->editorSession()->FindObject(
        m_viewport->editorSession()->ObjectAt(static_cast<size_t>(idx)));
    if (!obj) return nullptr;
    if (outObj) *outObj = obj;
    return static_cast<Caver::WorldMeshComponent*>(
        obj->ComponentWithInterface(Caver::WorldMeshComponent::Interface()));
}

Caver::WorldMeshComponent* WorldMeshPanel::editableComponent() const {
    Caver::SceneObject* owner = nullptr;
    auto* component = selectedComponent(&owner);
    if (!component || !owner || owner->IsInLockedGroup() ||
        m_viewport->isSimulating() || m_viewport->hasPlacementDraft())
        return nullptr;
    return component;
}

void WorldMeshPanel::refreshFromSelection() {
    const QSignalBlocker b1(m_templateMode);
    const QSignalBlocker b2(m_collisionEnabled);
    m_updating = true;

    Caver::SceneObject* obj = nullptr;
    auto* comp = selectedComponent(&obj);
    if (!obj) {
        m_statusLabel->setText(tr("No scene object selected."));
        m_statsLabel->clear();
        m_attachBtn->setVisible(false);
        refreshMaterialUI(nullptr);
        m_updating = false;
        return;
    }

    if (!comp) {
        m_statusLabel->setText(tr("Selected: %1 (no WorldMeshComponent)").arg(QString::fromStdString(obj->m_identifier)));
        m_statsLabel->clear();
        m_attachBtn->setVisible(true);
        refreshMaterialUI(nullptr);
        m_updating = false;
        return;
    }

    m_attachBtn->setVisible(false);
    m_statusLabel->setText(comp->IsLinkedTemplate()
        ? tr("%1 is linked. Choose Local Copy to edit its geometry or materials.")
            .arg(QString::fromStdString(obj->m_identifier))
        : tr("Selected WorldMesh: %1").arg(QString::fromStdString(obj->m_identifier)));
    m_templateMode->setCurrentIndex(comp->IsLinkedTemplate() ? 0 : 1);
    m_templateNameEdit->setText(QString::fromStdString(comp->TemplateName()));
    m_localPathEdit->setText(QString::fromStdString(comp->LocalWMeshPath()));
    m_collisionEnabled->setChecked(comp->IsCollisionEnabled());

    if (auto asset = comp->Asset()) {
        m_statsLabel->setText(tr("Submeshes: %1 | Verts: %2 | Tris: %3 | Col Tris: %4")
            .arg(asset->Submeshes().size())
            .arg(asset->TotalVertexCount())
            .arg(asset->TotalTriangleCount())
            .arg(asset->TotalCollisionTriangleCount()));
    } else {
        m_statsLabel->setText(tr("No WorldMeshAsset bound."));
    }

    refreshMaterialUI(comp);
    m_updating = false;
}

boost::shared_ptr<Caver::WorldMeshAsset> WorldMeshPanel::buildProceduralAsset() const {
    const std::string tex = m_genTexEdit->text().trimmed().toStdString();
    boost::shared_ptr<Caver::WorldMeshAsset> asset;
    switch (m_shapeKind->currentIndex()) {
    case ShapeBox:
        asset = Caver::WorldMeshAsset::CreateBox(
            {static_cast<float>(m_sizeX->value()),
             static_cast<float>(m_sizeY->value()),
             static_cast<float>(m_sizeZ->value())},
            m_subdivX->value(), m_subdivY->value(), m_subdivZ->value(), tex);
        break;
    case ShapeSphere:
        asset = Caver::WorldMeshAsset::CreateSphere(
            static_cast<float>(m_sizeX->value()) * 0.5f,
            static_cast<float>(m_sizeY->value()),
            std::max(4, m_subdivX->value() * 4 + 8),
            std::max(3, m_subdivY->value() * 2 + 4),
            m_hemisphere->isChecked(), tex);
        break;
    case ShapeCylinder:
        asset = Caver::WorldMeshAsset::CreateCylinder(
            static_cast<float>(m_sizeX->value()) * 0.5f,
            static_cast<float>(m_sizeZ->value()) * 0.5f,
            static_cast<float>(m_sizeY->value()),
            std::max(4, m_subdivX->value() * 4 + 8),
            m_subdivY->value(),
            m_capEnds->isChecked(), m_capEnds->isChecked(), tex);
        break;
    case ShapePrism:
        asset = Caver::WorldMeshAsset::CreatePrism(
            {static_cast<float>(m_sizeX->value()),
             static_cast<float>(m_sizeY->value()),
             static_cast<float>(m_sizeZ->value())},
            static_cast<float>(m_prismRatio->value()),
            m_subdivX->value(), m_subdivY->value(), m_subdivZ->value(), tex);
        break;
    case ShapeSplineBridge: {
        const bool isBezier = (m_splineCurveType->currentIndex() == 1);
        std::vector<Caver::Vector3> pts = isBezier
            ? evaluateCubicBezierStrip(m_splinePoints, m_splineSegments->value())
            : m_splinePoints;
        asset = Caver::WorldMeshAsset::CreateLoftedCurveStrip(
            pts,
            static_cast<float>(m_splineWidth->value()),
            static_cast<float>(m_splineThickness->value()),
            isBezier ? 1 : m_splineSegments->value(),
            !isBezier,
            m_splineClosed->isChecked(),
            tex);
        break;
    }
    }

    if (asset) {
        const float su = static_cast<float>(m_genUvU->value());
        const float sv = static_cast<float>(m_genUvV->value());
        for (auto& mat : asset->Materials()) {
            mat.uvScale = {su, sv};
        }
        asset->RebuildCollision();
    }
    return asset;
}

void WorldMeshPanel::applyGeneratedAsset(bool createNewObject) {
    if (!m_viewport) return;
    auto asset = buildProceduralAsset();
    if (!asset) return;

    if (createNewObject) {
        const QString baseName = m_shapeKind->currentText().toLower().replace(' ', '_').replace('/', '_');
        m_viewport->appendWorldMeshObject(QString(), asset, baseName, false);
        refreshFromSelection();
        return;
    }

    auto* comp = editableComponent();
    if (!comp || comp->IsLinkedTemplate()) return;
    comp->SetLocalAsset(asset, {});
    m_viewport->commitWorldMeshEdit(true);
    refreshFromSelection();
}

void WorldMeshPanel::refreshMaterialUI(Caver::WorldMeshComponent* comp) {
    const QSignalBlocker b(m_submeshCombo);
    m_submeshCombo->clear();
    if (!comp || !comp->Asset()) return;
    const auto asset = comp->Asset();
    for (size_t i = 0; i < asset->Submeshes().size(); ++i) {
        const auto& sub = asset->Submeshes()[i];
        QString label = sub.name.empty() ? tr("Submesh %1").arg(i) : QString::fromStdString(sub.name);
        label += tr(" (%1 tris)").arg(sub.indices.size() / 3);
        m_submeshCombo->addItem(label, static_cast<int>(i));
    }
    if (m_submeshCombo->count() > 0) {
        onMaterialSelected(0);
    }
}

void WorldMeshPanel::refreshSplineList() {
    m_splineInfoLabel->setText(tr("Spline control points: %1 (switch to Spline tool to drag in 3D)")
                               .arg(m_splinePoints.size()));
}

void WorldMeshPanel::syncSplineToViewport() {
    if (m_viewport && m_viewport->worldMeshTool()) {
        m_viewport->worldMeshTool()->setSplineControlPoints(m_splinePoints);
    }
}

void WorldMeshPanel::onImportGLB() {
    const QString glbPath = m_glbPathEdit->text().trimmed();
    const QString wmeshPath = m_wmeshOutEdit->text().trimmed();
    const QString tplName = m_importTemplateEdit->text().trimmed();
    if (glbPath.isEmpty() || wmeshPath.isEmpty() || tplName.isEmpty()) {
        QMessageBox::warning(this, tr("Import .glb"), tr("Please specify .glb path, output .wmesh path, and template name."));
        return;
    }

    boost::shared_ptr<Caver::WorldMeshAsset> asset(new Caver::WorldMeshAsset());
    if (!asset->ImportFromGLB(glbPath.toStdString())) {
        QMessageBox::critical(this, tr("Import .glb Failed"), tr("Could not import .glb file: %1").arg(glbPath));
        return;
    }
    asset->RebuildCollision();
    if (!asset->SaveToWMesh(wmeshPath.toStdString())) {
        QMessageBox::critical(this, tr("Save .wmesh Failed"), tr("Could not write .wmesh file: %1").arg(wmeshPath));
        return;
    }

    if (m_viewport) {
        auto* session = m_viewport->editorSession();
        if (auto* registry = session->GetWorldTemplateRegistry()) {
            registry->RegisterAsset(tplName.toStdString(), asset, wmeshPath.toStdString());
            registry->RegisterTemplatesIntoLibrary(session->GetScene()->m_objectLibrary.get());
        }
    }

    if (m_spawnAfterImport->isChecked() && m_viewport) {
        m_viewport->appendWorldMeshObject(tplName, asset, tplName, true);
        refreshFromSelection();
    }
}

void WorldMeshPanel::onRebuildCollision() {
    auto* comp = editableComponent();
    if (!comp) return;
    if (comp->IsLinkedTemplate()) return;
    comp->RebuildCollision();
    if (m_viewport) m_viewport->commitWorldMeshEdit(true);
    refreshFromSelection();
}

void WorldMeshPanel::onSaveWMesh() {
    auto* comp = selectedComponent();
    if (!comp || !comp->Asset()) return;
    QString path = m_localPathEdit->text().trimmed();
    if (path.isEmpty()) {
        path = QFileDialog::getSaveFileName(this, tr("Save .wmesh"), {}, tr("WorldMesh (*.wmesh)"));
        if (path.isEmpty()) return;
        m_localPathEdit->setText(path);
    }
    std::vector<uint8_t> bytes;
    QSaveFile file(path);
    if (!comp->Asset()->SaveToBytes(bytes) || !file.open(QIODevice::WriteOnly) ||
        file.write(reinterpret_cast<const char*>(bytes.data()), bytes.size()) !=
            static_cast<qint64>(bytes.size()) || !file.commit())
        QMessageBox::warning(this, tr("Save .wmesh"), tr("Failed to save %1").arg(path));
}

void WorldMeshPanel::onLoadWMesh() {
    auto* comp = editableComponent();
    if (!comp) return;
    const QString path = QFileDialog::getOpenFileName(this, tr("Load .wmesh"), {}, tr("WorldMesh (*.wmesh)"));
    if (path.isEmpty()) return;
    m_localPathEdit->setText(path);
    if (comp->LoadLocalWMesh(path.toStdString())) {
        if (m_viewport) m_viewport->commitWorldMeshEdit();
        refreshFromSelection();
    } else {
        QMessageBox::warning(this, tr("Load .wmesh"), tr("Failed to load %1").arg(path));
    }
}

void WorldMeshPanel::onTemplateModeChanged(int index) {
    if (m_updating) return;
    auto* comp = editableComponent();
    if (!comp) return;
    if (index == 0) {
        auto key = m_templateNameEdit->text().trimmed().toStdString();
        if (key.empty()) key = comp->TemplateName();
        auto* registry = m_viewport->editorSession()->GetWorldTemplateRegistry();
        const auto asset = registry ? registry->FindAsset(key) : boost::shared_ptr<Caver::WorldMeshAsset>{};
        if (!asset) {
            QMessageBox::warning(this, tr("Link WorldMesh"), tr("The named WorldMesh template is unavailable."));
            refreshFromSelection();
            return;
        }
        comp->SetSharedAsset(asset, key);
    } else {
        comp->UnlinkTemplate();
    }
    if (m_viewport) m_viewport->commitWorldMeshEdit();
    refreshFromSelection();
}

void WorldMeshPanel::onMaterialSelected(int index) {
    auto* comp = selectedComponent();
    if (!comp || !comp->Asset() || index < 0) return;
    const auto asset = comp->Asset();
    if (static_cast<size_t>(index) >= asset->Submeshes().size()) return;
    const uint32_t matIdx = asset->Submeshes()[static_cast<size_t>(index)].materialIndex;
    if (matIdx >= asset->Materials().size()) return;
    const auto& mat = asset->Materials()[matIdx];
    m_matTexEdit->setText(QString::fromStdString(mat.albedoTextureName));
    m_uvTileU->setValue(mat.uvScale.x);
    m_uvTileV->setValue(mat.uvScale.y);
    m_roughness->setValue(mat.roughness);
    m_doubleSided->setChecked(mat.doubleSided);
}

void WorldMeshPanel::onPickTintColor() {
    auto* comp = editableComponent();
    if (!comp || comp->IsLinkedTemplate() || !comp->Asset()) return;
    const int subIdx = m_submeshCombo->currentIndex();
    if (subIdx < 0 || static_cast<size_t>(subIdx) >= comp->Asset()->Submeshes().size()) return;
    const uint32_t matIdx = comp->Asset()->Submeshes()[static_cast<size_t>(subIdx)].materialIndex;
    Caver::FloatColor cur = (matIdx < comp->Asset()->Materials().size())
        ? comp->Asset()->Materials()[matIdx].tint : comp->Tint();
    QColor init = QColor::fromRgbF(cur.r, cur.g, cur.b, cur.a);
    QColor picked = QColorDialog::getColor(init, this, tr("Select Material Tint"), QColorDialog::ShowAlphaChannel);
    if (!picked.isValid()) return;
    Caver::FloatColor next;
    next.r = static_cast<float>(picked.redF());
    next.g = static_cast<float>(picked.greenF());
    next.b = static_cast<float>(picked.blueF());
    next.a = static_cast<float>(picked.alphaF());
    comp->SetMaterialTint(matIdx, next);
    comp->SetTint(next);
    if (m_viewport) m_viewport->commitWorldMeshEdit(true);
}

void WorldMeshPanel::onApplyMaterial() {
    auto* comp = editableComponent();
    if (!comp || comp->IsLinkedTemplate() || !comp->Asset()) return;
    const int subIdx = m_submeshCombo->currentIndex();
    if (subIdx < 0 || static_cast<size_t>(subIdx) >= comp->Asset()->Submeshes().size()) return;
    const uint32_t matIdx = comp->Asset()->Submeshes()[static_cast<size_t>(subIdx)].materialIndex;

    comp->SetMaterialTexture(matIdx, m_matTexEdit->text().trimmed().toStdString());
    comp->SetMaterialUVScale(matIdx, {static_cast<float>(m_uvTileU->value()),
                                      static_cast<float>(m_uvTileV->value())});
    if (std::abs(m_uvOffU->value()) > 1e-4 || std::abs(m_uvOffV->value()) > 1e-4) {
        comp->ScaleSubmeshUVs(static_cast<size_t>(subIdx), {1.0f, 1.0f},
                              {static_cast<float>(m_uvOffU->value()),
                               static_cast<float>(m_uvOffV->value())});
        m_uvOffU->setValue(0.0);
        m_uvOffV->setValue(0.0);
    }
    if (matIdx < comp->Asset()->Materials().size()) {
        auto& mat = comp->Asset()->Materials()[matIdx];
        mat.roughness = static_cast<float>(m_roughness->value());
        mat.doubleSided = m_doubleSided->isChecked();
    }
    if (m_viewport) m_viewport->commitWorldMeshEdit(true);
}

} // namespace ruby
