// ============================================================================
// ruby_quick_viewport.cpp — ReCaver-Native QQuickFramebufferObject Bridge
//
// Mobile: EditorViewportTouch renders into a Qt-sampled Vulkan image or
// into an OpenGL framebuffer when the compatibility renderer is selected.
// Desktop (CAVER_DESKTOP_EXPERIMENTAL): uses GL 3.3 via RecaverViewport.
//
// Attribution: Quantum Creeper / Aevora Labs
// ============================================================================

#include "ruby_quick_viewport.h"

#include "ruby/editor/native_scene_tools.h"
#include "tools/scene_loader.h"

#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QEventPoint>
#include <QFile>
#include <QFileInfo>
#include <QMouseEvent>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFramebufferObjectFormat>
#include <QQuickOpenGLUtils>
#include <QQuickWindow>
#include <QSettings>
#include <QQuaternion>
#include <QPointer>
#include <QRandomGenerator>
#include "tools/boulderx.h"
#include <QThreadPool>
#include <QTouchEvent>
#ifdef CAVER_VULKAN
#include <QSGSimpleTextureNode>
#include <QSGTexture>
#include <QVulkanInstance>
#include "caver/render/vulkan/VulkanBackend.h"
#endif

#if defined(CAVER_MOBILE_EDITOR) || defined(Q_OS_ANDROID)
#ifndef BOOST_NO_AUTO_PTR
#define BOOST_NO_AUTO_PTR
#endif
#include "caver/editor/EditorSession.h"
#include "caver/component/GroundPolygonComponent.h"
#include "caver/component/GroundMeshGeneratorComponent.h"
#include "caver/component/ModelComponent.h"
#include "caver/model/Model.h"
#include "caver/model/Mesh.h"
#include "caver/scene/SceneObject.h"
#include "caver/proto/Scene.pb.h"
#include "caver/editor/EditorViewportTouch.h"
#endif

#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>

namespace ruby::android {

namespace {

/// Resolve the directory the engine treats as its resource root for a scene.
/// Swordigo-family projects keep hiro.POD, hero.scene and the texture atlases
/// next to each other, either directly in the project folder or one level down
/// in "resources". Scene files usually live in a "scenes" folder inside that
/// root. Handing the engine the scene's own folder (what a naive parent walk
/// does) leaves every texture lookup pointing at the wrong directory, which is
/// why scenes render as untextured grey geometry.
QString swordigoResourceRoot(const QDir& start) {
    static const QStringList signatures = {
        QStringLiteral("hiro.POD"),
        QStringLiteral("hero.scene"),
        QStringLiteral("worldsen.scl"),
        QStringLiteral("game_common_atlas.atlas")
    };
    const auto hits = [](const QString& path) {
        int count = 0;
        for (const QString& signature : signatures) {
            if (QFile::exists(path + QLatin1Char('/') + signature)) ++count;
        }
        return count;
    };

    QDir dir = start;
    for (int depth = 0; depth < 5 && dir.exists(); ++depth) {
        const QString here = dir.absolutePath();
        if (hits(here) >= 2) return here;
        if (hits(here + QStringLiteral("/resources")) >= 2)
            return here + QStringLiteral("/resources");
        if (dir.dirName().compare(QStringLiteral("scenes"), Qt::CaseInsensitive) == 0) {
            QDir parent(dir);
            if (parent.cdUp() && hits(parent.absolutePath()) >= 2)
                return parent.absolutePath();
        }
        if (!dir.cdUp()) break;
    }
    return QString();
}

} // namespace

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

QVariantList RubyObjectListModel::snapshot() const {
    QVariantList rows;
    rows.reserve(m_objects.size());
    for (qsizetype i = 0; i < m_objects.size(); ++i) {
        const auto& item = m_objects[i];
        rows.append(QVariantMap{{"index", i}, {"name", item.name}, {"subtitle", item.templateName},
                                {"hidden", item.hidden}});
    }
    return rows;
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

class RubyTouchRenderSession {
public:
    RubyTouchRenderSession()
        : m_session(std::make_unique<Caver::Editor::EditorSession>())
        , m_viewport(std::make_unique<Caver::Editor::EditorViewportTouch>(*m_session)) {
        m_timer.start();
    }

    bool initialize() {
        return m_initialized || (m_initialized = m_viewport->Initialize());
    }

    void synchronize(RubyQuickViewport* vp) {
        m_pendingFrames.push_back(vp->takePendingState());
        publishPending(vp);
    }

    void publishPending(RubyQuickViewport* vp) {
        if (m_publish) {
            auto publish = std::exchange(m_publish, {});
            QMetaObject::invokeMethod(vp, [vp, publish = std::move(publish)]() mutable {
                publish(vp);
            }, Qt::QueuedConnection);
        }
    }

    void applyCommands(const RubyQuickViewport::PendingState& pending,
                       QString& errorMsg, QString& savedPath, QStringList& placedNames, QString& completedLoad) {
        if (pending.hasSceneLoad) {
            completedLoad = pending.scenePath;
            m_viewport->CancelTouches();
            m_terrain = {};
            m_liveTerrain.clear();
            m_meshes = m_vertices = m_triangles = 0;
            if (!m_viewport->LoadDocument(pending.document.constData(),
                    static_cast<std::size_t>(pending.document.size()), pending.resDir.toStdString(),
                    pending.modelPreview)) {
                errorMsg = QStringLiteral("Could not open %1").arg(pending.scenePath);
                return;
            }
            if (pending.modelPreview) {
                auto* object = m_session->FindObject(m_session->ObjectAt(0));
                auto* component = object ? static_cast<Caver::ModelComponent*>(
                    object->ComponentWithInterface(Caver::ModelComponent::Interface())) : nullptr;
                if (component && component->m_model) {
                    for (const auto& mesh : component->m_model->m_meshes) {
                        ++m_meshes;
                        m_vertices += mesh->VertexCount();
                        m_triangles += mesh->TriangleCount();
                    }
                }
            }
            m_sceneDirtyModel = true;
            m_resourcesDirectory = pending.resDir;
        }

        // 3. Gizmo mode & selection
        if (pending.lightingMode >= 0) m_lightingMode = pending.lightingMode;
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

        for (const auto& control : pending.gameControls) {
            m_viewport->SetGameControl(control.button, control.pressed);
        }

        // 5. Undo / Redo
        switch (pending.undoAction) {
        case RubyQuickViewport::UndoAction::Undo:
            if (m_viewport->CanUndo()) {
                m_viewport->Undo();
                m_sceneDirtyModel = true;
            }
            break;
        case RubyQuickViewport::UndoAction::Redo:
            if (m_viewport->CanRedo()) {
                m_viewport->Redo();
                m_sceneDirtyModel = true;
            }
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

        if (pending.pixelRatio > 0.0f) {
            m_viewport->SetDevicePixelRatio(pending.pixelRatio * m_renderScale);
        }
        if (pending.hasVisibility) {
            m_sceneDirtyModel |= m_viewport->SetObjectHidden(
                pending.visibilityIndex, pending.visibilityHidden);
        }
        if (pending.hasDelete) {
            std::string bytes;
            if (m_viewport->SceneBytes(&bytes) && !bytes.empty()) {
                const QByteArray scene(bytes.data(), static_cast<int>(bytes.size()));
                const QByteArray edited = ruby::native_scene::removeObjects(
                    scene, QList<int>{pending.deleteIndex});
                if (!edited.isEmpty()) {
                    reloadScene(edited, errorMsg);
                }
            }
        }
        if (pending.hasDuplicate) {
            std::string bytes;
            Caver::Editor::ObjectTransform xf;
            if (m_viewport->SceneBytes(&bytes) && !bytes.empty() &&
                m_viewport->GetObjectTransform(pending.duplicateIndex, &xf)) {
                const QByteArray scene(bytes.data(), static_cast<int>(bytes.size()));
                const QByteArray single = ruby::native_scene::serializedObject(
                    scene, pending.duplicateIndex);
                if (!single.isEmpty()) {
                    QString name = QString::fromStdString(
                        m_viewport->ObjectName(pending.duplicateIndex));
                    if (name.isEmpty())
                        name = QStringLiteral("Object %1").arg(pending.duplicateIndex + 1);
                    const QByteArray edited = ruby::native_scene::appendObject(
                        scene, single, name + QStringLiteral(" copy"),
                        xf.position.x + 16.0f, xf.position.y + 16.0f, xf.position.z);
                    if (!edited.isEmpty()) {
                        reloadScene(edited, errorMsg);
                    }
                }
            }
        }

        for (const auto& placement : pending.placements) {
            const auto name = placeObject(placement);
            if (name.isEmpty())
                errorMsg = QStringLiteral("Could not place %1 in this scene.").arg(placement.key);
            else
                placedNames.push_back(name);
        }

        // 7. Touch events
        for (const auto& t : pending.touches) {
            switch (t.type) {
            case RubyQuickViewport::TouchActionType::Begin:
                m_viewport->TouchBegin(t.id, t.x * m_renderScale, t.y * m_renderScale);
                break;
            case RubyQuickViewport::TouchActionType::Move:
                m_viewport->TouchMove(t.id, t.x * m_renderScale, t.y * m_renderScale);
                break;
            case RubyQuickViewport::TouchActionType::End:
                m_viewport->TouchEnd(t.id);
                break;
            case RubyQuickViewport::TouchActionType::Cancel:
                m_viewport->CancelTouches();
                break;
            }
        }

        // 8. Camera & transform deltas
        if (pending.panX != 0.0f || pending.panY != 0.0f) {
            m_viewport->PanCamera(pending.panX * m_renderScale, pending.panY * m_renderScale);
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
            m_viewport->SetSelectedRotation(pending.setRotAxis, pending.setRotDeg);
        }
        if (pending.endDrag) {
            m_viewport->EndTransformEdit();
        }

        if (pending.hasTransform) {
            Caver::Editor::ObjectTransform transform;
            if (m_viewport->GetSelectedTransform(&transform)) {
                const auto& p = pending.transformPosition;
                const auto& r = pending.transformRotation;
                transform.position = {p.x(), p.y(), p.z()};
                transform.scale = pending.transformScale;
                if (transform.hasOrientation3D || r.x() || r.y()) {
                    const auto rotation = QQuaternion::fromEulerAngles(r);
                    transform.orientation = {rotation.x(), rotation.y(), rotation.z(), rotation.scalar()};
                    transform.hasOrientation3D = true;
                    transform.rotation = 0.f;
                } else {
                    transform.rotation = r.z();
                }
                if (!m_viewport->SetSelectedTransform(transform))
                    errorMsg = QStringLiteral("Could not apply the object transform.");
            }
        }
        if (!pending.renameObject.isEmpty() && m_viewport->Selection() >= 0) {
            std::string scene;
            const int index = m_viewport->Selection();
            if (m_viewport->SceneBytes(&scene)) {
                const auto edited = ruby::native_scene::editObjectIdentity(
                    QByteArray::fromStdString(scene), index, &pending.renameObject, nullptr);
                if (!edited.isEmpty()) {
                    reloadScene(edited, errorMsg);
                    if (errorMsg.isEmpty()) m_viewport->SetSelection(index);
                }
            }
        }
        applyTerrain(pending, errorMsg);
        // 2. Scene save
        if (pending.hasSaveScene && !pending.savePath.isEmpty()) {
            if (!m_viewport->SaveScene(pending.savePath.toStdString())) {
                errorMsg = QStringLiteral("Failed to save scene: %1").arg(pending.savePath);
            } else {
                savedPath = pending.savePath;
            }
        }

    }

    void applyTerrain(const RubyQuickViewport::PendingState& pending, QString& error) {
        using Action = RubyQuickViewport::TerrainAction;
        if (pending.terrainAction == Action::None)
            return;
        if (pending.terrainAction == Action::Discard) {
            m_session->ClearGroundMeshPreview();
            m_terrain = {};
            m_liveTerrain.clear();
            return;
        }
        if (pending.terrainAction == Action::Begin) {
            m_terrainIndex = m_viewport->Selection();
            m_terrainHandle = m_session->ObjectAt(static_cast<std::size_t>(std::max(0, m_terrainIndex)));
            std::string document;
            if (m_terrainIndex < 0 || m_viewport->IsSimulating() || !m_viewport->SceneBytes(&document))
                return;
            m_inheritedTerrain.clear();
            Caver::Proto::ObjectTemplate definition;
            const auto name = m_viewport->ObjectTemplatePath(m_terrainIndex);
            if (!name.empty() && definition.ParseFromString(m_viewport->TemplateBytes(name))) {
                for (const auto& component : definition.object().component())
                    m_inheritedTerrain.append(QByteArray::fromStdString(component.SerializeAsString()));
            }
            m_terrain = ruby::native_scene::terrainOutline(QByteArray::fromStdString(document),
                                                          m_terrainIndex, m_inheritedTerrain);
            m_terrainPublished = m_terrain.vertices;
            m_liveTerrain = m_terrain.vertices;
            m_terrainOpened = !m_terrainPublished.isEmpty();
            if (!m_terrainOpened)
                error = QStringLiteral("This object has no editable terrain outline.");
            return;
        }
        if (m_terrain.vertices.isEmpty() || !m_session->FindObject(m_terrainHandle)) {
            error = QStringLiteral("The terrain changed while this edit was open.");
            return;
        }
        const bool apply = pending.terrainAction == Action::Apply;
        m_liveTerrain = pending.terrainVertices;
        QByteArray baked;
        m_session->WithSceneAssets([&] {
            if (!apply) {
                baked = ruby::native_scene::previewTerrain(m_terrain.source, pending.terrainVertices,
                                                          pending.terrainGenerator, &error);
                if (!baked.isEmpty() && !m_session->SetGroundMeshPreview(
                    m_terrainHandle, baked.constData(), static_cast<std::size_t>(baked.size())))
                    baked.clear();
                return;
            }
            std::string document;
            if (m_viewport->SceneBytes(&document))
                baked = ruby::native_scene::regenerateTerrain(QByteArray::fromStdString(document),
                    m_terrainIndex, pending.terrainVertices, pending.terrainGenerator, error, m_inheritedTerrain);
        });
        if (baked.isEmpty()) {
            m_session->ClearGroundMeshPreview();
            m_terrainStatus = error.isEmpty() ? QStringLiteral("This generator declined the outline.") : error;
            if (apply && error.isEmpty()) error = m_terrainStatus;
            return;
        }
        m_terrainStatus = QString();
        if (apply) {
            reloadScene(baked, error);
            if (error.isEmpty()) {
                m_viewport->SetSelection(m_terrainIndex);
                m_terrainApplied = true;
                m_terrain = {};
                m_liveTerrain.clear();
            }
        }
    }

    void prepareSnapshot(QString errorMsg, QString savedPath, QStringList placedNames, QString completedLoad) {
        const int count = static_cast<int>(m_viewport->ObjectCount());
        const int curSel = m_viewport->Selection();
        QVector3D selPos(0.0f, 0.0f, 0.0f);
        QVector3D selRot;
        float selScale = 1.0f;

        Caver::Editor::ObjectTransform xf;
        if (curSel >= 0 && m_viewport->GetSelectedTransform(&xf)) {
            selPos = QVector3D(xf.position.x, xf.position.y, xf.position.z);
            selRot = QVector3D(0.0f, 0.0f, xf.rotation);
            if (xf.hasOrientation3D) {
                const auto& q = xf.orientation;
                selRot = QQuaternion(q.w, q.x, q.y, q.z).toEulerAngles();
            }
            selScale = xf.scale;
        }

        const auto camState = m_viewport->GetCameraState();
        const QVector3D camPos(camState.pivot.x, camState.pivot.y, camState.pivot.z);

        QVector<TapEvent> taps;
        Caver::Editor::EditorViewportTouch::Tap tap;
        while (m_viewport->TakeTap(&tap)) {
            taps.push_back({tap.index, tap.doubleTap});
        }

        QVector<SceneObjectItem> items;
        const bool modelChanged = m_sceneDirtyModel;
        if (modelChanged) {
            items.reserve(count);
            for (int i = 0; i < count; ++i) {
                SceneObjectItem entry;
                const std::string name = m_viewport->ObjectName(i);
                entry.name = name.empty()
                    ? QStringLiteral("Object %1").arg(i)
                    : QString::fromStdString(name);
                entry.templateName = QString::fromStdString(
                    m_viewport->ObjectTemplatePath(i));
                entry.hidden = m_viewport->IsObjectHidden(i);
                items.push_back(entry);
            }
            m_sceneDirtyModel = false;
        }

        const bool gameView = m_viewport->IsGameView();
        const bool canUndo = m_viewport->CanUndo();
        const bool canRedo = m_viewport->CanRedo();
        const bool dirty = m_viewport->IsDirty();
        const bool playing = m_viewport->IsPlaying();
        const bool simulating = m_viewport->IsSimulating();
        auto* selected = curSel >= 0 ? m_session->FindObject(m_session->ObjectAt(curSel)) : nullptr;
        const bool terrainAvailable = selected && !simulating &&
            selected->ComponentWithInterface(Caver::GroundPolygonComponent::Interface()) &&
            selected->ComponentWithInterface(Caver::GroundMeshGeneratorComponent::Interface());
        const bool terrainOpened = std::exchange(m_terrainOpened, false);
        const bool terrainApplied = std::exchange(m_terrainApplied, false);
        const auto terrainVertices = std::exchange(m_terrainPublished, {});
        const auto terrainStatus = m_terrainStatus;
        QVariantList handles;
        for (qsizetype i = 0; i < m_liveTerrain.size(); ++i) {
            const auto& vertex = m_liveTerrain[i];
            Caver::Vector2 point;
            if (m_viewport->ProjectObjectPoint(m_terrainIndex,
                {float(vertex.position.x()), float(vertex.position.y()), vertex.frontDepth}, point)) {
                Caver::Vector2 xAxis, yAxis;
                const auto x = float(vertex.position.x()), y = float(vertex.position.y());
                QVariantMap handle{{"index", i}, {"x", point.x}, {"y", point.y}};
                if (m_viewport->ProjectObjectPoint(m_terrainIndex, {x + 1, y, vertex.frontDepth}, xAxis) &&
                    m_viewport->ProjectObjectPoint(m_terrainIndex, {x, y + 1, vertex.frontDepth}, yAxis)) {
                    handle.insert("xx", xAxis.x - point.x);
                    handle.insert("xy", xAxis.y - point.y);
                    handle.insert("yx", yAxis.x - point.x);
                    handle.insert("yy", yAxis.y - point.y);
                }
                handles.append(handle);
            }
        }
        const int meshes = m_meshes, vertices = m_vertices, triangles = m_triangles;
        m_publish = [=, items = std::move(items), taps = std::move(taps)](RubyQuickViewport* vp) mutable {
            vp->applyRenderState(count, curSel, selPos, selRot, selScale,
                                 camPos, camState.yawDeg, camState.pitchDeg, camState.distance,
                                 gameView, canUndo, canRedo, dirty, playing, simulating,
                                 std::move(items), modelChanged, taps, errorMsg, savedPath);
            vp->publishTerrain(terrainAvailable, terrainOpened, terrainApplied, terrainVertices, terrainStatus);
            vp->publishMeshHandles(handles);
            if (!completedLoad.isEmpty())
                vp->finishSceneLoad(completedLoad, errorMsg, meshes, vertices, triangles);
            for (const auto& name : placedNames)
                emit vp->objectPlaced(name);
        };
    }

    float prepareFrame(const QSize& size, bool clampDelta = true) {
        float dt = static_cast<float>(m_timer.nsecsElapsed()) * 1e-9f;
        m_timer.restart();
        dt = clampDelta ? std::clamp(dt, 0.001f, 0.1f) : std::max(dt, 0.001f);

        m_viewport->Resize(size.width(), size.height());
        m_viewport->SetContextTask([this] {
            auto frames = std::move(m_pendingFrames);
            m_pendingFrames.clear();
            QString errorMsg;
            QString savedPath;
            QStringList placedNames;
            QString completedLoad;
            for (const auto& pending : frames)
                applyCommands(pending, errorMsg, savedPath, placedNames, completedLoad);
            prepareSnapshot(std::move(errorMsg), std::move(savedPath), std::move(placedNames),
                            std::move(completedLoad));
        });
        return dt;
    }

    void renderGL(QOpenGLFramebufferObject& fbo) {
        if (!m_initialized)
            return;
        const float dt = prepareFrame(fbo.size());
        QQuickOpenGLUtils::resetOpenGLState();
        m_viewport->Render(fbo.handle(), dt);
        QQuickOpenGLUtils::resetOpenGLState();
    }

#ifdef CAVER_VULKAN
    bool initializeVulkan(QQuickWindow* window, const QSize& size) {
        auto* renderer = window->rendererInterface();
        auto* instance = window->vulkanInstance();
        const auto resource = [window, renderer](QSGRendererInterface::Resource id) {
            return renderer->getResource(window, id);
        };
        auto* physical = static_cast<VkPhysicalDevice*>(resource(QSGRendererInterface::PhysicalDeviceResource));
        auto* device = static_cast<VkDevice*>(resource(QSGRendererInterface::DeviceResource));
        auto* queue = static_cast<VkQueue*>(resource(QSGRendererInterface::CommandQueueResource));
        auto* family = static_cast<uint32_t*>(resource(QSGRendererInterface::GraphicsQueueFamilyIndexResource));
        if (!instance || !physical || !device || !queue || !family)
            return false;
        auto* context = m_viewport->InitializeVulkan();
        m_initialized = Caver::VulkanBackendInitHosted(context, instance->vkInstance(), *physical,
            *device, *queue, *family, size.width(), size.height(), false);
        if (!m_initialized)
            m_viewport->Release();
        return m_initialized;
    }

    Caver::RenderingContext* context() const { return m_viewport->Context(); }
    void releaseVulkan() {
        m_viewport->Release();
        m_initialized = false;
        m_sceneDirtyModel = true;
        m_publish = {};
        m_timer.restart();
    }

    bool renderVulkan(const QSize& size, float renderScale, float displayPixelRatio) {
        m_renderScale = renderScale;
        m_viewport->SetDevicePixelRatio(displayPixelRatio * renderScale);
        const float delta = prepareFrame(size, false);
        Caver::VulkanBackendSetEditorLighting(context(),
            m_viewport->IsSimulating() ? 0 : m_lightingMode, m_viewport->GetCameraState().distance);
        return m_viewport->RenderVulkan(delta);
    }

#endif
    bool needsContinuousRendering() const { return m_viewport->NeedsContinuousRendering(); }

    QString placeObject(const RubyQuickViewport::Placement& placement) {
        using Kind = RubyQuickViewport::PlacementKind;
        const bool model = placement.kind == Kind::Model;
        const int index = static_cast<int>(m_viewport->ObjectCount());
        std::string original;
        if (m_viewport->IsSimulating() || !m_viewport->SceneBytes(&original))
            return {};
        const auto sceneBytes = QByteArray::fromStdString(original);
        const auto pivot = m_viewport->GetCameraState().pivot;
        const QString base = model ? QFileInfo(placement.key).completeBaseName()
                                  : (placement.key == "Empty" ? QStringLiteral("Object") : placement.key);
        QSet<QString> names;
        for (int i = 0; i < index; ++i)
            names.insert(QString::fromStdString(m_viewport->ObjectName(i)));
        QString name = base;
        for (int suffix = 2; names.contains(name); ++suffix)
            name = base + QStringLiteral("_") + QString::number(suffix);

        QByteArray single;
        QByteArray edited;
        if (model) {
            const QFileInfo file(QDir(m_resourcesDirectory).filePath(placement.key));
            if (!file.isFile()) return {};
            av::SceneData document;
            document.objects.push_back(av::scene_build_model_object(
                file.completeBaseName().toStdString(), name.toStdString()));
            single = QByteArray::fromStdString(av::scene_serialize(document));
        } else if (placement.kind == Kind::Primitive) {
            single = ruby::native_scene::makePrimitive(placement.key, name);
        } else {
            QFile source(QDir(m_resourcesDirectory).filePath(placement.library + ".scl"));
            const auto definition = source.open(QIODevice::ReadOnly)
                ? ruby::native_scene::serializedTemplate(source.readAll(), placement.key) : QByteArray{};
            if (definition.isEmpty()) return {};
            Caver::Proto::Scene document;
            auto* object = document.add_object();
            object->set_identifier(name.toStdString());
            object->set_template_name(placement.key.toStdString());
            const auto existing = m_viewport->TemplateBytes(placement.key.toStdString());
            if (existing.empty())
                document.mutable_object_library()->add_imported_library(placement.library.toStdString());
            single = QByteArray::fromStdString(document.SerializeAsString());
            if (!existing.empty() && QByteArray::fromStdString(existing) != definition) {
                const auto clipboard = ruby::native_scene::copyObjects(
                    single, {0}, {{placement.key, definition}});
                int addedCount = 0;
                const auto resolveDefinition = [this](const QString& templateName) {
                    return QByteArray::fromStdString(m_viewport->TemplateBytes(templateName.toStdString()));
                };
                edited = ruby::native_scene::pasteObjects(sceneBytes, clipboard,
                    QVector3D(pivot.x, pivot.y, pivot.z), resolveDefinition, addedCount);
                if (addedCount != 1) return {};
            }
        }

        if (edited.isEmpty()) {
            edited = ruby::native_scene::appendObject(
                sceneBytes, single, name, pivot.x, pivot.y, pivot.z);
        }
        if (edited.isEmpty() ||
            !m_viewport->ReloadSceneBytes(edited.constData(), static_cast<std::size_t>(edited.size()),
                                          model ? index : -1))
            return {};
        m_viewport->SetSelection(index);
        m_sceneDirtyModel = true;
        return name;
    }

    void reloadScene(const QByteArray& bytes, QString& errorMsg) {
        if (!m_viewport->ReloadSceneBytes(bytes.constData(), static_cast<std::size_t>(bytes.size()))) {
            errorMsg = QStringLiteral("Could not apply the scene edit.");
            return;
        }
        m_sceneDirtyModel = true;
    }

private:
    std::unique_ptr<Caver::Editor::EditorSession> m_session;
    std::unique_ptr<Caver::Editor::EditorViewportTouch> m_viewport;
    QElapsedTimer m_timer;
    int m_lightingMode = 0;
    int m_meshes = 0, m_vertices = 0, m_triangles = 0;
    float m_renderScale = 1.f;
    Caver::Editor::ObjectHandle m_terrainHandle{};
    int m_terrainIndex = -1;
    ruby::native_scene::TerrainOutline m_terrain;
    QList<QByteArray> m_inheritedTerrain;
    QList<ruby::native_scene::TerrainVertex> m_terrainPublished;
    QList<ruby::native_scene::TerrainVertex> m_liveTerrain;
    bool m_terrainOpened = false;
    bool m_terrainApplied = false;
    QString m_terrainStatus;
    bool m_initialized = false;
    bool m_sceneDirtyModel = false;
    QString m_resourcesDirectory;
    std::vector<RubyQuickViewport::PendingState> m_pendingFrames;
    std::function<void(RubyQuickViewport*)> m_publish;
};
class RubyQuickViewportRenderer final : public QQuickFramebufferObject::Renderer {
    QOpenGLFramebufferObject* createFramebufferObject(const QSize& size) override {
        QOpenGLFramebufferObjectFormat format;
        format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
        return new QOpenGLFramebufferObject(size, format);
    }
    void synchronize(QQuickFramebufferObject* item) override {
        m_item = static_cast<RubyQuickViewport*>(item);
        m_session.initialize();
        m_session.synchronize(m_item);
    }
    void render() override {
        if (auto* fbo = framebufferObject())
            m_session.renderGL(*fbo);
        if (m_item) m_session.publishPending(m_item);
        if (m_session.needsContinuousRendering())
            update();
    }

    QPointer<RubyQuickViewport> m_item;
    RubyTouchRenderSession m_session;
};

#ifdef CAVER_VULKAN
class RubyVulkanViewportNode final : public QSGNode {
public:
    RubyVulkanViewportNode(std::shared_ptr<RubyTouchRenderSession> renderSession, RubyQuickViewport* viewport)
        : session(std::move(renderSession)), item(viewport) {
        setFlag(UsePreprocess, true);
    }

    ~RubyVulkanViewportNode() override {
        Caver::VulkanBackendWaitIdle(session->context());
        delete textureNode;
        session->releaseVulkan();
    }

    void preprocess() override {
        if (!renderPending || failed || !item)
            return;
        renderPending = false;
        // Qt has released the GUI thread after synchronization. Scene decoding
        // and GPU uploads can run here while Qt continues handling input.
        const bool rendered = session->renderVulkan(size, renderScale, displayPixelRatio);
        session->publishPending(item);
        if (!Caver::VulkanBackendHostedImage(session->context())) {
            failed = true;
            reportError(QStringLiteral("The ReCaver Vulkan viewport stopped submitting frames."));
            return;
        }
        if (!rendered || session->needsContinuousRendering()) {
            const auto viewport = item;
            QMetaObject::invokeMethod(viewport, [viewport] {
                if (viewport) viewport->update();
            }, Qt::QueuedConnection);
        }
    }

    std::shared_ptr<RubyTouchRenderSession> session;
    QPointer<RubyQuickViewport> item;
    std::function<void(const QString&)> reportError;
    QSGSimpleTextureNode* textureNode = nullptr;
    QSize size;
    float renderScale = 1.f;
    float displayPixelRatio = 1.f;
    bool failed = false;
    bool renderPending = false;
};

QSGNode* RubyQuickViewport::updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData* data) {
    auto* host = window();
    if (host->rendererInterface()->graphicsApi() != QSGRendererInterface::Vulkan)
        return QQuickFramebufferObject::updatePaintNode(oldNode, data);

    const auto pixelRatio = host->effectiveDevicePixelRatio();
    const QSize displaySize = (boundingRect().size() * pixelRatio).toSize();
    // Qt still composites at display resolution. Cap the 3D target so MSAA
    // does not multiply full-resolution buffer traffic on high-density phones.
    constexpr qreal pixelBudget = 1000000;
    const qreal area = qreal(displaySize.width()) * displaySize.height();
    const auto scale = area > pixelBudget ? std::sqrt(pixelBudget / area) : 1.0;
    const QSize size = displaySize * scale;
    // Qt can sync an item during the portrait-to-landscape stack transition.
    if (size.isEmpty())
        return oldNode;

    auto* node = static_cast<RubyVulkanViewportNode*>(oldNode);
    const auto reportError = [this](const QString& message) {
        qWarning().noquote() << message;
        QMetaObject::invokeMethod(this, [this, message] {
            m_lastError = message;
            emit lastErrorChanged();
            if (m_isSceneLoading) {
                m_isSceneLoading = false;
                emit isSceneLoadingChanged();
            }
        }, Qt::QueuedConnection);
    };
    if (!node) {
        if (!m_vulkanSession)
            m_vulkanSession = std::make_shared<RubyTouchRenderSession>();
        node = new RubyVulkanViewportNode(m_vulkanSession, this);
        node->reportError = reportError;
        node->size = size;
        node->failed = !node->session->initializeVulkan(host, size);
        if (node->failed)
            reportError(QStringLiteral("Could not start the ReCaver Vulkan viewport."));
        else
            qInfo("Ruby Touch ReCaver Vulkan viewport initialized at %dx%d", size.width(), size.height());
    }
    if (node->failed)
        return node;

    auto* context = node->session->context();
    if (size != node->size) {
        Caver::VulkanBackendWaitIdle(context);
        delete std::exchange(node->textureNode, nullptr);
        if (!Caver::VulkanBackendResize(context, size.width(), size.height())) {
            node->failed = true;
            reportError(QStringLiteral("Could not resize the ReCaver Vulkan viewport."));
            return node;
        }
        node->size = size;
    }

    if (!node->textureNode) {
        const VkImage image = Caver::VulkanBackendHostedImage(context);
        auto* texture = QNativeInterface::QSGVulkanTexture::fromNative(
            image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, host, size);
        if (!texture) {
            node->failed = true;
            reportError(QStringLiteral("Qt could not sample the ReCaver Vulkan viewport."));
            return node;
        }
        node->textureNode = new QSGSimpleTextureNode();
        node->textureNode->setOwnsTexture(true);
        node->textureNode->setTexture(texture);
        node->textureNode->setFiltering(QSGTexture::Linear);
        node->appendChildNode(node->textureNode);
    }
    node->textureNode->setRect(boundingRect());
    node->renderScale = static_cast<float>(scale);
    node->displayPixelRatio = static_cast<float>(pixelRatio);
    node->session->synchronize(this);
    node->renderPending = true;
    return node;
}
#endif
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
    setLightingMode(QSettings().value(QStringLiteral("viewport/lighting"), 0).toInt());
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

bool RubyQuickViewport::supportsLightingModes() const {
    return QQuickWindow::graphicsApi() == QSGRendererInterface::Vulkan;
}

void RubyQuickViewport::setLightingMode(int mode) {
    if (mode < 0 || mode > 2 || mode == m_lightingMode)
        return;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.lightingMode = mode;
    }
    m_lightingMode = mode;
    QSettings().setValue(QStringLiteral("viewport/lighting"), mode);
    emit lightingModeChanged();
    update();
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

bool RubyQuickViewport::startDocumentLoad(const QString& path, bool model) {
    const auto serial = ++m_loadSerial;
    m_filePath = path;
    m_hasModel = model;
    m_modelName = QFileInfo(path).fileName();
    m_lastError.clear();
    m_dirty = false;
    m_isSceneLoading = true;
    m_loadingProgress = 0.0f;
    m_loadingStatus = tr("Reading %1…").arg(m_modelName);
    emit lastErrorChanged();
    emit dirtyChanged();
    emit isSceneLoadingChanged();
    emit loadingProgressChanged();
    emit loadingStatusChanged();

    const QPointer<RubyQuickViewport> item(this);
    QThreadPool::globalInstance()->start([item, path, model, serial] {
        const QFileInfo file(path);
        QString resources = model ? file.absolutePath() : swordigoResourceRoot(file.absoluteDir());
        if (resources.isEmpty()) {
            QDir directory = file.dir();
            if (directory.dirName().compare(QStringLiteral("scenes"), Qt::CaseInsensitive) == 0)
                directory.cdUp();
            resources = directory.absolutePath();
        }
        QByteArray document;
        QString error;
        if (!file.isFile()) {
            error = tr("File not found: %1").arg(file.fileName());
        } else if (model) {
            const QString suffix = file.suffix().toLower();
            if (suffix != "pod" && suffix != "glb") {
                error = tr("The model viewer supports POD and GLB. Convert this model before opening it.");
            } else {
                av::SceneData preview;
                preview.objects.push_back(av::scene_build_model_object(
                    file.fileName().toStdString(), file.completeBaseName().toStdString()));
                document = QByteArray::fromStdString(av::scene_serialize(preview));
            }
        } else {
            QFile input(path);
            if (input.open(QIODevice::ReadOnly) && input.size() <= 64 * 1024 * 1024)
                document = input.readAll();
            if (document.isEmpty()) error = tr("Could not read scene: %1").arg(file.fileName());
        }
        // The application owns the dispatch target even if the page was closed.
        QMetaObject::invokeMethod(QCoreApplication::instance(),
            [item, path, model, serial, resources, document = std::move(document), error] {
                if (!item || serial != item->m_loadSerial) return;
                if (!error.isEmpty()) {
                    item->m_lastError = error;
                    emit item->lastErrorChanged();
                    item->finishSceneLoad(path, error, 0, 0, 0);
                    return;
                }
                item->m_resourcesDirectory = resources;
                item->m_loadingStatus = tr("Preparing geometry and textures…");
                emit item->loadingStatusChanged();
                {
                    std::lock_guard<std::mutex> lock(item->m_mutex);
                    item->m_pending.scenePath = path;
                    item->m_pending.resDir = resources;
                    item->m_pending.document = document;
                    item->m_pending.modelPreview = model;
                    item->m_pending.hasSceneLoad = true;
                }
                item->update();
            }, Qt::QueuedConnection);
    });
    return true;
}

bool RubyQuickViewport::loadScene(const QString& path) { return startDocumentLoad(path, false); }
void RubyQuickViewport::loadSceneAsync(const QString& path) { loadScene(path); }
bool RubyQuickViewport::loadModel(const QString& path) { return startDocumentLoad(path, true); }

void RubyQuickViewport::finishSceneLoad(const QString& path, const QString& error, int meshes,
                                      int vertices, int triangles) {
    if (path != m_filePath) return;
    m_meshCount = meshes;
    m_vertexCount = vertices;
    m_triangleCount = triangles;
    m_isSceneLoading = false;
    m_loadingProgress = error.isEmpty() ? 1.0f : 0.0f;
    emit isSceneLoadingChanged();
    emit loadingProgressChanged();
    if (error.isEmpty()) {
        if (m_hasModel) emit modelLoaded();
        else emit sceneLoaded();
    }
}

bool RubyQuickViewport::saveScene() {
    if (m_filePath.isEmpty() || m_hasModel || m_isSceneLoading) return false;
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

void RubyQuickViewport::setGameControl(int button, bool pressed) {
    if (button < 1 || button > 3) return;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.gameControls.push_back({button, pressed});
    }
    update();
}

void RubyQuickViewport::selectObject(int index) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.selection = index;
        m_pending.hasSelection = true;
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
    update();
}

void RubyQuickViewport::deleteObject(int index) {
    if (index < 0) return;
    std::lock_guard<std::mutex> lock(m_mutex);
    m_pending.hasDelete = true;
    m_pending.deleteIndex = index;
    update();
}

void RubyQuickViewport::deleteCurrentObject() {
    deleteObject(m_selectedObject);
}

void RubyQuickViewport::duplicateObject(int index) {
    if (index < 0) return;
    std::lock_guard<std::mutex> lock(m_mutex);
    m_pending.hasDuplicate = true;
    m_pending.duplicateIndex = index;
    update();
}

void RubyQuickViewport::toggleObjectVisibility(int index) {
    const QModelIndex mi = m_objectModel.index(index, 0);
    if (!mi.isValid()) return;
    const bool hidden = !mi.data(RubyObjectListModel::HiddenRole).toBool();
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.hasVisibility = true;
        m_pending.visibilityIndex = index;
        m_pending.visibilityHidden = hidden;
    }
    update();
}

QVariantMap RubyQuickViewport::getSelectedObjectData() const {
    QVariantMap map;
    const QModelIndex mi = m_objectModel.index(m_selectedObject, 0);
    if (mi.isValid()) {
        map[QStringLiteral("name")] = mi.data(RubyObjectListModel::NameRole);
        map[QStringLiteral("template")] = mi.data(RubyObjectListModel::TemplateRole);
    }
    map[QStringLiteral("index")] = m_selectedObject;
    map[QStringLiteral("x")] = m_selectedPos.x();
    map[QStringLiteral("y")] = m_selectedPos.y();
    map[QStringLiteral("z")] = m_selectedPos.z();
    map[QStringLiteral("rot")] = m_selectedRot.z();
    map[QStringLiteral("rotX")] = m_selectedRot.x();
    map[QStringLiteral("rotY")] = m_selectedRot.y();
    map[QStringLiteral("rotZ")] = m_selectedRot.z();
    map[QStringLiteral("scale")] = m_selectedScale;
    map[QStringLiteral("isGroundMesh")] = m_canMeshEdit;
    return map;
}

void RubyQuickViewport::setObjectName(const QString& name) {
    if (m_isSimulating || m_selectedObject < 0 || name.trimmed().isEmpty() ||
        getSelectedObjectData().value(QStringLiteral("name")).toString() == name.trimmed())
        return;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.renameObject = name.trimmed();
    }
    update();
}

void RubyQuickViewport::applyTransform(float x, float y, float z, float rx, float ry, float rz, float scale) {
    if (m_isSimulating || m_selectedObject < 0 || !std::isfinite(x) || !std::isfinite(y) ||
        !std::isfinite(z) || !std::isfinite(rx) || !std::isfinite(ry) || !std::isfinite(rz) ||
        !std::isfinite(scale) || scale <= 0)
        return;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.hasTransform = true;
        m_pending.transformPosition = {x, y, z};
        m_pending.transformRotation = {rx, ry, rz};
        m_pending.transformScale = scale;
    }
    update();
}

void RubyQuickViewport::nudgeSelectedCoord(int axis, float delta) {
    if (m_meshEditActive && m_terrainVertex >= 0) {
        if (axis == 0) m_terrainVertices[m_terrainVertex].position.rx() += delta;
        if (axis == 1) m_terrainVertices[m_terrainVertex].position.ry() += delta;
        if (axis == 2) {
            adjustMeshEditZ(delta);
            return;
        }
        refreshMeshEditPreview();
        return;
    }
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (axis == 0)      m_pending.nudgeX += delta;
        else if (axis == 1) m_pending.nudgeY += delta;
        else if (axis == 2) m_pending.nudgeZ += delta;
    }
    update();
}

void RubyQuickViewport::dragSelected(float dx, float dy, float dz) {
    if (m_meshEditActive && m_terrainVertex >= 0) {
        m_terrainVertices[m_terrainVertex].position += QPointF(dx, dy);
        if (dz) adjustMeshEditZ(dz);
        else refreshMeshEditPreview();
        return;
    }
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

QVariantList RubyQuickViewport::getAvailableModels() const {
    QVariantList result;
    if (m_resourcesDirectory.isEmpty()) return result;
    const auto files = QDir(m_resourcesDirectory).entryInfoList(QDir::Files, QDir::Name | QDir::IgnoreCase);
    for (const auto& file : files) {
        const QString type = file.suffix().toLower();
        if (type == "pod" || type == "glb") {
            result.push_back(QVariantMap{{"name", file.completeBaseName()},
                                         {"fileName", file.fileName()},
                                         {"type", type.toUpper()}});
        }
    }
    return result;
}

QVariantList RubyQuickViewport::getAvailableLibraries() const {
    QVariantList result;
    if (m_resourcesDirectory.isEmpty()) return result;
    const auto files = QDir(m_resourcesDirectory).entryInfoList(QDir::Files, QDir::Name | QDir::IgnoreCase);
    for (const auto& file : files) {
        if (file.suffix() != "scl") continue;
        const auto name = file.completeBaseName();
        result.push_back(QVariantMap{{"name", name}, {"displayName", name}, {"path", name}});
    }
    return result;
}

QVariantList RubyQuickViewport::getTemplatesInLibrary(const QString& library) const {
    QVariantList result;
    if (m_resourcesDirectory.isEmpty() || library.isEmpty() || QFileInfo(library).fileName() != library)
        return result;
    QFile file(QDir(m_resourcesDirectory).filePath(library + ".scl"));
    if (!file.open(QIODevice::ReadOnly)) return result;
    const auto templates = ruby::native_scene::serializedTemplates(file.readAll());
    for (auto it = templates.begin(); it != templates.end(); ++it)
        result.push_back(QVariantMap{{"name", it.key()}, {"kind", tr("Template")}});
    return result;
}

bool RubyQuickViewport::queuePlacement(Placement placement) {
    if (m_filePath.isEmpty() || m_isSimulating || m_hasModel || m_isSceneLoading)
        return false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.placements.push_back(std::move(placement));
    }
    update();
    return true;
}

bool RubyQuickViewport::importModelObject(const QString& fileName) {
    const QFileInfo file(fileName);
    const auto type = file.suffix().toLower();
    return file.fileName() == fileName && (type == "pod" || type == "glb") &&
           queuePlacement({PlacementKind::Model, fileName, {}});
}

bool RubyQuickViewport::importTemplateObject(const QString& library, const QString& name) {
    return !library.isEmpty() && QFileInfo(library).fileName() == library && !name.isEmpty() &&
           queuePlacement({PlacementKind::Template, name, library});
}

bool RubyQuickViewport::importPrimitiveObject(const QString& kind) {
    if (kind != "Water" && kind != "SpawnPoint" && kind != "Portal" && kind != "Empty")
        return false;
    return queuePlacement({PlacementKind::Primitive, kind, {}});
}

bool RubyQuickViewport::placeCurrentObject(const QString& kind) {
    return importPrimitiveObject(kind.isEmpty() ? QStringLiteral("Empty") : kind);
}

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

void RubyQuickViewport::publishTerrain(bool available, bool opened, bool applied,
                                       QList<native_scene::TerrainVertex> vertices, const QString& status) {
    const bool changed = m_canMeshEdit != available || m_terrainStatus != status;
    m_canMeshEdit = available;
    m_terrainStatus = status;
    if (opened || applied) {
        m_meshEditActive = opened;
        m_terrainVertices = std::move(vertices);
        m_terrainVertex = opened ? 0 : -1;
        emit meshEditActiveChanged();
    }
    if (changed || opened || applied)
        emit meshEditVerticesChanged();
}

void RubyQuickViewport::queueTerrain(TerrainAction action) {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        // Save and navigation can share the same editor frame with an Apply.
        if (action == TerrainAction::Preview && m_pending.terrainAction == TerrainAction::Apply)
            return;
        m_pending.terrainAction = action;
        m_pending.terrainVertices = m_terrainVertices;
        m_pending.terrainGenerator = static_cast<int>(boulderx::ground_generator());
    }
    update();
}

void RubyQuickViewport::beginMeshEdit() {
    if (m_canMeshEdit && !m_meshEditActive)
        queueTerrain(TerrainAction::Begin);
}
void RubyQuickViewport::applyMeshEdit() {
    if (m_meshEditActive)
        queueTerrain(TerrainAction::Apply);
}
void RubyQuickViewport::discardMeshEdit() {
    if (!m_meshEditActive) return;
    queueTerrain(TerrainAction::Discard);
    publishTerrain(m_canMeshEdit, false, true, {}, {});
}
float RubyQuickViewport::meshEditZ() const {
    return m_terrainVertex >= 0 ? m_terrainVertices.at(m_terrainVertex).frontDepth : 0.f;
}
void RubyQuickViewport::adjustMeshEditZ(float delta) {
    if (m_terrainVertex < 0) return;
    if (boulderx::ground_generator() == boulderx::GroundGenerator::Zypher) {
        auto& vertex = m_terrainVertices[m_terrainVertex];
        vertex.frontDepth += delta;
        vertex.backDepth += delta;
    } else {
        for (auto& vertex : m_terrainVertices) {
            vertex.frontDepth += delta;
            vertex.backDepth += delta;
        }
    }
    refreshMeshEditPreview();
}
void RubyQuickViewport::insertMeshVertex(int index, float x, float y) {
    if (m_terrainVertex < 0) return;
    if (index < 0 || index >= m_terrainVertices.size()) index = m_terrainVertex;
    const auto a = m_terrainVertices.at(index);
    const auto b = m_terrainVertices.at((index + 1) % m_terrainVertices.size());
    const QPointF position = x || y ? QPointF(x, y) : (a.position + b.position) * 0.5;
    m_terrainVertices.insert(index + 1, {position, (a.frontDepth + b.frontDepth) * .5f,
                                         (a.backDepth + b.backDepth) * .5f});
    m_terrainVertex = index + 1;
    refreshMeshEditPreview();
}
void RubyQuickViewport::deleteMeshVertex(int index) {
    if (m_terrainVertices.size() <= 3) return;
    if (index < 0 || index >= m_terrainVertices.size()) index = m_terrainVertex;
    if (index < 0) return;
    m_terrainVertices.removeAt(index);
    m_terrainVertex = std::min(index, int(m_terrainVertices.size()) - 1);
    refreshMeshEditPreview();
}
void RubyQuickViewport::publishMeshHandles(QVariantList handles) {
    if (m_meshHandles == handles) return;
    m_meshHandles = std::move(handles);
    emit meshHandlesChanged();
}

void RubyQuickViewport::selectMeshVertex(int index) {
    if (!m_meshEditActive || index < 0 || index >= m_terrainVertices.size()) return;
    m_terrainVertex = index;
    emit meshEditVerticesChanged();
}

void RubyQuickViewport::selectNextMeshVertex() {
    if (m_terrainVertex < 0) return;
    m_terrainVertex = (m_terrainVertex + 1) % m_terrainVertices.size();
    emit meshEditVerticesChanged();
}
void RubyQuickViewport::selectPrevMeshVertex() {
    if (m_terrainVertex < 0) return;
    m_terrainVertex = (m_terrainVertex + m_terrainVertices.size() - 1) % m_terrainVertices.size();
    emit meshEditVerticesChanged();
}
void RubyQuickViewport::refreshMeshEditPreview() {
    if (!m_meshEditActive) return;
    queueTerrain(TerrainAction::Preview);
    emit meshEditVerticesChanged();
}
bool RubyQuickViewport::hasGroundRelief() const {
    if (m_terrainVertices.isEmpty()) return false;
    const auto first = m_terrainVertices.front();
    return std::any_of(m_terrainVertices.begin(), m_terrainVertices.end(), [&](const auto& vertex) {
        return std::fabs(vertex.frontDepth - first.frontDepth) > .001f ||
               std::fabs(vertex.backDepth - first.backDepth) > .001f;
    });
}
void RubyQuickViewport::clearGroundRelief() {
    if (m_terrainVertex < 0) return;
    const auto base = m_terrainVertices.at(m_terrainVertex);
    for (auto& vertex : m_terrainVertices) {
        vertex.frontDepth = base.frontDepth;
        vertex.backDepth = base.backDepth;
    }
    refreshMeshEditPreview();
}
void RubyQuickViewport::randomiseGroundRelief(int seed, float amplitude, float frequency) {
    if (m_terrainVertex < 0 || boulderx::ground_generator() != boulderx::GroundGenerator::Zypher) return;
    m_terrainSeed = seed < 0 ? int(QRandomGenerator::global()->generate() & 0x7fffffffu) : seed;
    std::vector<boulderx::Node> nodes;
    for (const auto& vertex : m_terrainVertices)
        nodes.push_back({vertex.position.x(), vertex.position.y(), vertex.frontDepth, vertex.backDepth});
    const auto baseline = m_terrainVertices.at(m_terrainVertex);
    const float strength = amplitude < 0.f ? 1.f : std::clamp(amplitude, 0.f, 1.f);
    Q_UNUSED(frequency)
    boulderx::randomise_node_depths(nodes, std::fabs(baseline.frontDepth), std::fabs(baseline.backDepth),
                                   m_terrainSeed);
    for (int i = 0; i < m_terrainVertices.size(); ++i) {
        m_terrainVertices[i].frontDepth += strength * (nodes[i].front_depth - m_terrainVertices[i].frontDepth);
        m_terrainVertices[i].backDepth += strength * (nodes[i].back_depth - m_terrainVertices[i].backDepth);
    }
    refreshMeshEditPreview();
}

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
    if (event->type() == QEvent::TouchCancel) {
        touchUngrabEvent();
        event->accept();
        return;
    }

    const float dpr = window() ? float(window()->effectiveDevicePixelRatio()) : 1.0f;
    bool forwarded = false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.pixelRatio = dpr;
        for (const QEventPoint& point : event->points()) {
            const QPointF pos = point.position();
            const auto action = point.state();
            if (action == QEventPoint::Pressed && !isPointExcluded(pos)) {
                m_activeTouchIds.insert(point.id());

                m_pending.touches.push_back({TouchActionType::Begin, point.id(),
                                             float(pos.x()) * dpr, float(pos.y()) * dpr});
                forwarded = true;
            } else if (m_activeTouchIds.contains(point.id())) {

                if (action == QEventPoint::Updated) {
                    m_pending.touches.push_back({TouchActionType::Move, point.id(),
                                                 float(pos.x()) * dpr, float(pos.y()) * dpr});
                } else if (action == QEventPoint::Released) {
                    m_activeTouchIds.remove(point.id());
                    m_pending.touches.push_back({TouchActionType::End, point.id(), 0, 0});
                }
                forwarded = true;
            }
        }
    }
    event->setAccepted(forwarded);
    if (forwarded) update();
}

void RubyQuickViewport::touchUngrabEvent() {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_activeTouchIds.clear();
        m_pending.touches.push_back({TouchActionType::Cancel, 0, 0, 0});
    }
    update();
}

void RubyQuickViewport::mouseUngrabEvent() {
    if (!m_mouseDragging) return;
    m_mouseDragging = false;
    touchUngrabEvent();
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
    const QVector3D& selPos, const QVector3D& selRot, float selScale,
    const QVector3D& camPos, float camYaw, float camPitch,
    float camDistance, bool isGameView,
    bool canUndo, bool canRedo, bool dirty,
    bool isPlaying, bool isSimulating,
    QVector<SceneObjectItem> items,
    bool modelChanged,
    const QVector<TapEvent>& taps,
    const QString& errorMsg,
    const QString& savedPath) {
    if (m_objectCount != objectCount) {
        m_objectCount = objectCount;
        emit objectCountChanged();
    }
    if (modelChanged) {
        // Replace even when the list is empty: deleting the last object has to
        // empty the outliner too.
        m_objectModel.setObjects(std::move(items));
        emit objectListChanged();
    }
    if (m_selectedObject != selection) {
        m_selectedObject = selection;
        emit selectedObjectChanged();
    }
    if (m_selectedPos != selPos || m_selectedRot != selRot || m_selectedScale != selScale) {
        m_selectedPos = selPos;
        m_selectedRot = selRot;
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
    if (!errorMsg.isEmpty()) {
        m_lastError = errorMsg;
        emit lastErrorChanged();
    }
    if (!savedPath.isEmpty()) {
        emit sceneSaved(savedPath);
    }
    // Taps last: the studio reacts to them by re-reading the selection above.
    for (const TapEvent& tap : taps) {
        emit objectTapped(tap.index, tap.doubleTap);
    }
}

} // namespace ruby::android
