#pragma once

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
    bool modelRotation(int index, float& x, float& y) const;
    bool setModelRotation(int index, float x, float y);
    void beginMeshEdit();

    bool hasScene() const;
    QString errorString() const;
    bool play();
    void pause();
    bool stop();
    bool isPlaying() const;
    bool isSimulating() const;
    bool gameLighting() const;
    void setGameLighting(bool enabled);

    int objectCount() const;
    QString objectName(int index) const;
    std::optional<ruby::InspectedSceneObject> inspectObject(int index) const;
    bool objectTransform(int index, QVector3D* position, QVector3D* rotationDegrees,
                         float* scale) const;
    bool setObjectTransform(int index, const QVector3D& position, float scale);
    bool setObjectRotation(int index, const QVector3D& rotationDegrees);
    QString selectedObject() const;
    int selectedObjectIndex() const;
    QList<int> selectedObjectIndices() const;
    void selectObjects(const QList<int>& indices, int primary);
    void selectObject(int index);
    void frameScene();
    bool undo();
    bool redo();

    Caver::Editor::EditorSession* editorSession() const;
    ruby::WorldMeshViewportTool* worldMeshTool() const;
    void setWorldMeshToolMode(ruby::WorldMeshToolMode mode);
    ruby::WorldMeshToolMode worldMeshToolMode() const;
    void setCollisionOverlayVisible(bool visible);
    bool collisionOverlayVisible() const;
    void notifySceneMutated();
    bool appendWorldMeshObject(const QString& templateName,
                               const boost::shared_ptr<Caver::WorldMeshAsset>& asset,
                               const QString& name, bool linked);

signals:
    void selectionChanged(const QString& name);
    void objectSelectionChanged(int index);
    void objectSelectionSetChanged(const QList<int>& indices, int primary);
    void objectTransformChanged(int index);
    void sceneModified();
    void stateChanged();
    void gameLightingChanged(bool enabled);
    void errorOccurred(const QString& message);
    void templateDropped(const QString& name, const QVector3D& position);
    void modelDropped(const QString& path, const QVector3D& position);
    void objectMenuRequested(int index, const QPoint& globalPosition);

protected:
    void changeEvent(QEvent* event) override;
    void initializeGL() override;
    void paintGL() override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragMoveEvent(QDragMoveEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private:
    bool openSceneImpl(const QString& scenePath, const QString& resourcesDirectory,
                       const QByteArray* encodedScene);
    bool fail(const QString& message);
    void cleanupGL(bool recreate);
    void applyStudioTheme();
    void resetInput();
    bool replayTransform(bool redo);
    bool applySceneEdit(const QByteArray& bytes, int select, bool requireModel = false,
                        bool requireModelCollision = false);
    void applyMeshEdit();
    void reportSelection();
    void reportTransformEdit(int index);

    struct State;
    std::unique_ptr<State> state_;
};
