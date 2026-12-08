#pragma once

#include "recaver_runtime_snapshot.h"
#include "caver/editor/ViewportLighting.h"

#include <QByteArray>
#include <QList>
#include <QOpenGLWidget>
#include <QString>
#include <QVector3D>

#include <memory>
#include "ruby/editor/native_object_inspection.h"
#include "studio/world_mesh_viewport_tool.h"

namespace Caver {
class WorldMeshAsset;
namespace Editor {
class EditorSession;
struct ViewportShapeEdit;
}
}

class RecaverViewport final : public QOpenGLWidget {
    Q_OBJECT

public:
    explicit RecaverViewport(QWidget* parent = nullptr);
    ~RecaverViewport() override;

    bool openScene(const QString& scenePath, const QString& resourcesDirectory,
                   const QByteArray& encodedScene = {});
    bool openSceneBytes(const QString& scenePath, const QString& resourcesDirectory,
                        const QByteArray& encodedScene);
    bool saveScene(const QString& scenePath);
    bool refreshSceneAssets();
    QByteArray sceneBytes() const;
    QVector3D placementPoint(std::optional<QPointF> cursor = {}) const;
    QByteArray copySelection() const;
    bool pasteSelection(const QByteArray& clipboard, bool duplicate = false);
    bool selectionCanBeRemoved() const;
    bool removeSelection();
    bool hasPlacementDraft() const;
    bool appendObject(const QByteArray& object, const QString& name, const QVector3D& position,
                      bool requireModel = false);
    bool hasTemplate(const QString& name) const;
    QByteArray templateDefinition(const QString& name) const;
    bool appendGLB(const QString& resourceKey, const QString& name, const QVector3D& position);
    bool addModelCollision(int index);
    int sceneType() const;
    bool setSceneType(int sceneType);
    bool modelRotation(int index, float& x, float& y) const;
    bool setModelRotation(int index, float x, float y);
    void beginMeshEdit();
    bool isEditingMesh() const;
    QStringList meshRecipe() const;
    QStringList meshDiagnostics() const;
    void setTerrainOverlays(bool materials, bool collision);
    int meshToolMode() const;
    void setMeshToolMode(int mode);
    int meshGenerator() const;
    void setMeshGenerator(int generator);
    float meshSnap() const;
    void setMeshSnap(float snap);
    int meshVertexCount() const;
    int selectedMeshVertex() const;
    void selectMeshVertex(int index);
    bool meshVertexCoords(int index, float& x, float& y, float& frontZ, float& backZ) const;
    bool setMeshVertexCoords(int index, float x, float y, float frontZ, float backZ);
    bool canMeshUndo() const;
    bool canMeshRedo() const;
    void undoMeshEdit();
    void redoMeshEdit();
    void applyMeshEdit();
    void cancelMeshEdit();

    bool hasScene() const;
    QString errorString() const;
    bool play();
    void pause();
    bool stop();
    bool isPlaying() const;
    bool isSimulating() const;
    bool evaluateSimulationLua(const QString& source, QString& output);
    ruby::RuntimeSnapshot runtimeSnapshot(const QString& target = {}) const;
    Caver::Editor::ViewportLighting viewportLighting() const;
    void setViewportLighting(Caver::Editor::ViewportLighting mode);
    QString viewportLightingName() const;
    void setMeshLodPreview(bool enabled);

    int objectCount() const;
    QString objectName(int index) const;
    bool setObjectIdentity(int index, const QString* name, const bool* hidden);
    QString objectComponentSearchText(int index) const;
    QStringList objectGroupNames(int index) const;
    std::optional<ruby::InspectedSceneObject> inspectObject(int index) const;
    QStringList componentClasses() const;
    bool appendComponents(const QList<int>& indices, const QList<QByteArray>& components, QString& error);
    void openLuaHookEditor(int index, QWidget* parent, std::optional<int> componentId = std::nullopt,
                           const std::vector<int>& preferredPath = {});
    bool editComponent(int index, const ruby::InspectedComponent& component,
                       const QByteArray& replacement, QString& error);
    bool changeTemplateLink(int index, bool unlink, QString& error);
    bool createSceneTemplate(int index, const QString& name, QString& error);
    QByteArray sceneTemplateSource(int index) const;
    bool editSceneTemplate(int index, const QByteArray& expected,
                           const QByteArray& replacement, QString& error);
    bool objectTransform(int index, QVector3D* position, QVector3D* rotationDegrees,
                         float* scale) const;
    bool setObjectTransform(int index, const QVector3D& position, float scale);
    bool setObjectRotation(int index, const QVector3D& rotationDegrees);
    QString selectedObject() const;
    int selectedObjectIndex() const;
    QList<int> selectedObjectIndices() const;
    void selectObjects(const QList<int>& indices, int primary);
    void selectObject(int index);
    void showObjectsUnderCursor(const QPoint& globalPosition);
    void frameScene();
    void showPreviewControls(const QPoint& globalPosition);
    bool previewGameCamera() const;
    bool isControllingPreviewHero() const;
    bool hasPreviewHero() const;
    void togglePreviewHeroControl();
    void exitPreviewGameCamera();
    bool undo();
    bool redo();

    Caver::Editor::EditorSession* editorSession() const;
    ruby::WorldMeshViewportTool* worldMeshTool() const;
    void setWorldMeshToolMode(ruby::WorldMeshToolMode mode);
    ruby::WorldMeshToolMode worldMeshToolMode() const;
    void setCollisionOverlayVisible(bool visible);
    bool collisionOverlayVisible() const;
    bool commitWorldMeshEdit(bool embedGeometry = false);

    void setGizmoOp(int op);
    int gizmoOp() const;
    void setGizmoLocal(bool local);
    bool isGizmoLocal() const;
    void setPivotCenter(bool center);
    bool isPivotCenter() const;
    void setRotationAxisMask(int mask);
    int rotationAxisMask() const;
    void setSnapTranslate(bool enabled, float gridStep);
    bool snapTranslate() const;
    float snapGridStep() const;
    void setSnapRotation(bool enabled, float degrees);
    bool snapRotation() const;
    float snapDegrees() const;
    void setShowGrid(bool show);
    bool showGrid() const;
    void setShowMarkers(bool show);
    bool showMarkers() const;
    void setShowBounds(bool show);
    bool showBounds() const;
    void setShowSceneBounds(bool show);
    bool showSceneBounds() const;
    void setShowObjectFocusAreas(bool show);
    bool showObjectFocusAreas() const;
    bool supportsCollisionOverlay() const;
    bool showCollisionShapes() const;
    void setShowCollisionShapes(bool enabled);
    void setShowViewCube(bool show);
    bool showViewCube() const;
    bool canEditMesh() const;
    bool appendWorldMeshObject(const QString& templateName,
                               const boost::shared_ptr<Caver::WorldMeshAsset>& asset,
                               const QString& name, bool linked,
                               std::optional<QVector3D> placement = {});

signals:
    void selectionChanged(const QString& name);
    void objectSelectionChanged(int index);
    void objectSelectionSetChanged(const QList<int>& indices, int primary);
    void objectTransformChanged(int index);
    void sceneModified();
    void stateChanged();
    void meshEditChanged();
    void viewportLightingChanged();
    void errorOccurred(const QString& message);
    void templateDropped(const QString& name, const QVector3D& position);
    void modelDropped(const QString& path, const QVector3D& position);
    void objectModelEditRequested(int row, const QPoint& globalPosition);
    void objectMenuRequested(int index, const QPoint& globalPosition);

protected:
    void changeEvent(QEvent* event) override;
    void initializeGL() override;
    void drawTerrainOverlays();
    void paintGL() override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragMoveEvent(QDragMoveEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private:
    void commitShapeEdit(const Caver::Editor::ViewportShapeEdit& edit);
    bool openSceneImpl(const QString& scenePath, const QString& resourcesDirectory,
                       const QByteArray* encodedScene);
    bool fail(const QString& message);
    void cleanupGL(bool recreate);
    void applyStudioTheme();
    void resetInput();
    void saveCameraBookmark() const;
    void updatePreviewHeroInput();
    bool spawnCameraAt(const QPointF& position) const;
    void clearPendingPicks();
    bool replayTransform(bool redo);
    bool applySceneEdit(const QByteArray& bytes, int select, bool requireModel = false,
                        bool requireModelCollision = false);
    QByteArray sourceTemplateDefinition(int index, const QByteArray& scene) const;
    void reportSelection();
    void reportTransformEdit(int index);

    struct State;
    std::unique_ptr<State> state_;
};
