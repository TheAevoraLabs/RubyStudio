#pragma once

#include <QAbstractListModel>
#include <QMutex>
#include <QPointF>
#include <QQuickFramebufferObject>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>
#include <QVector3D>

#include <cstdint>
#include <memory>
#include <vector>

#include "ruby/editor/native_scene_tools.h"
#include "tools/boulderx.h"

namespace ruby::android {

struct RecaverObjectItem {
    QString name;
    QString templateName;
    QString roleLabel;
    QString roleColor;
    QString iconKey;
    QString category;
    bool hidden = false;
    bool isGround = false;
    bool isWater = false;
};

class RubyRecaverObjectListModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        TemplateRole,
        HiddenRole,
        IndexRole,
        RoleLabelRole,
        RoleColorRole,
        IconKeyRole,
        CategoryRole,
        IsGroundRole,
        IsWaterRole
    };

    explicit RubyRecaverObjectListModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setObjects(QVector<RecaverObjectItem> items);
    void toggleHidden(int idx);
    QVariantList snapshot() const;

private:
    QVector<RecaverObjectItem> m_objects;
};

class RubyRecaverRenderSession;

/// ReCaver-native QQuickFramebufferObject viewport.
/// Uses zero-copy QSGVulkanTexture::fromNative when the QQuickWindow runs on Vulkan,
/// and EditorViewportTouch::Render (GLES1 offscreen FBO) when running on OpenGL.
/// Preserves 100% of RubyQuickViewport's QML contract plus ReCaver Dev8 extensions.
class RubyRecaverViewport : public QQuickFramebufferObject {
    Q_OBJECT

    // ── Legacy RubyQuickViewport QML Contract (53 Q_PROPERTY) ───────────────
    Q_PROPERTY(int gizmoMode READ gizmoMode WRITE setGizmoMode NOTIFY gizmoModeChanged)
    Q_PROPERTY(int selectedObject READ selectedObject WRITE selectObject NOTIFY selectedObjectChanged)
    Q_PROPERTY(int objectCount READ objectCount NOTIFY sceneLoaded)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY undoStateChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY undoStateChanged)
    Q_PROPERTY(QObject* objectListModel READ objectListModel CONSTANT)
    Q_PROPERTY(bool dirty READ isDirty NOTIFY dirtyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(bool isModel READ isModel NOTIFY modelLoaded)
    Q_PROPERTY(int meshCount READ meshCount NOTIFY modelLoaded)
    Q_PROPERTY(int vertexCount READ vertexCount NOTIFY modelLoaded)
    Q_PROPERTY(int triangleCount READ triangleCount NOTIFY modelLoaded)
    Q_PROPERTY(QString modelName READ modelName NOTIFY modelLoaded)
    Q_PROPERTY(int frameCount READ frameCount NOTIFY modelLoaded)
    Q_PROPERTY(float frame READ frame WRITE setFrame NOTIFY frameChanged)
    Q_PROPERTY(float modelRadius READ modelRadius NOTIFY modelLoaded)
    Q_PROPERTY(bool isSceneLoading READ isSceneLoading NOTIFY isSceneLoadingChanged)
    Q_PROPERTY(float loadingProgress READ loadingProgress NOTIFY loadingProgressChanged)
    Q_PROPERTY(QString loadingStatus READ loadingStatus NOTIFY loadingStatusChanged)

    Q_PROPERTY(int cameraMode READ cameraMode WRITE setCameraMode NOTIFY cameraModeChanged)
    Q_PROPERTY(bool isGameView READ isGameView NOTIFY cameraModeChanged)
    Q_PROPERTY(float cameraX READ cameraX NOTIFY cameraChanged)
    Q_PROPERTY(float cameraY READ cameraY NOTIFY cameraChanged)
    Q_PROPERTY(float cameraZ READ cameraZ NOTIFY cameraChanged)
    Q_PROPERTY(float cameraPitch READ cameraPitch NOTIFY cameraChanged)
    Q_PROPERTY(float cameraYaw READ cameraYaw NOTIFY cameraChanged)
    Q_PROPERTY(float cameraDistance READ cameraDistance NOTIFY cameraChanged)
    Q_PROPERTY(float navStep READ navStep WRITE setNavStep NOTIFY navStepChanged)
    Q_PROPERTY(bool meshEditActive READ meshEditActive NOTIFY meshEditActiveChanged)
    Q_PROPERTY(bool canMeshEdit READ canMeshEdit NOTIFY selectedObjectChanged)
    Q_PROPERTY(int selectedMeshVertex READ selectedMeshVertex NOTIFY selectedMeshVertexChanged)
    Q_PROPERTY(int meshVertexCount READ meshVertexCount NOTIFY meshEditVerticesChanged)
    Q_PROPERTY(double meshEditZ READ meshEditZ WRITE setMeshEditZ NOTIFY meshEditZChanged)
    Q_PROPERTY(QString groundGeneratorStatus READ groundGeneratorStatus NOTIFY groundGeneratorStatusChanged)

    Q_PROPERTY(bool holdToSelect READ holdToSelect WRITE setHoldToSelect NOTIFY holdToSelectChanged)
    Q_PROPERTY(bool isSelectedWater READ isSelectedWater NOTIFY selectedWaterChanged)
    Q_PROPERTY(double selectedWaterDepth READ selectedWaterDepth WRITE setSelectedWaterDepth NOTIFY selectedWaterPropertiesChanged)
    Q_PROPERTY(bool waterEditActive READ waterEditActive NOTIFY waterEditActiveChanged)
    Q_PROPERTY(bool canWaterMeshEdit READ canWaterMeshEdit NOTIFY selectedWaterChanged)
    Q_PROPERTY(int selectedWaterVertex READ selectedWaterVertex NOTIFY selectedWaterVertexChanged)
    Q_PROPERTY(int waterVertexCount READ waterVertexCount NOTIFY waterEditVerticesChanged)
    Q_PROPERTY(double waterEditWidth READ waterEditWidth NOTIFY waterEditVerticesChanged)
    Q_PROPERTY(double waterEditHeight READ waterEditHeight NOTIFY waterEditVerticesChanged)
    Q_PROPERTY(double waterEditSurfaceY READ waterEditSurfaceY NOTIFY waterEditVerticesChanged)
    Q_PROPERTY(double waterEditBedY READ waterEditBedY NOTIFY waterEditVerticesChanged)

    Q_PROPERTY(float selectedX READ selectedX NOTIFY objectTransformChanged)
    Q_PROPERTY(float selectedY READ selectedY NOTIFY objectTransformChanged)
    Q_PROPERTY(float selectedZ READ selectedZ NOTIFY objectTransformChanged)
    Q_PROPERTY(float selectedRot READ selectedRot NOTIFY objectTransformChanged)
    Q_PROPERTY(float selectedRotX READ selectedRotX NOTIFY objectTransformChanged)
    Q_PROPERTY(float selectedRotY READ selectedRotY NOTIFY objectTransformChanged)
    Q_PROPERTY(float selectedRotZ READ selectedRotZ NOTIFY objectTransformChanged)
    Q_PROPERTY(float selectedScale READ selectedScale NOTIFY objectTransformChanged)

    // ── ReCaver Dev8 Extensions ──────────────────────────────────────────────
    Q_PROPERTY(QString backendName READ backendName CONSTANT)
    Q_PROPERTY(QString engineIdentity READ engineIdentity CONSTANT)
    Q_PROPERTY(bool vulkanActive READ vulkanActive NOTIFY vulkanActiveChanged)
    Q_PROPERTY(int lightingMode READ lightingMode WRITE setLightingMode NOTIFY lightingModeChanged)
    Q_PROPERTY(QString lightingModeName READ lightingModeName NOTIFY lightingModeChanged)
    Q_PROPERTY(bool isSimulating READ isSimulating NOTIFY simulationStateChanged)
    Q_PROPERTY(bool isPlaying READ isPlaying NOTIFY simulationStateChanged)
    Q_PROPERTY(QVariantList meshEditHandles READ meshEditHandles NOTIFY meshEditHandlesChanged)
    Q_PROPERTY(QVariantList selectedObjectComponents READ selectedObjectComponents NOTIFY objectComponentsChanged)
    Q_PROPERTY(QVariantMap engineDiagnostics READ engineDiagnostics NOTIFY diagnosticsChanged)

public:
    enum CameraMode {
        CameraModeGameView = 0,
        CameraMode3DEdit = 1
    };
    Q_ENUM(CameraMode)

    enum class TouchActionType { Begin, Move, End, Cancel };
    struct TouchCommand {
        TouchActionType type;
        int id = 0;
        float x = 0.0f;
        float y = 0.0f;
    };

    enum class SimAction { None, Play, Pause, Stop };
    struct GameControlEvent {
        int button = 0;
        bool pressed = false;
    };

    enum class UndoAction { None, Undo, Redo };
    enum class CameraCommandType { None, Reset, Frame, FocusObject, SetGameView, SetPreset, SetState };
    enum class PlacementKind { Primitive, Template, Model };
    struct Placement {
        PlacementKind kind = PlacementKind::Primitive;
        QString key;
        QString library;
    };

    enum class TerrainAction { None, Begin, Preview, Apply, Discard };

    struct ComponentEdit {
        int objectIndex = -1;
        int componentIndex = -1;
        int propertyId = -1;
        QVariant value;
    };

    struct GroundNodeEdit {
        enum Kind { Set, Insert, Remove } kind = Set;
        int objectIndex = -1;
        int index = -1;
        float x = 0.0f;
        float y = 0.0f;
    };

    struct WaterPropEdit {
        int objectIndex = -1;
        QVariantMap props;
    };

    struct PendingState {
        bool hasSceneLoad = false;
        bool modelPreview = false;
        QString scenePath;
        QString resDir;
        QByteArray document;

        bool hasGizmoMode = false;
        int gizmoMode = 0;
        bool hasSelection = false;
        int selection = -1;
        int lightingMode = -1;

        SimAction simAction = SimAction::None;
        std::vector<GameControlEvent> gameControls;
        UndoAction undoAction = UndoAction::None;

        CameraCommandType cameraCmd = CameraCommandType::None;
        int focusIndex = -1;
        bool targetGameView = false;
        QVector3D camPivot;
        float camYaw = 0.0f;
        float camPitch = 0.0f;
        float camDistance = 380.0f;

        float pixelRatio = 0.0f;
        bool hasVisibility = false;
        int visibilityIndex = -1;
        bool visibilityHidden = false;
        bool hasDelete = false;
        int deleteIndex = -1;
        bool hasDuplicate = false;
        int duplicateIndex = -1;
        QString renameObject;
        std::vector<Placement> placements;

        std::vector<TouchCommand> touches;
        float panX = 0.0f;
        float panY = 0.0f;
        float orbitYaw = 0.0f;
        float orbitPitch = 0.0f;
        float dolly = 0.0f;

        bool beginDrag = false;
        bool endDrag = false;
        float nudgeX = 0.0f;
        float nudgeY = 0.0f;
        float nudgeZ = 0.0f;
        float rotX = 0.0f;
        float rotY = 0.0f;
        float rotZ = 0.0f;
        bool hasSetRotAngle = false;
        int setRotAxis = 0;
        float setRotDeg = 0.0f;
        bool hasTransform = false;
        QVector3D transformPosition;
        QVector3D transformRotation;
        float transformScale = 1.0f;

        TerrainAction terrainAction = TerrainAction::None;
        int terrainGenerator = 2;
        QList<ruby::native_scene::TerrainVertex> terrainVertices;

        bool hasSaveScene = false;
        QString savePath;

        bool requestComponents = false;
        int componentsObjectIndex = -1;
        bool requestDiagnostics = false;
        std::vector<ComponentEdit> componentEdits;
        std::vector<GroundNodeEdit> groundNodeEdits;
        std::vector<WaterPropEdit> waterPropEdits;
        bool hasReloadBytes = false;
        QByteArray reloadBytes;
        int reloadSelectIndex = -1;
    };

    explicit RubyRecaverViewport(QQuickItem* parent = nullptr);
    ~RubyRecaverViewport() override;

    Renderer* createRenderer() const override;
    QSGNode* updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData* data) override;

    // Property getters/setters
    int gizmoMode() const { return m_gizmoMode; }
    void setGizmoMode(int mode);
    int selectedObject() const { return m_selectedObject; }
    int objectCount() const { return m_objectCount; }
    bool canUndo() const { return m_canUndo; }
    bool canRedo() const { return m_canRedo; }
    QObject* objectListModel() { return &m_objectModel; }
    bool isDirty() const { return m_dirty; }
    QString lastError() const { return m_lastError; }
    bool isModel() const { return m_isModel; }
    int meshCount() const { return m_meshCount; }
    int vertexCount() const { return m_vertexCount; }
    int triangleCount() const { return m_triangleCount; }
    QString modelName() const { return m_modelName; }
    int frameCount() const { return m_frameCount; }
    float frame() const { return m_frame; }
    void setFrame(float f);
    float modelRadius() const { return m_modelRadius; }
    bool isSceneLoading() const { return m_isSceneLoading; }
    float loadingProgress() const { return m_loadingProgress; }
    QString loadingStatus() const { return m_loadingStatus; }

    int cameraMode() const { return m_cameraMode; }
    bool isGameView() const { return m_cameraMode == CameraModeGameView; }
    float cameraX() const { return m_cameraTarget.x(); }
    float cameraY() const { return m_cameraTarget.y(); }
    float cameraZ() const { return m_cameraTarget.z(); }
    float cameraPitch() const { return m_cameraPitch; }
    float cameraYaw() const { return m_cameraYaw; }
    float cameraDistance() const { return m_cameraDistance; }
    float navStep() const { return m_navStep; }

    bool meshEditActive() const { return m_meshEditActive; }
    bool canMeshEdit() const { return m_terrainAvailable; }
    int selectedMeshVertex() const { return m_selectedMeshVertex; }
    int meshVertexCount() const { return int(m_terrainVertices.size()); }
    double meshEditZ() const { return m_meshEditZ; }
    void setMeshEditZ(double z);
    QString groundGeneratorStatus() const { return m_groundGeneratorStatus; }

    bool holdToSelect() const { return m_holdToSelect; }
    void setHoldToSelect(bool val);
    bool isSelectedWater() const { return m_isSelectedWater; }
    double selectedWaterDepth() const { return m_selectedWaterDepth; }
    void setSelectedWaterDepth(double depth);
    bool waterEditActive() const { return m_waterEditActive; }
    bool canWaterMeshEdit() const { return m_isSelectedWater; }
    int selectedWaterVertex() const { return m_selectedWaterVertex; }
    int waterVertexCount() const { return int(m_waterEditPoints.size()); }
    double waterEditWidth() const;
    double waterEditHeight() const;
    double waterEditSurfaceY() const;
    double waterEditBedY() const;

    float selectedX() const { return m_selectedPos.x(); }
    float selectedY() const { return m_selectedPos.y(); }
    float selectedZ() const { return m_selectedPos.z(); }
    float selectedRot() const { return m_selectedRot.z(); }
    float selectedRotX() const { return m_selectedRot.x(); }
    float selectedRotY() const { return m_selectedRot.y(); }
    float selectedRotZ() const { return m_selectedRot.z(); }
    float selectedScale() const { return m_selectedScale; }

    // ReCaver extensions
    QString backendName() const { return QStringLiteral("recaver"); }
    QString engineIdentity() const;
    bool vulkanActive() const { return m_vulkanActive; }
    int lightingMode() const { return m_lightingMode; }
    void setLightingMode(int mode);
    QString lightingModeName() const;
    bool isSimulating() const { return m_isSimulating; }
    bool isPlaying() const { return m_isPlaying; }
    QVariantList meshEditHandles() const { return m_meshEditHandles; }
    QVariantList selectedObjectComponents() const { return m_selectedObjectComponents; }
    QVariantMap engineDiagnostics() const { return m_engineDiagnostics; }

    // ── Legacy Q_INVOKABLE Contract (114 methods) ────────────────────────────
    Q_INVOKABLE bool loadScene(const QString& path);
    Q_INVOKABLE void loadSceneAsync(const QString& path);
    Q_INVOKABLE bool loadModel(const QString& path);
    Q_INVOKABLE void resetCamera();
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void selectObject(int idx);
    Q_INVOKABLE void toggleObjectVisibility(int idx);
    Q_INVOKABLE QVariantMap getSelectedObjectData();

    Q_INVOKABLE void panCamera(float dx, float dy);
    Q_INVOKABLE void dollyCamera(float forward, float strafe);
    Q_INVOKABLE QVariantList objectsSnapshot() const;
    Q_INVOKABLE void focusObject(int idx);
    Q_INVOKABLE void addObject();
    Q_INVOKABLE void deleteObject(int idx);
    Q_INVOKABLE void duplicateObject(int idx);
    Q_INVOKABLE bool nudgeSelected(int axis, float steps);

    Q_INVOKABLE void adjustMeshEditZ(double delta);
    Q_INVOKABLE void adjustWaterZ(double delta);
    Q_INVOKABLE void adjustWaterMeshDepth(double delta);
    Q_INVOKABLE void adjustWaterWidth(float delta);
    Q_INVOKABLE void adjustWaterHeight(float delta);
    Q_INVOKABLE void adjustWaterSurface(float delta);
    Q_INVOKABLE void adjustWaterBed(float delta);
    Q_INVOKABLE void setWaterDimensions(float width, float height);

    Q_INVOKABLE bool beginMeshEdit();
    Q_INVOKABLE bool applyMeshEdit();
    Q_INVOKABLE void discardMeshEdit();
    Q_INVOKABLE bool simplifyMeshPolygon(float tolerance = 2.0f);
    Q_INVOKABLE bool hasRubyMeshMeta() const { return m_hasRubyMeshMeta; }
    Q_INVOKABLE bool refreshMeshEditPreview();
    Q_INVOKABLE QVariantList getMeshEditVertices() const;
    Q_INVOKABLE void moveMeshVertex(int index, float worldDx, float worldDy);
    Q_INVOKABLE void insertMeshVertex(int edgeIndex, float worldX, float worldY);
    Q_INVOKABLE void deleteMeshVertex(int index);
    Q_INVOKABLE void selectMeshVertex(int index);
    Q_INVOKABLE void selectNextMeshVertex();
    Q_INVOKABLE void selectPrevMeshVertex();
    Q_INVOKABLE void nudgeSelectedMeshVertex(float dx, float dy);
    Q_INVOKABLE bool setGroundMeshTextures(const QString& topTexture, const QString& groundTexture, float textureScale = -1.0f);

    Q_INVOKABLE bool randomiseGroundRelief(float frontMagnitude, float backMagnitude, int seed = -1);
    Q_INVOKABLE bool groundReliefStaged() const { return !boulderx::kPerNodeReliefUnlocked; }
    Q_INVOKABLE void clearGroundRelief();
    Q_INVOKABLE bool hasGroundRelief() const;
    Q_INVOKABLE bool hasVanillaRelief() const { return hasGroundRelief() && m_reliefSeed == 0; }
    Q_INVOKABLE int groundReliefSeed() const { return int(m_reliefSeed); }
    Q_INVOKABLE float groundReliefFrontMax() const { return m_reliefFrontMax; }
    Q_INVOKABLE float groundReliefBackMax() const { return m_reliefBackMax; }
    Q_INVOKABLE QString getGroundMeshTopTexture() const { return m_groundTopTexture; }
    Q_INVOKABLE QString getGroundMeshFrontTexture() const { return m_groundFrontTexture; }
    Q_INVOKABLE float getGroundMeshTextureScale() const { return m_groundTextureScale; }

    Q_INVOKABLE bool zypherActive() const;
    Q_INVOKABLE bool setZypherLook(const QString& hatStyle, const QString& topStyle,
                                   float frequency, float depth, float minCollisionRadius);
    Q_INVOKABLE QVariantMap getZypherLook() const;

    Q_INVOKABLE void dragSelected(float deltaX, float deltaY, float deltaZ);
    Q_INVOKABLE void finishDrag();

    Q_INVOKABLE void setCameraPreset(const QString& name);
    Q_INVOKABLE void applyTransform(float px, float py, float pz, float rx, float ry, float rz, float sx, float sy, float sz);
    Q_INVOKABLE void setObjectName(const QString& name);
    Q_INVOKABLE void setObjectTemplate(const QString& tmpl);

    Q_INVOKABLE void setCameraMode(int mode);
    Q_INVOKABLE void toggleCameraMode();
    Q_INVOKABLE void setGameView();
    Q_INVOKABLE void set3DEditMode();
    Q_INVOKABLE void setNavStep(float step);
    Q_INVOKABLE void cycleNavStep(int dir);
    Q_INVOKABLE void nudgeSelectedCoord(int axis, float delta);
    Q_INVOKABLE void rotateSelectedX(float angleDeg);
    Q_INVOKABLE void rotateSelectedY(float angleDeg);
    Q_INVOKABLE void rotateSelectedZ(float angleDeg);
    Q_INVOKABLE void rotateSelectedAxis(int axis, float angleDeg);
    Q_INVOKABLE void setSelectedRotationAngle(int axis, float angleDeg);
    Q_INVOKABLE void setSelectedScaleValue(float scale);
    Q_INVOKABLE void snapSelectedToGrid(float gridSize = 1.0f);
    Q_INVOKABLE void resetSelectedRotation();
    Q_INVOKABLE void placeCurrentObject();
    Q_INVOKABLE void deselectObject();
    Q_INVOKABLE void deleteCurrentObject();
    Q_INVOKABLE void frameScene();
    Q_INVOKABLE int pickObjectAt(float x, float y);
    Q_INVOKABLE void frameObject(int idx);
    Q_INVOKABLE QVariantMap getCameraState() const;
    Q_INVOKABLE void setCameraState(const QVariantMap& state);
    Q_INVOKABLE void clearTouchExclusionRects();
    Q_INVOKABLE void addTouchExclusionRect(float x, float y, float width, float height);
    Q_INVOKABLE QVariantList getAvailableLibraries();
    Q_INVOKABLE QVariantList getTemplatesInLibrary(const QString& sclPathOrName);
    Q_INVOKABLE QVariantList getAvailableModels();

    Q_INVOKABLE int importModelObject(const QString& podPathOrStem);
    Q_INVOKABLE int importTemplateObject(const QString& sclPathOrName, const QString& templateName);
    Q_INVOKABLE int importPrimitiveObject(const QString& typeName);

    Q_INVOKABLE QVariantMap getSelectedWaterProperties() const;
    Q_INVOKABLE bool setSelectedWaterProperties(const QVariantMap& props);
    Q_INVOKABLE bool setWaterPreset(const QString& presetName);
    Q_INVOKABLE int createWaterObject(float x = 0.0f, float y = 0.0f, float width = 300.0f, float height = 80.0f, const QString& preset = QStringLiteral("azure"));
    Q_INVOKABLE bool addWaterSheetFront();
    Q_INVOKABLE bool removeWaterSheetFront();
    Q_INVOKABLE bool addWaterSheetBack();
    Q_INVOKABLE bool removeWaterSheetBack();
    Q_INVOKABLE bool setWaterSheets(int sheetsFront, int sheetsBack);
    Q_INVOKABLE bool beginWaterMeshEdit();
    Q_INVOKABLE bool applyWaterMeshEdit();
    Q_INVOKABLE void discardWaterMeshEdit();
    Q_INVOKABLE QVariantList getWaterEditVertices() const;
    Q_INVOKABLE void moveWaterVertex(int index, float worldDx, float worldDy);
    Q_INVOKABLE void insertWaterVertex(int edgeIndex, float worldX = 0, float worldY = 0);
    Q_INVOKABLE void deleteWaterVertex(int index);
    Q_INVOKABLE void selectWaterVertex(int index);
    Q_INVOKABLE void selectNextWaterVertex();
    Q_INVOKABLE void selectPrevWaterVertex();
    Q_INVOKABLE void nudgeSelectedWaterVertex(float dx, float dy);
    Q_INVOKABLE void resetWaterEditToRect();
    Q_INVOKABLE bool liveWaterMeshPreview();
    Q_INVOKABLE bool saveScene();

    // ── New ReCaver Dev8 Q_INVOKABLE Extensions ──────────────────────────────
    Q_INVOKABLE QVariantList getLightingModes() const;
    Q_INVOKABLE void cycleLightingMode();
    Q_INVOKABLE QVariantList getRoleIconCatalog() const;
    Q_INVOKABLE QVariantList getSceneNodes() const;
    Q_INVOKABLE QVariantList getObjectComponents(int objectIndex);
    Q_INVOKABLE bool setObjectComponentProperty(int objectIndex, int componentIndex,
                                                int propertyId, const QVariant& value);
    Q_INVOKABLE QVariantMap getEngineDiagnostics();
    Q_INVOKABLE QVariantList getGroundPolygonNodes(int objectIndex) const;
    Q_INVOKABLE bool setGroundPolygonNode(int objectIndex, int vertexIndex, float x, float y);
    Q_INVOKABLE bool insertGroundPolygonNode(int objectIndex, int edgeIndex, float x, float y);
    Q_INVOKABLE bool removeGroundPolygonNode(int objectIndex, int vertexIndex);
    Q_INVOKABLE bool playSimulation();
    Q_INVOKABLE void pauseSimulation();
    Q_INVOKABLE void stopSimulation();
    Q_INVOKABLE void setGameControl(int button, bool pressed);

    // Render-thread bridge helpers (called by RubyRecaverRenderSession)
    PendingState takePendingState();
    void applyRenderState(int objectCount, int selectedObject,
                          const QVector3D& selPos, const QVector3D& selRot, float selScale,
                          const QVector3D& camPivot, float camYaw, float camPitch, float camDist,
                          bool gameView, bool canUndo, bool canRedo, bool dirty,
                          bool playing, bool simulating,
                          QVector<RecaverObjectItem> items, bool modelChanged,
                          const QVector<QPair<int, bool>>& taps,
                          const QString& errorMsg, const QString& savedPath);
    void publishTerrain(bool available, bool opened, bool applied,
                        const QList<ruby::native_scene::TerrainVertex>& vertices,
                        const QString& status);
    void publishMeshHandles(const QVariantList& handles);
    void publishSceneNodes(const QVariantList& nodes);
    void publishComponents(int objectIndex, const QVariantList& components);
    void publishDiagnostics(const QVariantMap& diagnostics);
    void publishWaterState(bool isWater, const QVariantMap& props);
    void finishSceneLoad(const QString& path, const QString& errorMsg,
                         int meshes, int vertices, int triangles);

signals:
    // ── Legacy RubyQuickViewport Signals (30 signals) ────────────────────────
    void cameraModeChanged();
    void cameraChanged();
    void navStepChanged();
    void gizmoModeChanged();
    void holdToSelectChanged();
    void selectedObjectChanged();
    void selectedWaterChanged();
    void selectedWaterPropertiesChanged();
    void objectTapped(int index, bool doubleTap);
    void sceneLoaded();
    void modelLoaded();
    void undoStateChanged();
    void objectListChanged();
    void objectTransformChanged();
    void dirtyChanged();
    void lastErrorChanged();
    void sceneSaved(const QString& path);
    void frameChanged();
    void meshEditActiveChanged();
    void meshEditVerticesChanged();
    void meshEditZChanged();
    void selectedMeshVertexChanged();
    void waterEditActiveChanged();
    void waterEditVerticesChanged();
    void selectedWaterVertexChanged();
    void groundGeneratorStatusChanged();
    void groundReliefChanged();
    void isSceneLoadingChanged();
    void loadingProgressChanged();
    void loadingStatusChanged();

    // ── ReCaver Dev8 Signals ─────────────────────────────────────────────────
    void vulkanActiveChanged();
    void lightingModeChanged();
    void simulationStateChanged();
    void meshEditHandlesChanged();
    void objectComponentsChanged(int index);
    void diagnosticsChanged();
    void objectPlaced(const QString& name);

protected:
    void touchEvent(QTouchEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    bool isPointInExclusion(float x, float y) const;
    int currentTerrainGenerator() const;
    void enqueue(const std::function<void(PendingState&)>& fn);
    QString resolveResourcesDir(const QString& filePath) const;

    mutable QMutex m_pendingMutex;
    PendingState m_pending;
    std::shared_ptr<RubyRecaverRenderSession> m_vulkanSession;

    RubyRecaverObjectListModel m_objectModel;

    int m_gizmoMode = 0;
    int m_selectedObject = -1;
    int m_objectCount = 0;
    bool m_canUndo = false;
    bool m_canRedo = false;
    bool m_dirty = false;
    bool m_vulkanActive = false;
    bool m_isSimulating = false;
    bool m_isPlaying = false;
    int m_lightingMode = 2; // Studio Lighting default (matches Ruby GX)

    QString m_filePath;
    QString m_resourcesDir;
    QString m_lastError;

    bool m_isModel = false;
    int m_meshCount = 0;
    int m_vertexCount = 0;
    int m_triangleCount = 0;
    QString m_modelName;
    int m_frameCount = 1;
    float m_frame = 0.0f;
    float m_modelRadius = 100.0f;

    bool m_isSceneLoading = false;
    float m_loadingProgress = 0.0f;
    QString m_loadingStatus;

    int m_cameraMode = CameraMode3DEdit;
    QVector3D m_cameraTarget{0.0f, 0.0f, 0.0f};
    float m_cameraYaw = 20.0f;
    float m_cameraPitch = -15.0f;
    float m_cameraDistance = 380.0f;
    float m_navStep = 25.0f;

    QVector3D m_selectedPos{0.0f, 0.0f, 0.0f};
    QVector3D m_selectedRot{0.0f, 0.0f, 0.0f};
    float m_selectedScale = 1.0f;

    bool m_holdToSelect = false;
    std::vector<QRectF> m_touchExclusionRects;
    bool m_mouseDragging = false;
    bool m_mouseStartedInExclusion = false;

    bool m_terrainAvailable = false;
    bool m_meshEditActive = false;
    bool m_hasRubyMeshMeta = false;
    int m_selectedMeshVertex = -1;
    double m_meshEditZ = 0.0;
    uint32_t m_reliefSeed = 0;
    float m_reliefFrontMax = 45.0f;
    float m_reliefBackMax = 45.0f;
    QString m_groundGeneratorStatus;
    QString m_groundTopTexture;
    QString m_groundFrontTexture;
    float m_groundTextureScale = 250.0f;
    QList<ruby::native_scene::TerrainVertex> m_terrainVertices;
    QVariantList m_meshEditHandles;

    bool m_isSelectedWater = false;
    double m_selectedWaterDepth = 100.0;
    QVariantMap m_selectedWaterProps;
    bool m_waterEditActive = false;
    int m_selectedWaterVertex = -1;
    QList<QPointF> m_waterEditPoints;

    QVariantList m_sceneNodesCache;
    QVariantList m_selectedObjectComponents;
    QVariantMap m_engineDiagnostics;
};

} // namespace ruby::android
