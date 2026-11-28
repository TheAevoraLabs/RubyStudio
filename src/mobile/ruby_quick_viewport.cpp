// ============================================================================
// ruby_quick_viewport.cpp — ReCaver-Native QQuickFramebufferObject Bridge
//
// Mobile (CAVER_MOBILE_EDITOR / Q_OS_ANDROID): uses EditorViewportTouch
// (GLES 1.1 offscreen FBO bridged into Qt6 ES 2/3 QQuickFramebufferObject).
// Desktop (CAVER_DESKTOP_EXPERIMENTAL): uses GL 3.3 via RecaverViewport.
//
// Attribution: Quantum Creeper / Aevora Labs
// ============================================================================

#include "ruby_quick_viewport.h"

#include <QDir>
#include <QElapsedTimer>
#include <QEventPoint>
#include <QFileInfo>
#include <QMouseEvent>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFramebufferObjectFormat>
#include <QQuickWindow>
#include <QTouchEvent>

#if defined(CAVER_MOBILE_EDITOR) || defined(Q_OS_ANDROID)
#ifndef BOOST_NO_AUTO_PTR
#define BOOST_NO_AUTO_PTR
#endif
#include "caver/editor/EditorSession.h"
#include "caver/editor/EditorViewportTouch.h"
#endif

#include <algorithm>
#include <cmath>

namespace ruby::android {

// ---------------------------------------------------------------------------
// RubyObjectListModel
// ---------------------------------------------------------------------------

RubyObjectListModel::RubyObjectListModel(QObject* parent)
    : QAbstractListModel(parent) {}

int RubyObjectListModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return m_objects.size();
}

QVariant RubyObjectListModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_objects.size())
        return {};
    const SceneObjectItem& item = m_objects[index.row()];
    switch (role) {
    case NameRole:     return item.name;
    case TemplateRole: return item.templateName;
    case HiddenRole:   return item.hidden;
    case IndexRole:    return index.row();
    default:           return {};
    }
}

QHash<int, QByteArray> RubyObjectListModel::roleNames() const {
    return {
        { NameRole,     "name" },
        { TemplateRole, "templateName" },
        { HiddenRole,   "hidden" },
        { IndexRole,    "objectIndex" }
    };
}

void RubyObjectListModel::setObjects(QVector<SceneObjectItem> items) {
    beginResetModel();
    m_objects = std::move(items);
    endResetModel();
}

void RubyObjectListModel::toggleHidden(int idx) {
    if (idx < 0 || idx >= m_objects.size()) return;
    m_objects[idx].hidden = !m_objects[idx].hidden;
    const QModelIndex mi = index(idx, 0);
    emit dataChanged(mi, mi, { HiddenRole });
}

// ---------------------------------------------------------------------------
// RubyQuickViewportRenderer (lives on Qt Render Thread)
// ---------------------------------------------------------------------------

#if defined(CAVER_MOBILE_EDITOR) || defined(Q_OS_ANDROID)
namespace {

Caver::Editor::GizmoMode mapGizmoMode(int qmlMode) {
    switch (qmlMode) {
    case 2:  return Caver::Editor::GizmoMode::Rotate;
    case 3:  return Caver::Editor::GizmoMode::Scale;
    case 0:
    case 1:
    default: return Caver::Editor::GizmoMode::Translate;
    }
}

} // namespace

class RubyQuickViewportRenderer final : public QQuickFramebufferObject::Renderer {
public:
    RubyQuickViewportRenderer()
        : m_session(std::make_unique<Caver::Editor::EditorSession>())
        , m_viewport(std::make_unique<Caver::Editor::EditorViewportTouch>(*m_session)) {
        m_timer.start();
    }

    ~RubyQuickViewportRenderer() override {
        if (m_viewport) m_viewport->Release();
    }

    QOpenGLFramebufferObject* createFramebufferObject(const QSize& size) override {
        QOpenGLFramebufferObjectFormat fmt;
        fmt.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
        fmt.setSamples(0);
        return new QOpenGLFramebufferObject(size, fmt);
    }

    void synchronize(QQuickFramebufferObject* item) override {
        auto* vp = static_cast<RubyQuickViewport*>(item);
        if (!vp) return;

        if (!m_initialized) {
            m_initialized = m_viewport->Initialize();
        }

        const auto pending = vp->takePendingState();
        QString errorMsg;
        QString savedPath;

        // 1. Scene load
        if (pending.hasSceneLoad) {
            if (!m_viewport->LoadScene(pending.scenePath.toStdString(),
                                       pending.resDir.toStdString())) {
                errorMsg = QStringLiteral("Failed to load scene: %1").arg(pending.scenePath);
            } else {
                m_sceneDirtyModel = true;
            }
        }

        // 2. Scene save
        if (pending.hasSaveScene && !pending.savePath.isEmpty()) {
            if (!m_viewport->SaveScene(pending.savePath.toStdString())) {
                errorMsg = QStringLiteral("Failed to save scene: %1").arg(pending.savePath);
            } else {
                savedPath = pending.savePath;
            }
        }

        // 3. Gizmo mode & selection
        if (pending.hasGizmoMode) {
            m_viewport->SetGizmoMode(mapGizmoMode(pending.gizmoMode));
        }
        if (pending.hasSelection) {
            m_viewport->SetSelection(pending.selection);
        }

        // 4. Simulation playback
        switch (pending.simAction) {
        case RubyQuickViewport::SimAction::Play:
            if (!m_viewport->Play()) {
                errorMsg = QStringLiteral("Could not start scene simulation.");
            }
            break;
        case RubyQuickViewport::SimAction::Pause:
            m_viewport->Pause();
            break;
        case RubyQuickViewport::SimAction::Stop:
            m_viewport->Stop();
            break;
        case RubyQuickViewport::SimAction::None:
            break;
        }

        // 5. Undo / Redo
        switch (pending.undoAction) {
        case RubyQuickViewport::UndoAction::Undo:
            m_viewport->Undo();
            break;
        case RubyQuickViewport::UndoAction::Redo:
            m_viewport->Redo();
            break;
        case RubyQuickViewport::UndoAction::None:
            break;
        }

        // 6. Camera commands
        switch (pending.cameraCmd) {
        case RubyQuickViewport::CameraCommandType::Reset:
            m_viewport->ResetCamera();
            break;
        case RubyQuickViewport::CameraCommandType::Frame:
            m_viewport->FrameScene();
            break;
        case RubyQuickViewport::CameraCommandType::FocusObject:
            m_viewport->FocusObject(pending.focusIndex);
            break;
        case RubyQuickViewport::CameraCommandType::SetGameView:
            m_viewport->SetGameView(pending.targetGameView);
            break;
        case RubyQuickViewport::CameraCommandType::SetPreset:
        case RubyQuickViewport::CameraCommandType::SetState: {
            Caver::Editor::CameraState st = m_viewport->GetCameraState();
            st.pivot.x = pending.camPivot.x();
            st.pivot.y = pending.camPivot.y();
            st.pivot.z = pending.camPivot.z();
            st.yawDeg = pending.camYaw;
            st.pitchDeg = pending.camPitch;
            st.distance = pending.camDistance;
            st.gameView = pending.targetGameView;
            m_viewport->SetCameraState(st);
            break;
        }
        case RubyQuickViewport::CameraCommandType::None:
            break;
        }

        // 7. Touch events
        for (const auto& t : pending.touches) {
            switch (t.type) {
            case RubyQuickViewport::TouchActionType::Begin:
                m_viewport->TouchBegin(t.id, t.x, t.y);
                break;
            case RubyQuickViewport::TouchActionType::Move:
                m_viewport->TouchMove(t.id, t.x, t.y);
                break;
            case RubyQuickViewport::TouchActionType::End:
                m_viewport->TouchEnd(t.id);
                break;
            }
        }

        // 8. Camera & transform deltas
        if (pending.panX != 0.0f || pending.panY != 0.0f) {
            m_viewport->PanCamera(pending.panX, pending.panY);
        }
        if (pending.orbitYaw != 0.0f || pending.orbitPitch != 0.0f) {
            m_viewport->OrbitCamera(pending.orbitYaw, pending.orbitPitch);
        }
        if (pending.dolly != 0.0f) {
            m_viewport->DollyCamera(pending.dolly);
        }

        if (pending.beginDrag) {
            m_viewport->BeginTransformEdit();
        }
        if (pending.nudgeX != 0.0f || pending.nudgeY != 0.0f || pending.nudgeZ != 0.0f) {
            m_viewport->NudgeSelected(pending.nudgeX, pending.nudgeY, pending.nudgeZ);
        }
        if (pending.rotX != 0.0f || pending.rotY != 0.0f || pending.rotZ != 0.0f) {
            m_viewport->RotateSelected(pending.rotX, pending.rotY, pending.rotZ);
        }
        if (pending.hasSetRotAngle) {
            Caver::Editor::ObjectTransform xf;
            if (m_viewport->GetSelectedTransform(&xf)) {
                m_viewport->BeginTransformEdit();
                xf.rotation = pending.setRotDeg;
                m_viewport->SetSelectedTransform(xf);
                m_viewport->EndTransformEdit();
            }
        }
        if (pending.endDrag) {
            m_viewport->EndTransformEdit();
        }

        // 9. Sync state back to GUI item
        const int count = static_cast<int>(m_viewport->ObjectCount());
        const int curSel = m_viewport->Selection();
        QVector3D selPos(0.0f, 0.0f, 0.0f);
        float selRot = 0.0f;
        float selScale = 1.0f;

        Caver::Editor::ObjectTransform xf;
        if (curSel >= 0 && m_viewport->GetSelectedTransform(&xf)) {
            selPos = QVector3D(xf.position.x, xf.position.y, xf.position.z);
            selRot = xf.rotation;
            selScale = xf.scale;
        }

        const auto camState = m_viewport->GetCameraState();
        const QVector3D camPos(camState.pivot.x, camState.pivot.y, camState.pivot.z);

        QVector<SceneObjectItem> items;
        if (m_sceneDirtyModel) {
            items.reserve(count);
            for (int i = 0; i < count; ++i) {
                SceneObjectItem entry;
                const std::string name = m_viewport->ObjectName(i);
                entry.name = name.empty()
                    ? QStringLiteral("Object %1").arg(i)
                    : QString::fromStdString(name);
                entry.templateName = QString::fromStdString(
                    m_viewport->ObjectTemplatePath(i));
                items.push_back(entry);
            }
            m_sceneDirtyModel = false;
        }

        vp->applyRenderState(
            count, curSel, selPos, selRot, selScale,
            camPos, camState.yawDeg, camState.pitchDeg, camState.distance,
            m_viewport->IsGameView(),
            m_viewport->CanUndo(), m_viewport->CanRedo(), m_viewport->IsDirty(),
            m_viewport->IsPlaying(), m_viewport->IsSimulating(),
            std::move(items), errorMsg, savedPath);
    }

    void render() override {
        if (!m_initialized) return;

        auto* fbo = framebufferObject();
        const QSize sz = fbo ? fbo->size() : QSize(1, 1);
        const GLuint fboId = fbo ? fbo->handle() : 0;

        float dt = static_cast<float>(m_timer.nsecsElapsed()) * 1e-9f;
        m_timer.restart();
        dt = std::clamp(dt, 0.001f, 0.1f);

        m_viewport->Resize(sz.width(), sz.height());
        m_viewport->Render(static_cast<unsigned int>(fboId), dt);

        update();
    }

private:
    std::unique_ptr<Caver::Editor::EditorSession> m_session;
    std::unique_ptr<Caver::Editor::EditorViewportTouch> m_viewport;
    QElapsedTimer m_timer;
    bool m_initialized = false;
    bool m_sceneDirtyModel = false;
};
#else
// Desktop builds use RecaverViewport (OpenGL 3.3). Provide a minimal no-op
// renderer if RubyQuickViewport is ever instantiated outside Android.
class RubyQuickViewportRenderer final : public QQuickFramebufferObject::Renderer {
public:
    QOpenGLFramebufferObject* createFramebufferObject(const QSize& size) override {
        return new QOpenGLFramebufferObject(size);
    }
    void render() override {}
};
#endif // CAVER_MOBILE_EDITOR || Q_OS_ANDROID

// ---------------------------------------------------------------------------
// RubyQuickViewport
// ---------------------------------------------------------------------------

RubyQuickViewport* RubyQuickViewport::s_activeInstance = nullptr;

RubyQuickViewport::RubyQuickViewport(QQuickItem* parent)
    : QQuickFramebufferObject(parent)
    , m_objectModel(this) {
    s_activeInstance = this;
    setMirrorVertically(true);
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton | Qt::MiddleButton);
    setAcceptTouchEvents(true);
    setFlag(ItemHasContents, true);
}

RubyQuickViewport::~RubyQuickViewport() {
    if (s_activeInstance == this) {
        s_activeInstance = nullptr;
    }
}

RubyQuickViewport* RubyQuickViewport::activeInstance() {
    return s_activeInstance;
}

QQuickFramebufferObject::Renderer* RubyQuickViewport::createRenderer() const {
    return new RubyQuickViewportRenderer();
}

void RubyQuickViewport::setGizmoMode(int mode) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.hasGizmoMode = true;
        m_pending.gizmoMode = mode;
    }
    if (m_gizmoMode != mode) {
        m_gizmoMode = mode;
        emit gizmoModeChanged();
    }
    update();
}

void RubyQuickViewport::setHoldToSelect(bool hold) {
    if (m_holdToSelect != hold) {
        m_holdToSelect = hold;
        emit holdToSelectChanged();
    }
}

void RubyQuickViewport::setFrame(float f) {
    if (m_frame != f) {
        m_frame = f;
        emit frameChanged();
        update();
    }
}

bool RubyQuickViewport::loadScene(const QString& path) {
    QFileInfo fi(path);
    if (!fi.exists()) {
        m_lastError = QStringLiteral("Scene file not found: %1").arg(path);
        emit lastErrorChanged();
        return false;
    }

    QDir dir = fi.dir();
    if (dir.dirName().compare(QStringLiteral("scenes"), Qt::CaseInsensitive) == 0) {
        dir.cdUp();
    }

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.scenePath = path;
        m_pending.resDir = dir.absolutePath();
        m_pending.hasSceneLoad = true;
    }

    m_filePath = path;
    m_hasModel = false;
    m_dirty = false;
    m_isSceneLoading = false;
    m_loadingProgress = 1.0f;
    m_loadingStatus = QStringLiteral("Loaded via ReCaver");
    emit dirtyChanged();
    emit isSceneLoadingChanged();
    emit loadingProgressChanged();
    emit loadingStatusChanged();
    update();
    return true;
}

void RubyQuickViewport::loadSceneAsync(const QString& path) {
    loadScene(path);
}

bool RubyQuickViewport::loadModel(const QString& path) {
    m_filePath = path;
    m_hasModel = true;
    m_modelName = QFileInfo(path).fileName();
    emit modelLoaded();
    update();
    return true;
}

bool RubyQuickViewport::saveScene() {
    if (m_filePath.isEmpty()) return false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.hasSaveScene = true;
        m_pending.savePath = m_filePath;
    }
    update();
    return true;
}

bool RubyQuickViewport::play() {
    if (m_filePath.isEmpty()) return false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.simAction = SimAction::Play;
    }
    update();
    return true;
}

void RubyQuickViewport::pause() {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.simAction = SimAction::Pause;
    }
    update();
}

bool RubyQuickViewport::stop() {
    if (m_filePath.isEmpty()) return false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.simAction = SimAction::Stop;
    }
    update();
    return true;
}

void RubyQuickViewport::togglePlay() {
    if (m_isPlaying) {
        pause();
    } else {
        play();
    }
}

void RubyQuickViewport::setGameControl(int /*button*/, bool /*pressed*/) {
    // Forwarded during simulation if on-screen virtual game controls are added.
}

void RubyQuickViewport::selectObject(int index) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.selection = index;
        m_pending.hasSelection = true;
    }
    if (m_selectedObject != index) {
        m_selectedObject = index;
        emit selectedObjectChanged();
    }
    update();
}

void RubyQuickViewport::deselectObject() {
    selectObject(-1);
}

void RubyQuickViewport::focusObject(int index) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.cameraCmd = CameraCommandType::FocusObject;
        m_pending.focusIndex = index;
    }
    if (m_selectedObject != index) {
        m_selectedObject = index;
        emit selectedObjectChanged();
    }
    update();
}

void RubyQuickViewport::deleteObject(int) {}
void RubyQuickViewport::deleteCurrentObject() {}
void RubyQuickViewport::duplicateObject(int) {}

void RubyQuickViewport::toggleObjectVisibility(int index) {
    m_objectModel.toggleHidden(index);
    update();
}

QVariantMap RubyQuickViewport::getSelectedObjectData() const {
    QVariantMap map;
    map[QStringLiteral("index")] = m_selectedObject;
    map[QStringLiteral("x")] = m_selectedPos.x();
    map[QStringLiteral("y")] = m_selectedPos.y();
    map[QStringLiteral("z")] = m_selectedPos.z();
    map[QStringLiteral("rot")] = m_selectedRot.z();
    map[QStringLiteral("scale")] = m_selectedScale;
    return map;
}

void RubyQuickViewport::nudgeSelectedCoord(int axis, float delta) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (axis == 0)      m_pending.nudgeX += delta;
        else if (axis == 1) m_pending.nudgeY += delta;
        else if (axis == 2) m_pending.nudgeZ += delta;
    }
    update();
}

void RubyQuickViewport::dragSelected(float dx, float dy, float dz) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!m_inDragEdit) {
            m_pending.beginDrag = true;
            m_inDragEdit = true;
        }
        m_pending.nudgeX += dx;
        m_pending.nudgeY += dy;
        m_pending.nudgeZ += dz;
    }
    update();
}

void RubyQuickViewport::finishDrag() {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_inDragEdit) {
            m_pending.endDrag = true;
            m_inDragEdit = false;
        }
    }
    update();
}

void RubyQuickViewport::rotateSelectedZ(float deltaDeg) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_selectedObject >= 0) {
        m_pending.rotZ += deltaDeg;
    } else {
        m_pending.orbitYaw += deltaDeg;
    }
    update();
}

void RubyQuickViewport::rotateSelectedAxis(int axis, float deltaDeg) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (axis == 0)      m_pending.rotX += deltaDeg;
        else if (axis == 1) m_pending.rotY += deltaDeg;
        else                m_pending.rotZ += deltaDeg;
    }
    update();
}

void RubyQuickViewport::setSelectedRotationAngle(int axis, float deg) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.hasSetRotAngle = true;
        m_pending.setRotAxis = axis;
        m_pending.setRotDeg = deg;
    }
    update();
}

void RubyQuickViewport::panCamera(float dx, float dy) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.panX += dx;
        m_pending.panY += dy;
    }
    update();
}

void RubyQuickViewport::dollyCamera(float forward, float strafe) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.dolly += forward;
        m_pending.panX += strafe;
    }
    update();
}

void RubyQuickViewport::resetCamera() {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.cameraCmd = CameraCommandType::Reset;
    }
    update();
}

void RubyQuickViewport::frameScene() {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.cameraCmd = CameraCommandType::Frame;
    }
    update();
}

void RubyQuickViewport::toggleCameraMode() {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.cameraCmd = CameraCommandType::SetGameView;
        m_pending.targetGameView = !m_isGameView;
    }
    update();
}

void RubyQuickViewport::setCameraPreset(const QString& preset) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_pending.cameraCmd = CameraCommandType::SetPreset;
    m_pending.camPivot = m_cameraPos;
    m_pending.camDistance = m_cameraDistance;
    m_pending.targetGameView = m_isGameView;

    if (preset == QLatin1String("top")) {
        m_pending.camYaw = 0.0f;
        m_pending.camPitch = -89.0f;
    } else if (preset == QLatin1String("side") || preset == QLatin1String("right")) {
        m_pending.camYaw = 90.0f;
        m_pending.camPitch = 0.0f;
    } else if (preset == QLatin1String("iso")) {
        m_pending.camYaw = 35.0f;
        m_pending.camPitch = -25.0f;
    } else {
        // "front" / default
        m_pending.camYaw = 0.0f;
        m_pending.camPitch = 0.0f;
    }
    update();
}

QVariantMap RubyQuickViewport::getCameraState() const {
    QVariantMap s;
    s[QStringLiteral("x")] = m_cameraPos.x();
    s[QStringLiteral("y")] = m_cameraPos.y();
    s[QStringLiteral("z")] = m_cameraPos.z();
    s[QStringLiteral("yaw")] = m_cameraYaw;
    s[QStringLiteral("pitch")] = m_cameraPitch;
    s[QStringLiteral("distance")] = m_cameraDistance;
    s[QStringLiteral("gameView")] = m_isGameView;
    return s;
}

void RubyQuickViewport::setCameraState(const QVariantMap& state) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.cameraCmd = CameraCommandType::SetState;
        m_pending.camPivot = QVector3D(
            state.value(QStringLiteral("x"), m_cameraPos.x()).toFloat(),
            state.value(QStringLiteral("y"), m_cameraPos.y()).toFloat(),
            state.value(QStringLiteral("z"), m_cameraPos.z()).toFloat());
        m_pending.camYaw = state.value(QStringLiteral("yaw"), m_cameraYaw).toFloat();
        m_pending.camPitch = state.value(QStringLiteral("pitch"), m_cameraPitch).toFloat();
        m_pending.camDistance = state.value(QStringLiteral("distance"), m_cameraDistance).toFloat();
        m_pending.targetGameView = state.value(QStringLiteral("gameView"), m_isGameView).toBool();
    }
    update();
}

void RubyQuickViewport::cycleNavStep(int dir) {
    static constexpr float kSteps[] = { 0.25f, 1.0f, 5.0f, 10.0f };
    static constexpr int kCount = sizeof(kSteps) / sizeof(kSteps[0]);
    int cur = 1;
    float bestDist = 1e9f;
    for (int i = 0; i < kCount; ++i) {
        const float d = std::fabs(m_navStep - kSteps[i]);
        if (d < bestDist) {
            bestDist = d;
            cur = i;
        }
    }
    const int step = (dir < 0) ? -1 : 1;
    cur = (cur + step + kCount) % kCount;
    m_navStep = kSteps[cur];
    emit navStepChanged();
}

bool RubyQuickViewport::placeCurrentObject(const QString&) { return false; }

void RubyQuickViewport::undo() {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.undoAction = UndoAction::Undo;
    }
    update();
}

void RubyQuickViewport::redo() {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.undoAction = UndoAction::Redo;
    }
    update();
}

void RubyQuickViewport::addTouchExclusionRect(float x, float y, float w, float h) {
    m_exclusionRects.append(QRectF(x, y, w, h));
}

void RubyQuickViewport::clearTouchExclusionRects() {
    m_exclusionRects.clear();
}

void RubyQuickViewport::updateExclusionRects() {
    // QML SceneViewportView.qml defines its own updateExclusionRects() JS
    // helper on viewportItem; this C++ slot exists so Timer calls resolve cleanly.
}

void RubyQuickViewport::updateExclusionRects(const QVariantList& rects) {
    m_exclusionRects.clear();
    for (const QVariant& v : rects) {
        const QVariantMap m = v.toMap();
        m_exclusionRects.append(QRectF(
            m.value(QStringLiteral("x")).toDouble(),
            m.value(QStringLiteral("y")).toDouble(),
            m.value(QStringLiteral("w")).toDouble(),
            m.value(QStringLiteral("h")).toDouble()));
    }
}

void RubyQuickViewport::beginMeshEdit() {}
void RubyQuickViewport::applyMeshEdit() {}
void RubyQuickViewport::discardMeshEdit() {}
void RubyQuickViewport::adjustMeshEditZ(float) {}
void RubyQuickViewport::insertMeshVertex(int, float, float) {}
void RubyQuickViewport::deleteMeshVertex(int) {}
void RubyQuickViewport::selectNextMeshVertex() {}
void RubyQuickViewport::selectPrevMeshVertex() {}
void RubyQuickViewport::refreshMeshEditPreview() {}
void RubyQuickViewport::clearGroundRelief() {}
void RubyQuickViewport::randomiseGroundRelief(int, float, float) {}

void RubyQuickViewport::beginWaterMeshEdit() {}
void RubyQuickViewport::applyWaterMeshEdit() {}
void RubyQuickViewport::discardWaterMeshEdit() {}
void RubyQuickViewport::adjustWaterWidth(float) {}
void RubyQuickViewport::adjustWaterHeight(float) {}
void RubyQuickViewport::adjustWaterZ(float) {}
void RubyQuickViewport::addWaterSheetBack() {}
void RubyQuickViewport::removeWaterSheetBack() {}
void RubyQuickViewport::resetWaterEditToRect() {}
void RubyQuickViewport::selectNextWaterVertex() {}
void RubyQuickViewport::selectPrevWaterVertex() {}

// ---------------------------------------------------------------------------
// Touch / Mouse input forwarding
// ---------------------------------------------------------------------------

bool RubyQuickViewport::isPointExcluded(const QPointF& pt) const {
    for (const QRectF& r : m_exclusionRects) {
        if (r.contains(pt)) return true;
    }
    return false;
}

void RubyQuickViewport::touchEvent(QTouchEvent* event) {
    const float dpr = window() ? float(window()->effectiveDevicePixelRatio()) : 1.0f;
    std::lock_guard<std::mutex> lock(m_mutex);

    for (const QEventPoint& pt : event->points()) {
        const QPointF pos = pt.position();
        if (pt.state() == QEventPoint::Pressed && isPointExcluded(pos)) {
            event->ignore();
            return;
        }
        const float px = float(pos.x()) * dpr;
        const float py = float(pos.y()) * dpr;

        if (pt.state() == QEventPoint::Pressed) {
            m_pending.touches.push_back({ TouchActionType::Begin, pt.id(), px, py });
        } else if (pt.state() == QEventPoint::Updated) {
            m_pending.touches.push_back({ TouchActionType::Move, pt.id(), px, py });
        } else if (pt.state() == QEventPoint::Released) {
            m_pending.touches.push_back({ TouchActionType::End, pt.id(), px, py });
        }
    }
    event->accept();
    update();
}

void RubyQuickViewport::mousePressEvent(QMouseEvent* event) {
    if (isPointExcluded(event->position())) {
        event->ignore();
        return;
    }
    m_mouseDragging = true;
    const float dpr = window() ? float(window()->effectiveDevicePixelRatio()) : 1.0f;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.touches.push_back({
            TouchActionType::Begin, 0,
            float(event->position().x()) * dpr,
            float(event->position().y()) * dpr
        });
    }
    event->accept();
    update();
}

void RubyQuickViewport::mouseMoveEvent(QMouseEvent* event) {
    if (!m_mouseDragging) {
        event->ignore();
        return;
    }
    const float dpr = window() ? float(window()->effectiveDevicePixelRatio()) : 1.0f;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.touches.push_back({
            TouchActionType::Move, 0,
            float(event->position().x()) * dpr,
            float(event->position().y()) * dpr
        });
    }
    event->accept();
    update();
}

void RubyQuickViewport::mouseReleaseEvent(QMouseEvent* event) {
    if (!m_mouseDragging) {
        event->ignore();
        return;
    }
    m_mouseDragging = false;
    const float dpr = window() ? float(window()->effectiveDevicePixelRatio()) : 1.0f;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.touches.push_back({
            TouchActionType::End, 0,
            float(event->position().x()) * dpr,
            float(event->position().y()) * dpr
        });
    }
    event->accept();
    update();
}

// ---------------------------------------------------------------------------
// Render-thread synchronization helpers
// ---------------------------------------------------------------------------

RubyQuickViewport::PendingState RubyQuickViewport::takePendingState() {
    std::lock_guard<std::mutex> lock(m_mutex);
    PendingState out = std::move(m_pending);
    m_pending = PendingState{};
    return out;
}

void RubyQuickViewport::applyRenderState(
    int objectCount, int selection,
    const QVector3D& selPos, float selRot, float selScale,
    const QVector3D& camPos, float camYaw, float camPitch,
    float camDistance, bool isGameView,
    bool canUndo, bool canRedo, bool dirty,
    bool isPlaying, bool isSimulating,
    QVector<SceneObjectItem> items,
    const QString& errorMsg,
    const QString& savedPath) {
    if (m_objectCount != objectCount) {
        m_objectCount = objectCount;
        emit sceneLoaded();
    }
    if (!items.isEmpty()) {
        m_objectModel.setObjects(std::move(items));
    }
    if (m_selectedObject != selection) {
        m_selectedObject = selection;
        emit selectedObjectChanged();
    }
    if (m_selectedPos != selPos || m_selectedRot.z() != selRot || m_selectedScale != selScale) {
        m_selectedPos = selPos;
        m_selectedRot.setZ(selRot);
        m_selectedScale = selScale;
        emit selectedTransformChanged();
    }
    if (m_cameraPos != camPos || m_cameraYaw != camYaw ||
        m_cameraPitch != camPitch || m_cameraDistance != camDistance ||
        m_isGameView != isGameView) {
        m_cameraPos = camPos;
        m_cameraYaw = camYaw;
        m_cameraPitch = camPitch;
        m_cameraDistance = camDistance;
        m_isGameView = isGameView;
        emit cameraChanged();
    }
    if (m_canUndo != canUndo || m_canRedo != canRedo) {
        m_canUndo = canUndo;
        m_canRedo = canRedo;
        emit undoStateChanged();
    }
    if (m_dirty != dirty) {
        m_dirty = dirty;
        emit dirtyChanged();
    }
    if (m_isPlaying != isPlaying || m_isSimulating != isSimulating) {
        m_isPlaying = isPlaying;
        m_isSimulating = isSimulating;
        emit simulationStateChanged();
    }
    if (!errorMsg.isEmpty() && m_lastError != errorMsg) {
        m_lastError = errorMsg;
        emit lastErrorChanged();
    }
    if (!savedPath.isEmpty()) {
        emit sceneSaved(savedPath);
    }
}

} // namespace ruby::android
