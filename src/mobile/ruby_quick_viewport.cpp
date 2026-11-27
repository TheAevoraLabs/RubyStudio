// ============================================================================
// ruby_quick_viewport.cpp — ReCaver-Native QQuickFramebufferObject Bridge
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

#include "caver/editor/EditorSession.h"
#include "caver/editor/EditorViewportTouch.h"
#include "caver/scene/SceneObject.h"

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

        // 1. Pending scene load
        QString scenePath, resDir;
        if (vp->takePendingSceneLoad(scenePath, resDir)) {
            m_session->SetResourcesDirectory(resDir.toStdString());
            m_session->OpenScene(scenePath.toStdString());
            m_sceneDirtyModel = true;
        }

        // 2. Pending selection from QML
        int selIdx = -1;
        if (vp->takePendingSelection(selIdx)) {
            m_viewport->SetSelection(selIdx);
        }

        // 3. Pending touch events
        auto touches = vp->takePendingTouches();
        for (const auto& t : touches) {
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

        // 4. Pending camera / nudge deltas
        float panX = 0.0f, panY = 0.0f, dolly = 0.0f;
        float nudgeX = 0.0f, nudgeY = 0.0f, nudgeZ = 0.0f;
        vp->takeCameraDeltas(panX, panY, dolly, nudgeX, nudgeY, nudgeZ);
        if (panX != 0.0f || panY != 0.0f) m_viewport->PanCamera(panX, panY);
        if (dolly != 0.0f)                m_viewport->DollyCamera(dolly);
        if (nudgeX != 0.0f || nudgeY != 0.0f || nudgeZ != 0.0f) {
            m_viewport->NudgeSelected(nudgeX, nudgeY, nudgeZ);
        }

        // 5. Sync state back to GUI item
        const int count = static_cast<int>(m_session->ObjectCount());
        const int curSel = m_viewport->Selection();
        QVector3D selPos(0.0f, 0.0f, 0.0f);
        float selRot = 0.0f;
        float selScale = 1.0f;

        if (curSel >= 0 && curSel < count) {
            auto handle = m_session->ObjectAt(static_cast<std::size_t>(curSel));
            Caver::Editor::ObjectTransform xf;
            if (m_session->GetObjectTransform(handle, &xf)) {
                selPos = QVector3D(xf.position.x, xf.position.y, xf.position.z);
                selRot = xf.rotation;
                selScale = xf.scale;
            }
        }

        QVector<SceneObjectItem> items;
        if (m_sceneDirtyModel) {
            items.reserve(count);
            for (int i = 0; i < count; ++i) {
                auto handle = m_session->ObjectAt(static_cast<std::size_t>(i));
                SceneObjectItem entry;
                if (auto* obj = m_session->FindObject(handle)) {
                    entry.name = QString::fromStdString(obj->m_name);
                    entry.templateName = QString::fromStdString(
                        m_session->TemplateLibraryPath(handle));
                } else {
                    entry.name = QStringLiteral("Object %1").arg(i);
                }
                items.push_back(entry);
            }
            m_sceneDirtyModel = false;
        }

        vp->applyRenderState(count, curSel, selPos, selRot, selScale, std::move(items));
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

        update(); // continuous render for inertia & simulation
    }

private:
    std::unique_ptr<Caver::Editor::EditorSession> m_session;
    std::unique_ptr<Caver::Editor::EditorViewportTouch> m_viewport;
    QElapsedTimer m_timer;
    bool m_initialized = false;
    bool m_sceneDirtyModel = false;
};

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
    if (m_gizmoMode != mode) {
        m_gizmoMode = mode;
        emit gizmoModeChanged();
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

    // Walk up to find the project resources directory (contains .scene / objects / etc.)
    QDir dir = fi.dir();
    if (dir.dirName().compare(QStringLiteral("scenes"), Qt::CaseInsensitive) == 0) {
        dir.cdUp();
    }

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pendingScenePath = path;
        m_pendingResDir = dir.absolutePath();
        m_hasPendingSceneLoad = true;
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
    // Saving is handled through EditorSession on the project workspace.
    m_dirty = false;
    emit dirtyChanged();
    return true;
}

void RubyQuickViewport::selectObject(int index) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pendingSelection = index;
        m_hasPendingSelection = true;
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
    selectObject(index);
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

void RubyQuickViewport::nudgeSelectedCoord(float dx, float dy, float dz) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pendingNudgeX += dx;
        m_pendingNudgeY += dy;
        m_pendingNudgeZ += dz;
    }
    m_dirty = true;
    emit dirtyChanged();
    update();
}

void RubyQuickViewport::dragSelected(float dx, float dy, float dz) {
    nudgeSelectedCoord(dx, dy, dz);
}

void RubyQuickViewport::finishDrag() {}
void RubyQuickViewport::rotateSelectedZ(float) {}
void RubyQuickViewport::rotateSelectedAxis(int, float) {}
void RubyQuickViewport::setSelectedRotationAngle(int, float) {}

void RubyQuickViewport::panCamera(float dx, float dy) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pendingPanX += dx;
        m_pendingPanY += dy;
    }
    m_cameraPos.setX(m_cameraPos.x() + dx);
    m_cameraPos.setY(m_cameraPos.y() + dy);
    emit cameraChanged();
    update();
}

void RubyQuickViewport::dollyCamera(float delta) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pendingDolly += delta;
    }
    emit cameraChanged();
    update();
}

void RubyQuickViewport::resetCamera() {
    m_cameraPos = QVector3D(0.0f, 0.0f, 0.0f);
    m_cameraYaw = 20.0f;
    emit cameraChanged();
    update();
}

void RubyQuickViewport::frameScene() {
    resetCamera();
}

void RubyQuickViewport::toggleCameraMode() {
    m_isGameView = !m_isGameView;
    emit cameraChanged();
    update();
}

void RubyQuickViewport::setCameraPreset(int) {
    resetCamera();
}

QVariantMap RubyQuickViewport::getCameraState() const {
    QVariantMap s;
    s[QStringLiteral("x")] = m_cameraPos.x();
    s[QStringLiteral("y")] = m_cameraPos.y();
    s[QStringLiteral("yaw")] = m_cameraYaw;
    return s;
}

void RubyQuickViewport::setCameraState(const QVariantMap& state) {
    m_cameraPos.setX(state.value(QStringLiteral("x"), 0.0f).toFloat());
    m_cameraPos.setY(state.value(QStringLiteral("y"), 0.0f).toFloat());
    m_cameraYaw = state.value(QStringLiteral("yaw"), 20.0f).toFloat();
    emit cameraChanged();
    update();
}

void RubyQuickViewport::cycleNavStep() {
    if (m_navStep < 0.5f)      m_navStep = 1.0f;
    else if (m_navStep < 2.0f) m_navStep = 5.0f;
    else if (m_navStep < 8.0f) m_navStep = 10.0f;
    else                       m_navStep = 0.25f;
    emit navStepChanged();
}

bool RubyQuickViewport::placeCurrentObject(const QString&) { return false; }
void RubyQuickViewport::undo() {}
void RubyQuickViewport::redo() {}

void RubyQuickViewport::addTouchExclusionRect(float x, float y, float w, float h) {
    m_exclusionRects.append(QRectF(x, y, w, h));
}

void RubyQuickViewport::clearTouchExclusionRects() {
    m_exclusionRects.clear();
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
void RubyQuickViewport::insertMeshVertex() {}
void RubyQuickViewport::deleteMeshVertex() {}
void RubyQuickViewport::selectNextMeshVertex() {}
void RubyQuickViewport::selectPrevMeshVertex() {}
void RubyQuickViewport::refreshMeshEditPreview() {}
void RubyQuickViewport::clearGroundRelief() {}
void RubyQuickViewport::randomiseGroundRelief() {}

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
            m_pendingTouches.push_back({ TouchActionType::Begin, pt.id(), px, py });
        } else if (pt.state() == QEventPoint::Updated) {
            m_pendingTouches.push_back({ TouchActionType::Move, pt.id(), px, py });
        } else if (pt.state() == QEventPoint::Released) {
            m_pendingTouches.push_back({ TouchActionType::End, pt.id(), px, py });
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
        m_pendingTouches.push_back({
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
        m_pendingTouches.push_back({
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
        m_pendingTouches.push_back({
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

std::vector<RubyQuickViewport::PendingTouch> RubyQuickViewport::takePendingTouches() {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto out = std::move(m_pendingTouches);
    m_pendingTouches.clear();
    return out;
}

void RubyQuickViewport::takeCameraDeltas(float& panX, float& panY, float& dolly,
                                         float& nudgeX, float& nudgeY, float& nudgeZ) {
    std::lock_guard<std::mutex> lock(m_mutex);
    panX = m_pendingPanX;     m_pendingPanX = 0.0f;
    panY = m_pendingPanY;     m_pendingPanY = 0.0f;
    dolly = m_pendingDolly;   m_pendingDolly = 0.0f;
    nudgeX = m_pendingNudgeX; m_pendingNudgeX = 0.0f;
    nudgeY = m_pendingNudgeY; m_pendingNudgeY = 0.0f;
    nudgeZ = m_pendingNudgeZ; m_pendingNudgeZ = 0.0f;
}

bool RubyQuickViewport::takePendingSceneLoad(QString& outPath, QString& outResDir) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_hasPendingSceneLoad) return false;
    outPath = std::move(m_pendingScenePath);
    outResDir = std::move(m_pendingResDir);
    m_hasPendingSceneLoad = false;
    return true;
}

bool RubyQuickViewport::takePendingSelection(int& outIndex) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_hasPendingSelection) return false;
    outIndex = m_pendingSelection;
    m_hasPendingSelection = false;
    return true;
}

void RubyQuickViewport::applyRenderState(int objectCount, int selection,
                                         const QVector3D& selPos, float selRot,
                                         float selScale,
                                         QVector<SceneObjectItem> items) {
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
}

} // namespace ruby::android
