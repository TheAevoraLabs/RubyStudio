#pragma once

// ============================================================================
// ruby_quick_viewport.h — ReCaver viewport for Qt Quick
//
// Forwards QML touch, camera, selection, transform, undo/redo, simulation,
// and scene lifecycle to Caver::Editor::EditorSession and
// Caver::Editor::EditorViewportTouch.
//
// Attribution: Quantum Creeper / Aevora Labs
// ============================================================================

#if defined(CAVER_MOBILE_EDITOR) && defined(CAVER_DESKTOP_EXPERIMENTAL)
#error "CAVER_MOBILE_EDITOR (GLES 1.1) and CAVER_DESKTOP_EXPERIMENTAL (GL 3.3) are mutually exclusive"
#endif

#include "ruby/editor/native_scene_tools.h"

#include <QAbstractListModel>
#include <QPointF>
#include <QQuickFramebufferObject>
#include <QRectF>
#include <QSet>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>
#include <QVector3D>

#include <memory>
#include <mutex>
#include <vector>

namespace Caver {
namespace Editor {
class EditorSession;
class EditorViewportTouch;
} // namespace Editor
} // namespace Caver

namespace ruby::android {

class RubyTouchRenderSession;

struct SceneObjectItem {
    QString name;
    QString templateName;
    bool hidden = false;
};

/// A completed tap reported by the engine, forwarded to QML so the studio can
/// show selection feedback and frame an object on a double tap.
struct TapEvent {
    int index = -1;
    bool doubleTap = false;
};

class RubyObjectListModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        TemplateRole,
        HiddenRole,
        IndexRole
    };

    explicit RubyObjectListModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setObjects(QVector<SceneObjectItem> items);
    void toggleHidden(int idx);
    QVariantList snapshot() const;

private:
    QVector<SceneObjectItem> m_objects;
};

class RubyQuickViewport : public QQuickFramebufferObject {
    Q_OBJECT

    Q_PROPERTY(bool supportsLightingModes READ supportsLightingModes CONSTANT)
    Q_PROPERTY(int lightingMode READ lightingMode WRITE setLightingMode NOTIFY lightingModeChanged)
    Q_PROPERTY(int gizmoMode READ gizmoMode WRITE setGizmoMode NOTIFY gizmoModeChanged)
    Q_PROPERTY(int selectedObject READ selectedObject WRITE selectObject NOTIFY selectedObjectChanged)
    Q_PROPERTY(int objectCount READ objectCount NOTIFY objectCountChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY undoStateChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY undoStateChanged)
    Q_PROPERTY(QObject* objectListModel READ objectListModel CONSTANT)
    Q_PROPERTY(bool dirty READ isDirty NOTIFY dirtyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(bool holdToSelect READ holdToSelect WRITE setHoldToSelect NOTIFY holdToSelectChanged)

    // In-viewport simulation playback (mirrors desktop RecaverViewport)
    Q_PROPERTY(bool isPlaying READ isPlaying NOTIFY simulationStateChanged)
    Q_PROPERTY(bool isSimulating READ isSimulating NOTIFY simulationStateChanged)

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

    // Camera & navigation properties
    Q_PROPERTY(float cameraX READ cameraX NOTIFY cameraChanged)
    Q_PROPERTY(float cameraY READ cameraY NOTIFY cameraChanged)
    Q_PROPERTY(float cameraYaw READ cameraYaw NOTIFY cameraChanged)
    Q_PROPERTY(bool isGameView READ isGameView NOTIFY cameraChanged)
    Q_PROPERTY(float navStep READ navStep NOTIFY navStepChanged)

    // Selected object transform properties
    Q_PROPERTY(float selectedX READ selectedX NOTIFY selectedTransformChanged)
    Q_PROPERTY(float selectedY READ selectedY NOTIFY selectedTransformChanged)
    Q_PROPERTY(float selectedZ READ selectedZ NOTIFY selectedTransformChanged)
    Q_PROPERTY(float selectedRot READ selectedRot NOTIFY selectedTransformChanged)
    Q_PROPERTY(float selectedRotX READ selectedRotX NOTIFY selectedTransformChanged)
    Q_PROPERTY(float selectedRotY READ selectedRotY NOTIFY selectedTransformChanged)
    Q_PROPERTY(float selectedRotZ READ selectedRotZ NOTIFY selectedTransformChanged)
    Q_PROPERTY(float selectedScale READ selectedScale NOTIFY selectedTransformChanged)

    // Ground/Water mesh edit state properties (QML contract)
    Q_PROPERTY(bool meshEditActive READ meshEditActive NOTIFY meshEditActiveChanged)
    Q_PROPERTY(bool canMeshEdit READ canMeshEdit NOTIFY meshEditVerticesChanged)
    Q_PROPERTY(QVariantList meshHandles READ meshHandles NOTIFY meshHandlesChanged)
    Q_PROPERTY(int meshVertexCount READ meshVertexCount NOTIFY meshEditVerticesChanged)
    Q_PROPERTY(int selectedMeshVertex READ selectedMeshVertex NOTIFY meshEditVerticesChanged)
    Q_PROPERTY(float meshEditZ READ meshEditZ NOTIFY meshEditVerticesChanged)
    Q_PROPERTY(QString groundGeneratorStatus READ groundGeneratorStatus NOTIFY meshEditVerticesChanged)

    Q_PROPERTY(bool waterEditActive READ waterEditActive NOTIFY waterEditActiveChanged)
    Q_PROPERTY(bool canWaterMeshEdit READ canWaterMeshEdit NOTIFY selectedObjectChanged)
    Q_PROPERTY(bool isSelectedWater READ isSelectedWater NOTIFY selectedObjectChanged)
    Q_PROPERTY(int waterVertexCount READ waterVertexCount NOTIFY waterEditVerticesChanged)
    Q_PROPERTY(int selectedWaterVertex READ selectedWaterVertex NOTIFY waterEditVerticesChanged)
    Q_PROPERTY(float waterEditWidth READ waterEditWidth NOTIFY waterEditVerticesChanged)
    Q_PROPERTY(float waterEditHeight READ waterEditHeight NOTIFY waterEditVerticesChanged)
    Q_PROPERTY(float selectedWaterDepth READ selectedWaterDepth NOTIFY selectedTransformChanged)

public:
    enum class TouchActionType { Begin, Move, End, Cancel };
    struct PendingTouch {
        TouchActionType type;
        int id;
        float x;
        float y;
    };

    struct GameControl {
        int button;
        bool pressed;
    };

    enum class SimAction { None, Play, Pause, Stop };
    enum class UndoAction { None, Undo, Redo };
    enum class CameraCommandType { None, Reset, Frame, FocusObject, SetGameView, SetPreset, SetState };

    enum class PlacementKind { Model, Template, Primitive };
    struct Placement {
        PlacementKind kind;
        QString key;
        QString library;
    };

    enum class TerrainAction { None, Begin, Preview, Apply, Discard };

    struct PendingState {
        int lightingMode = -1;
        TerrainAction terrainAction = TerrainAction::None;
        QList<native_scene::TerrainVertex> terrainVertices;
        int terrainGenerator = 2;
        QString renameObject;
        bool hasTransform = false;
        QVector3D transformPosition;
        QVector3D transformRotation;
        float transformScale = 1.f;
        std::vector<Placement> placements;
        std::vector<PendingTouch> touches;
        std::vector<GameControl> gameControls;
        float panX = 0.0f;
        float panY = 0.0f;
        float dolly = 0.0f;
        float orbitYaw = 0.0f;
        float orbitPitch = 0.0f;
        float nudgeX = 0.0f;
        float nudgeY = 0.0f;
        float nudgeZ = 0.0f;
        float rotX = 0.0f;
        float rotY = 0.0f;
        float rotZ = 0.0f;
        bool hasSetRotAngle = false;
        int setRotAxis = 2;
        float setRotDeg = 0.0f;
        bool beginDrag = false;
        bool endDrag = false;

        bool hasVisibility = false;
        int visibilityIndex = -1;
        bool visibilityHidden = false;

        bool hasDelete = false;
        int deleteIndex = -1;
        bool hasDuplicate = false;
        int duplicateIndex = -1;

        float pixelRatio = 0.0f;

        bool hasSceneLoad = false;
        bool modelPreview = false;
        QByteArray document;
        QString scenePath;
        QString resDir;

        bool hasSaveScene = false;
        QString savePath;

        bool hasSelection = false;
        int selection = -1;

        bool hasGizmoMode = false;
        int gizmoMode = 0;

        SimAction simAction = SimAction::None;
        UndoAction undoAction = UndoAction::None;

        CameraCommandType cameraCmd = CameraCommandType::None;
        int focusIndex = -1;
        bool targetGameView = false;
        QVector3D camPivot{0.0f, 0.0f, 0.0f};
        float camYaw = 20.0f;
        float camPitch = -15.0f;
        float camDistance = 380.0f;
    };

    explicit RubyQuickViewport(QQuickItem* parent = nullptr);
    ~RubyQuickViewport() override;

    static RubyQuickViewport* activeInstance();
    QString filePath() const { return m_filePath; }

    Renderer* createRenderer() const override;

    bool supportsLightingModes() const;
    int lightingMode() const { return m_lightingMode; }
    void setLightingMode(int mode);
    int gizmoMode() const { return m_gizmoMode; }
    void setGizmoMode(int mode);

    int selectedObject() const { return m_selectedObject; }
    int objectCount() const { return m_objectCount; }
    bool canUndo() const { return m_canUndo; }
    bool canRedo() const { return m_canRedo; }
    QObject* objectListModel() { return &m_objectModel; }
    bool isDirty() const { return m_dirty; }
    QString lastError() const { return m_lastError; }
    bool holdToSelect() const { return m_holdToSelect; }
    void setHoldToSelect(bool hold);

    bool isPlaying() const { return m_isPlaying; }
    bool isSimulating() const { return m_isSimulating; }

    bool isModel() const { return m_hasModel; }
    int meshCount() const { return m_meshCount; }
    int vertexCount() const { return m_vertexCount; }
    int triangleCount() const { return m_triangleCount; }
    QString modelName() const { return m_modelName; }
    int frameCount() const { return 0; }
    float frame() const { return m_frame; }
    void setFrame(float f);
    float modelRadius() const { return 1.0f; }

    bool isSceneLoading() const { return m_isSceneLoading; }
    float loadingProgress() const { return m_loadingProgress; }
    QString loadingStatus() const { return m_loadingStatus; }

    float cameraX() const { return m_cameraPos.x(); }
    float cameraY() const { return m_cameraPos.y(); }
    float cameraYaw() const { return m_cameraYaw; }
    bool isGameView() const { return m_isGameView; }
    float navStep() const { return m_navStep; }

    float selectedX() const { return m_selectedPos.x(); }
    float selectedY() const { return m_selectedPos.y(); }
    float selectedZ() const { return m_selectedPos.z(); }
    float selectedRot() const { return m_selectedRot.z(); }
    float selectedRotX() const { return m_selectedRot.x(); }
    float selectedRotY() const { return m_selectedRot.y(); }
    float selectedRotZ() const { return m_selectedRot.z(); }
    float selectedScale() const { return m_selectedScale; }

    bool meshEditActive() const { return m_meshEditActive; }
    bool canMeshEdit() const { return m_canMeshEdit; }
    QVariantList meshHandles() const { return m_meshHandles; }
    int meshVertexCount() const { return m_terrainVertices.size(); }
    int selectedMeshVertex() const { return m_terrainVertex; }
    float meshEditZ() const;
    Q_INVOKABLE bool hasGroundRelief() const;
    Q_INVOKABLE bool groundReliefStaged() const { return hasGroundRelief(); }
    Q_INVOKABLE int groundReliefSeed() const { return m_terrainSeed; }
    QString groundGeneratorStatus() const { return m_terrainStatus; }

    bool waterEditActive() const { return m_waterEditActive; }
    bool canWaterMeshEdit() const { return false; }
    bool isSelectedWater() const { return false; }
    int waterVertexCount() const { return 0; }
    int selectedWaterVertex() const { return -1; }
    float waterEditWidth() const { return 0.0f; }
    float waterEditHeight() const { return 0.0f; }
    float selectedWaterDepth() const { return 0.0f; }

    // Scene / model lifecycle
    Q_INVOKABLE bool loadScene(const QString& path);
    Q_INVOKABLE void loadSceneAsync(const QString& path);
    Q_INVOKABLE bool loadModel(const QString& path);
    Q_INVOKABLE bool saveScene();

    // In-viewport simulation playback (mirrors desktop RecaverViewport)
    Q_INVOKABLE bool play();
    Q_INVOKABLE void pause();
    Q_INVOKABLE bool stop();
    Q_INVOKABLE void togglePlay();
    Q_INVOKABLE void setGameControl(int button, bool pressed);

    // Selection & object manipulation
    Q_INVOKABLE void selectObject(int index);
    Q_INVOKABLE void deselectObject();
    Q_INVOKABLE void focusObject(int index);
    Q_INVOKABLE void deleteObject(int index);
    Q_INVOKABLE void deleteCurrentObject();
    Q_INVOKABLE void duplicateObject(int index);
    Q_INVOKABLE void toggleObjectVisibility(int index);
    Q_INVOKABLE QVariantMap getSelectedObjectData() const;
    Q_INVOKABLE void setObjectName(const QString& name);
    Q_INVOKABLE void applyTransform(float x, float y, float z, float rx, float ry, float rz, float scale);
    Q_INVOKABLE QVariantList objectsSnapshot() const { return m_objectModel.snapshot(); }
    void publishTerrain(bool available, bool opened, bool applied,
                        QList<native_scene::TerrainVertex> vertices, const QString& status);

    // Transform & gizmo actions (forwarded to EditorViewportTouch)
    Q_INVOKABLE void nudgeSelectedCoord(int axis, float delta);
    Q_INVOKABLE void dragSelected(float dx, float dy, float dz);
    Q_INVOKABLE void finishDrag();
    Q_INVOKABLE void rotateSelectedZ(float deltaDeg);
    Q_INVOKABLE void rotateSelectedAxis(int axis, float deltaDeg);
    Q_INVOKABLE void setSelectedRotationAngle(int axis, float deg);

    // Camera controls (forwarded to EditorViewportTouch)
    Q_INVOKABLE void panCamera(float dx, float dy);
    Q_INVOKABLE void dollyCamera(float forward, float strafe = 0.0f);
    Q_INVOKABLE void resetCamera();
    Q_INVOKABLE void frameScene();
    Q_INVOKABLE void toggleCameraMode();
    Q_INVOKABLE void setCameraPreset(const QString& preset);
    Q_INVOKABLE QVariantMap getCameraState() const;
    Q_INVOKABLE void setCameraState(const QVariantMap& state);
    Q_INVOKABLE void cycleNavStep(int dir = 1);

    // Object placement & undo/redo
    Q_INVOKABLE QVariantList getAvailableModels() const;
    Q_INVOKABLE QVariantList getAvailableLibraries() const;
    Q_INVOKABLE QVariantList getTemplatesInLibrary(const QString& library) const;
    Q_INVOKABLE bool importModelObject(const QString& fileName);
    Q_INVOKABLE bool importTemplateObject(const QString& library, const QString& name);
    Q_INVOKABLE bool importPrimitiveObject(const QString& kind);
    Q_INVOKABLE bool placeCurrentObject(const QString& templatePath = QString());
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();

    // Touch exclusion & HUD helpers
    Q_INVOKABLE void addTouchExclusionRect(float x, float y, float w, float h);
    Q_INVOKABLE void clearTouchExclusionRects();
    Q_INVOKABLE void updateExclusionRects();
    Q_INVOKABLE void updateExclusionRects(const QVariantList& rects);

    // Ground/Water mesh edit stubs (QML contract)
    Q_INVOKABLE void beginMeshEdit();
    Q_INVOKABLE void applyMeshEdit();
    Q_INVOKABLE void discardMeshEdit();
    Q_INVOKABLE void adjustMeshEditZ(float delta);
    Q_INVOKABLE void insertMeshVertex(int index = -1, float x = 0.0f, float y = 0.0f);
    Q_INVOKABLE void deleteMeshVertex(int index = -1);
    Q_INVOKABLE void selectMeshVertex(int index);
    Q_INVOKABLE void selectNextMeshVertex();
    Q_INVOKABLE void selectPrevMeshVertex();
    Q_INVOKABLE void refreshMeshEditPreview();
    Q_INVOKABLE void clearGroundRelief();
    Q_INVOKABLE void randomiseGroundRelief(int seed = -1, float amp = -1.0f, float freq = -1.0f);

    Q_INVOKABLE void beginWaterMeshEdit();
    Q_INVOKABLE void applyWaterMeshEdit();
    Q_INVOKABLE void discardWaterMeshEdit();
    Q_INVOKABLE void adjustWaterWidth(float delta);
    Q_INVOKABLE void adjustWaterHeight(float delta);
    Q_INVOKABLE void adjustWaterZ(float delta);
    Q_INVOKABLE void addWaterSheetBack();
    Q_INVOKABLE void removeWaterSheetBack();
    Q_INVOKABLE void resetWaterEditToRect();
    Q_INVOKABLE void selectNextWaterVertex();
    Q_INVOKABLE void selectPrevWaterVertex();

    // Shader/look preset bridge (QML MeshStyleBar contract)
    Q_INVOKABLE bool zypherActive() const { return false; }
    Q_INVOKABLE QVariantMap getZypherLook() const { return {}; }
    Q_INVOKABLE void setZypherLook(const QString&, const QString&, float, float, float) {}

    // Render-thread synchronization helpers (called by Renderer::synchronize)
    PendingState takePendingState();
    void publishMeshHandles(QVariantList handles);
    void finishSceneLoad(const QString& path, const QString& error, int meshes, int vertices, int triangles);
    void applyRenderState(int objectCount, int selection,
                          const QVector3D& selPos, const QVector3D& selRot, float selScale,
                          const QVector3D& camPos, float camYaw, float camPitch,
                          float camDistance, bool isGameView,
                          bool canUndo, bool canRedo, bool dirty,
                          bool isPlaying, bool isSimulating,
                          QVector<SceneObjectItem> items, bool modelChanged,
                          const QVector<TapEvent>& taps = {},
                          const QString& errorMsg = QString(),
                          const QString& savedPath = QString());

signals:
    void lightingModeChanged();
    void gizmoModeChanged();
    void selectedObjectChanged();
    void objectTapped(int index, bool doubleTap);
    void sceneLoaded();
    void objectCountChanged();
    void objectListChanged();
    void sceneSaved(const QString& path);
    void modelLoaded();
    void objectPlaced(const QString& name);
    void undoStateChanged();
    void dirtyChanged();
    void lastErrorChanged();
    void holdToSelectChanged();
    void simulationStateChanged();
    void frameChanged();
    void isSceneLoadingChanged();
    void loadingProgressChanged();
    void loadingStatusChanged();
    void cameraChanged();
    void navStepChanged();
    void selectedTransformChanged();
    void meshEditActiveChanged();
    void meshHandlesChanged();
    void meshEditVerticesChanged();
    void waterEditActiveChanged();
    void waterEditVerticesChanged();

protected:
#ifdef CAVER_VULKAN
    QSGNode* updatePaintNode(QSGNode*, UpdatePaintNodeData*) override;
#endif
    void touchEvent(QTouchEvent* event) override;
    void touchUngrabEvent() override;
    void mouseUngrabEvent() override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    bool isPointExcluded(const QPointF& pt) const;

    static RubyQuickViewport* s_activeInstance;

    mutable std::mutex m_mutex;
    PendingState m_pending;
#ifdef CAVER_VULKAN
    std::shared_ptr<RubyTouchRenderSession> m_vulkanSession;
#endif
    QSet<int> m_activeTouchIds;

    bool queuePlacement(Placement placement);
    void queueTerrain(TerrainAction action);
    QString m_filePath;
    QString m_resourcesDirectory;
    QString m_lastError;
    QString m_modelName;
    QString m_loadingStatus;
    int m_lightingMode = 0;
    int m_gizmoMode = 0;
    int m_selectedObject = -1;
    int m_objectCount = 0;
    bool m_canUndo = false;
    bool m_canRedo = false;
    bool m_dirty = false;
    bool m_holdToSelect = false;
    bool m_isPlaying = false;
    bool m_isSimulating = false;
    bool startDocumentLoad(const QString& path, bool model);
    quint64 m_loadSerial = 0;
    int m_meshCount = 0;
    int m_vertexCount = 0;
    int m_triangleCount = 0;
    bool m_hasModel = false;
    bool m_isSceneLoading = false;
    float m_loadingProgress = 0.0f;
    float m_frame = 0.0f;

    QVector3D m_cameraPos{0.0f, 0.0f, 0.0f};
    float m_cameraYaw = 20.0f;
    float m_cameraPitch = -15.0f;
    float m_cameraDistance = 380.0f;
    bool m_isGameView = false;
    float m_navStep = 1.0f;

    QVector3D m_selectedPos{0.0f, 0.0f, 0.0f};
    QVector3D m_selectedRot{0.0f, 0.0f, 0.0f};
    float m_selectedScale = 1.0f;

    bool m_meshEditActive = false;
    bool m_canMeshEdit = false;
    int m_terrainVertex = -1;
    int m_terrainSeed = 0;
    QString m_terrainStatus;
    QVariantList m_meshHandles;
    QList<native_scene::TerrainVertex> m_terrainVertices;
    bool m_waterEditActive = false;
    bool m_mouseDragging = false;
    bool m_inDragEdit = false;

    QVector<QRectF> m_exclusionRects;
    RubyObjectListModel m_objectModel;
};

} // namespace ruby::android
