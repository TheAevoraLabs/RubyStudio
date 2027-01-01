#include "ruby_recaver_viewport.h"
#include "recaver_scene_bridge.h"

#include "ruby/editor/native_scene_tools.h"
#include "tools/scene_loader.h"

#include <QColor>
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QEventPoint>
#include <QFile>
#include <QFileInfo>
#include <QLineF>
#include <QMetaObject>
#include <QMouseEvent>
#include <QMutexLocker>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFramebufferObjectFormat>
#include <QPointer>
#include <QQuaternion>
#include <QQuickOpenGLUtils>
#include <QQuickWindow>
#include <QSet>
#include <QSettings>
#include <QTouchEvent>

#ifndef BOOST_NO_AUTO_PTR
#define BOOST_NO_AUTO_PTR
#endif
#ifndef BOOST_NO_CXX98_FUNCTION_BASE
#define BOOST_NO_CXX98_FUNCTION_BASE
#endif
#include "caver/component/GroundMeshGeneratorComponent.h"
#include "caver/component/GroundPolygonComponent.h"
#include "caver/component/ModelComponent.h"
#include "caver/component/WaterMeshComponent.h"
#include "caver/core/BuildInfo.h"
#include "caver/editor/EditorSession.h"
#include "caver/editor/EditorViewportTouch.h"
#include "caver/editor/ViewportLighting.h"
#include "caver/model/Mesh.h"
#include "caver/model/Model.h"
#include "caver/proto/Scene.pb.h"
#include "caver/scene/SceneObject.h"

#ifdef CAVER_VULKAN
#include <QSGSimpleTextureNode>
#include <QSGTexture>
#include <QVulkanInstance>
#pragma push_macro("slots")
#undef slots
#include "caver/render/vulkan/VulkanBackend.h"
#pragma pop_macro("slots")
#endif

#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>

namespace ruby::android {

namespace {

constexpr const char* kLightingSettingKey = "ruby_mobile/lighting_mode";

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

Caver::Editor::GizmoMode mapGizmoMode(int qmlMode) {
    switch (qmlMode) {
    case 2:  return Caver::Editor::GizmoMode::Rotate;
    case 3:  return Caver::Editor::GizmoMode::Scale;
    case 0:
    case 1:
    default: return Caver::Editor::GizmoMode::Translate;
    }
}

QByteArray buildWaterSceneTemplate(float x, float y, float width, float height, const QString& preset) {
    QColor front(0x28, 0x82, 0xB8, 0xB8);
    QColor surf(0x74, 0xD4, 0xFF, 0xE6);
    if (preset == QLatin1String("emerald")) {
        front = QColor(0x1E, 0x7A, 0x62, 0xB8);
        surf = QColor(0x64, 0xE2, 0xBE, 0xE6);
    } else if (preset == QLatin1String("lava")) {
        front = QColor(0xC8, 0x3C, 0x10, 0xD8);
        surf = QColor(0xFF, 0xA8, 0x20, 0xFF);
    } else if (preset == QLatin1String("poison")) {
        front = QColor(0x4C, 0x7A, 0x1A, 0xC8);
        surf = QColor(0x9C, 0xF0, 0x48, 0xE6);
    }

    Caver::Proto::Scene doc;
    auto* obj = doc.add_object();
    obj->set_identifier("water");
    auto* pos = obj->mutable_position();
    pos->set_x(x);
    pos->set_y(y);

    // ShapeComponent (id=1)
    auto* shapeComp = obj->add_component();
    shapeComp->set_identifier(1);
    shapeComp->set_class_name("ShapeComponent");
    auto* shapeExt = shapeComp->MutableExtension(Caver::Proto::ShapeComponent::extension);
    auto* rect = shapeExt->mutable_rectangle();
    rect->set_x(-width * 0.5f);
    rect->set_y(-height * 0.5f);
    rect->set_width(width);
    rect->set_height(height);

    // TextureMappingComponent (id=2)
    auto* texComp = obj->add_component();
    texComp->set_identifier(2);
    texComp->set_class_name("TextureMappingComponent");
    auto* texExt = texComp->MutableExtension(Caver::Proto::TextureMappingComponent::extension);
    texExt->set_texture_name("water");
    texExt->set_scale(250.0f);

    // WaterMeshComponent (id=3)
    auto* waterComp = obj->add_component();
    waterComp->set_identifier(3);
    waterComp->set_class_name("WaterMeshComponent");
    auto* waterExt = waterComp->MutableExtension(Caver::Proto::WaterMeshComponent::extension);
    waterExt->set_bounds_shape_id(1);
    waterExt->set_texture_mapping_id(2);
    auto* fc = waterExt->mutable_front_color();
    fc->set_r(float(front.redF()));
    fc->set_g(float(front.greenF()));
    fc->set_b(float(front.blueF()));
    fc->set_a(float(front.alphaF()));
    auto* sc = waterExt->mutable_surface_color();
    sc->set_r(float(surf.redF()));
    sc->set_g(float(surf.greenF()));
    sc->set_b(float(surf.blueF()));
    sc->set_a(float(surf.alphaF()));

    return QByteArray::fromStdString(doc.SerializeAsString());
}

} // namespace

// ---------------------------------------------------------------------------
// RubyRecaverObjectListModel
// ---------------------------------------------------------------------------

RubyRecaverObjectListModel::RubyRecaverObjectListModel(QObject* parent)
    : QAbstractListModel(parent) {}

int RubyRecaverObjectListModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return m_objects.size();
}

QVariant RubyRecaverObjectListModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_objects.size())
        return {};
    const auto& item = m_objects[index.row()];
    switch (role) {
    case NameRole:      return item.name;
    case TemplateRole:  return item.templateName;
    case HiddenRole:    return item.hidden;
    case IndexRole:     return index.row();
    case RoleLabelRole: return item.roleLabel;
    case RoleColorRole: return item.roleColor;
    case IconKeyRole:   return item.iconKey;
    case CategoryRole:  return item.category;
    case IsGroundRole:  return item.isGround;
    case IsWaterRole:   return item.isWater;
    default:            return {};
    }
}

QHash<int, QByteArray> RubyRecaverObjectListModel::roleNames() const {
    return {
        { NameRole,      "name" },
        { TemplateRole,  "templateName" },
        { HiddenRole,    "hidden" },
        { IndexRole,     "objectIndex" },
        { RoleLabelRole, "roleLabel" },
        { RoleColorRole, "roleColor" },
        { IconKeyRole,   "iconKey" },
        { CategoryRole,  "category" },
        { IsGroundRole,  "isGround" },
        { IsWaterRole,   "isWater" }
    };
}

void RubyRecaverObjectListModel::setObjects(QVector<RecaverObjectItem> items) {
    beginResetModel();
    m_objects = std::move(items);
    endResetModel();
}

void RubyRecaverObjectListModel::toggleHidden(int idx) {
    if (idx < 0 || idx >= m_objects.size()) return;
    m_objects[idx].hidden = !m_objects[idx].hidden;
    const QModelIndex mi = index(idx, 0);
    emit dataChanged(mi, mi, { HiddenRole });
}

QVariantList RubyRecaverObjectListModel::snapshot() const {
    QVariantList rows;
    rows.reserve(m_objects.size());
    for (qsizetype i = 0; i < m_objects.size(); ++i) {
        const auto& item = m_objects[i];
        rows.append(QVariantMap{
            {QStringLiteral("index"), int(i)},
            {QStringLiteral("name"), item.name},
            {QStringLiteral("subtitle"), item.templateName.isEmpty() ? item.roleLabel : item.templateName},
            {QStringLiteral("hidden"), item.hidden},
            {QStringLiteral("roleLabel"), item.roleLabel},
            {QStringLiteral("roleColor"), item.roleColor},
            {QStringLiteral("iconKey"), item.iconKey},
            {QStringLiteral("category"), item.category},
            {QStringLiteral("isGround"), item.isGround},
            {QStringLiteral("isWater"), item.isWater}
        });
    }
    return rows;
}

// ---------------------------------------------------------------------------
// RubyRecaverRenderSession (lives on Qt Render Thread)
// ---------------------------------------------------------------------------

class RubyRecaverRenderSession {
public:
    RubyRecaverRenderSession()
        : m_session(std::make_unique<Caver::Editor::EditorSession>())
        , m_viewport(std::make_unique<Caver::Editor::EditorViewportTouch>(*m_session)) {
        m_timer.start();
    }

    bool initialize() {
        return m_initialized || (m_initialized = m_viewport->Initialize());
    }

#ifdef CAVER_VULKAN
    bool initializeVulkan(QQuickWindow* window, const QSize& size) {
        auto* renderer = window->rendererInterface();
        auto* instance = window->vulkanInstance();
        const auto resource = [window, renderer](QSGRendererInterface::Resource id) {
            return renderer ? renderer->getResource(window, id) : nullptr;
        };
        auto* physical = static_cast<VkPhysicalDevice*>(resource(QSGRendererInterface::PhysicalDeviceResource));
        auto* device = static_cast<VkDevice*>(resource(QSGRendererInterface::DeviceResource));
        auto* queue = static_cast<VkQueue*>(resource(QSGRendererInterface::CommandQueueResource));
        auto* family = static_cast<uint32_t*>(resource(QSGRendererInterface::GraphicsQueueFamilyIndexResource));
        qInfo("[VK-VP] initializeVulkan size=%dx%d renderer=%p instance=%p vkInst=%p phys=%p dev=%p queue=%p family=%p(%u)",
              size.width(), size.height(),
              static_cast<const void*>(renderer),
              static_cast<const void*>(instance),
              instance ? reinterpret_cast<void*>(instance->vkInstance()) : nullptr,
              static_cast<const void*>(physical),
              static_cast<const void*>(device),
              static_cast<const void*>(queue),
              static_cast<const void*>(family),
              family ? *family : 0u);
        if (!instance || !physical || !device || !queue || !family) {
            qWarning("[VK-VP] missing Qt Vulkan resource handle(s); aborting hosted init.");
            return false;
        }
        auto* context = m_viewport->InitializeVulkan();
        qInfo("[VK-VP] EditorViewportTouch::InitializeVulkan() -> context=%p", static_cast<const void*>(context));
        m_initialized = Caver::VulkanBackendInitHosted(context, instance->vkInstance(), *physical,
            *device, *queue, *family, size.width(), size.height(), false);
        qInfo("[VK-VP] VulkanBackendInitHosted -> %d hostedImage=%p",
              int(m_initialized),
              reinterpret_cast<void*>(Caver::VulkanBackendHostedImage(context)));
        if (!m_initialized)
            m_viewport->Release();
        return m_initialized;
    }

    Caver::RenderingContext* context() const { return m_viewport->Context(); }

    void releaseVulkan() {
        qInfo("[VK-VP] releaseVulkan()");
        m_viewport->Release();
        m_initialized = false;
        m_vkFrameLogs = 0;
        m_sceneDirtyModel = true;
        m_publish = {};
        m_timer.restart();
    }

    bool renderVulkan(const QSize& size, float renderScale, float displayPixelRatio) {
        m_renderScale = renderScale;
        m_viewport->SetDevicePixelRatio(displayPixelRatio * renderScale);
        const float delta = prepareFrame(size, false);
        Caver::VulkanBackendSetEditorLighting(
            context(),
            m_viewport->IsSimulating() ? int(Caver::Editor::ViewportLighting::Vanilla) : m_lightingMode,
            m_viewport->GetCameraState().distance);
        const bool ok = m_viewport->RenderVulkan(delta);
        if (m_vkFrameLogs < 3 || !ok) {
            ++m_vkFrameLogs;
            qInfo("[VK-VP] renderVulkan frame#%d ok=%d size=%dx%d dt=%.4f img=%p",
                  m_vkFrameLogs, int(ok), size.width(), size.height(), delta,
                  reinterpret_cast<void*>(Caver::VulkanBackendHostedImage(context())));
        }
        return ok;
    }
    int m_vkFrameLogs = 0;
#endif

    void synchronize(RubyRecaverViewport* vp) {
        m_pendingFrames.push_back(vp->takePendingState());
        publishPending(vp);
    }

    void publishPending(RubyRecaverViewport* vp) {
        if (m_publish) {
            auto publish = std::exchange(m_publish, {});
            QMetaObject::invokeMethod(vp, [vp, publish = std::move(publish)]() mutable {
                publish(vp);
            }, Qt::QueuedConnection);
        }
    }

    void renderGL(QOpenGLFramebufferObject& fbo) {
        if (!m_initialized) return;
        const float dt = prepareFrame(fbo.size());
        QQuickOpenGLUtils::resetOpenGLState();
        m_viewport->Render(fbo.handle(), dt);
        QQuickOpenGLUtils::resetOpenGLState();
    }

    bool needsContinuousRendering() const { return m_viewport->NeedsContinuousRendering(); }

    QByteArray currentSceneBytes() const {
        std::string bytes;
        if (!m_viewport->SceneBytes(&bytes)) return {};
        return QByteArray::fromStdString(bytes);
    }

private:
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
            bool emitComponents = false;
            int componentsIdx = -1;
            bool emitDiagnostics = false;
            for (const auto& pending : frames)
                applyCommands(pending, errorMsg, savedPath, placedNames, completedLoad,
                              emitComponents, componentsIdx, emitDiagnostics);
            prepareSnapshot(std::move(errorMsg), std::move(savedPath), std::move(placedNames),
                            std::move(completedLoad), emitComponents, componentsIdx, emitDiagnostics);
        });
        return dt;
    }

    void reloadScene(const QByteArray& bytes, QString& errorMsg, int selectIndex = -1) {
        if (!m_viewport->ReloadSceneBytes(bytes.constData(), static_cast<std::size_t>(bytes.size()), selectIndex)) {
            errorMsg = QStringLiteral("Could not apply the scene edit.");
            return;
        }
        m_sceneDirtyModel = true;
    }

    QString placeObject(const RubyRecaverViewport::Placement& placement) {
        using Kind = RubyRecaverViewport::PlacementKind;
        const bool model = placement.kind == Kind::Model;
        const int index = static_cast<int>(m_viewport->ObjectCount());
        std::string original;
        if (m_viewport->IsSimulating() || !m_viewport->SceneBytes(&original))
            return {};
        const auto sceneBytes = QByteArray::fromStdString(original);
        const auto pivot = m_viewport->GetCameraState().pivot;
        const QString base = model ? QFileInfo(placement.key).completeBaseName()
                                   : (placement.key == QLatin1String("Empty") ? QStringLiteral("Object") : placement.key);
        QSet<QString> names;
        for (int i = 0; i < index; ++i)
            names.insert(QString::fromStdString(m_viewport->ObjectName(i)));
        QString name = base;
        for (int suffix = 2; names.contains(name); ++suffix)
            name = base + QLatin1Char('_') + QString::number(suffix);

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
            QFile source(QDir(m_resourcesDirectory).filePath(placement.library + QStringLiteral(".scl")));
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

    void applyTerrain(const RubyRecaverViewport::PendingState& pending, QString& error) {
        using Action = RubyRecaverViewport::TerrainAction;
        if (pending.terrainAction == Action::None) return;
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
            m_terrain = ruby::native_scene::terrainOutline(
                QByteArray::fromStdString(document), m_terrainIndex, m_inheritedTerrain);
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
                baked = ruby::native_scene::previewTerrain(
                    m_terrain.source, pending.terrainVertices, pending.terrainGenerator, &error);
                if (!baked.isEmpty() && !m_session->SetGroundMeshPreview(
                        m_terrainHandle, baked.constData(), static_cast<std::size_t>(baked.size())))
                    baked.clear();
                return;
            }
            std::string document;
            if (m_viewport->SceneBytes(&document)) {
                baked = ruby::native_scene::regenerateTerrain(
                    QByteArray::fromStdString(document), m_terrainIndex,
                    pending.terrainVertices, pending.terrainGenerator, error, m_inheritedTerrain);
            }
        });
        if (baked.isEmpty()) {
            m_session->ClearGroundMeshPreview();
            m_terrainStatus = error.isEmpty() ? QStringLiteral("This generator declined the outline.") : error;
            if (apply && error.isEmpty()) error = m_terrainStatus;
            return;
        }
        m_terrainStatus.clear();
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

    void applyCommands(const RubyRecaverViewport::PendingState& pending,
                       QString& errorMsg, QString& savedPath, QStringList& placedNames,
                       QString& completedLoad, bool& emitComponents, int& componentsIdx,
                       bool& emitDiagnostics) {
        if (pending.hasSceneLoad) {
            completedLoad = pending.scenePath;
            m_viewport->CancelTouches();
            m_terrain = {};
            m_liveTerrain.clear();
            m_meshes = m_vertices = m_triangles = 0;
            if (!m_viewport->LoadDocument(pending.document.constData(),
                    static_cast<std::size_t>(pending.document.size()),
                    pending.resDir.toStdString(), pending.modelPreview)) {
                errorMsg = QStringLiteral("Could not open %1").arg(pending.scenePath);
                return;
            }
            if (pending.modelPreview && m_session->ObjectCount() > 0) {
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
            emitDiagnostics = true;
        }

        if (pending.hasReloadBytes && !pending.reloadBytes.isEmpty()) {
            reloadScene(pending.reloadBytes, errorMsg, pending.reloadSelectIndex);
            if (pending.reloadSelectIndex >= 0 && errorMsg.isEmpty())
                m_viewport->SetSelection(pending.reloadSelectIndex);
        }

        if (pending.lightingMode >= 0) {
            m_lightingMode = recaver_bridge::clampLightingMode(pending.lightingMode);
            emitDiagnostics = true;
        }
        if (pending.hasGizmoMode)
            m_viewport->SetGizmoMode(mapGizmoMode(pending.gizmoMode));
        if (pending.hasSelection) {
            m_viewport->SetSelection(pending.selection);
            emitComponents = true;
            componentsIdx = pending.selection;
        }

        switch (pending.simAction) {
        case RubyRecaverViewport::SimAction::Play:
            if (!m_viewport->Play())
                errorMsg = QStringLiteral("Could not start scene simulation.");
            emitDiagnostics = true;
            break;
        case RubyRecaverViewport::SimAction::Pause:
            m_viewport->Pause();
            emitDiagnostics = true;
            break;
        case RubyRecaverViewport::SimAction::Stop:
            m_viewport->Stop();
            emitDiagnostics = true;
            break;
        case RubyRecaverViewport::SimAction::None:
            break;
        }

        for (const auto& control : pending.gameControls)
            m_viewport->SetGameControl(control.button, control.pressed);

        switch (pending.undoAction) {
        case RubyRecaverViewport::UndoAction::Undo:
            if (m_viewport->CanUndo()) {
                m_viewport->Undo();
                m_sceneDirtyModel = true;
            }
            break;
        case RubyRecaverViewport::UndoAction::Redo:
            if (m_viewport->CanRedo()) {
                m_viewport->Redo();
                m_sceneDirtyModel = true;
            }
            break;
        case RubyRecaverViewport::UndoAction::None:
            break;
        }

        switch (pending.cameraCmd) {
        case RubyRecaverViewport::CameraCommandType::Reset:
            m_viewport->ResetCamera();
            break;
        case RubyRecaverViewport::CameraCommandType::Frame:
            m_viewport->FrameScene();
            break;
        case RubyRecaverViewport::CameraCommandType::FocusObject:
            m_viewport->FocusObject(pending.focusIndex);
            break;
        case RubyRecaverViewport::CameraCommandType::SetGameView:
            m_viewport->SetGameView(pending.targetGameView);
            break;
        case RubyRecaverViewport::CameraCommandType::SetPreset:
        case RubyRecaverViewport::CameraCommandType::SetState: {
            Caver::Editor::CameraState st = m_viewport->GetCameraState();
            st.pivot = {pending.camPivot.x(), pending.camPivot.y(), pending.camPivot.z()};
            st.yawDeg = pending.camYaw;
            st.pitchDeg = pending.camPitch;
            st.distance = pending.camDistance;
            st.gameView = pending.targetGameView;
            m_viewport->SetCameraState(st);
            break;
        }
        case RubyRecaverViewport::CameraCommandType::None:
            break;
        }

        if (pending.pixelRatio > 0.0f)
            m_viewport->SetDevicePixelRatio(pending.pixelRatio * m_renderScale);

        if (pending.hasVisibility)
            m_sceneDirtyModel |= m_viewport->SetObjectHidden(pending.visibilityIndex, pending.visibilityHidden);

        if (pending.hasDelete) {
            std::string bytes;
            if (m_viewport->SceneBytes(&bytes) && !bytes.empty()) {
                const QByteArray scene(bytes.data(), int(bytes.size()));
                const QByteArray edited = ruby::native_scene::removeObjects(scene, {pending.deleteIndex});
                if (!edited.isEmpty()) reloadScene(edited, errorMsg);
            }
        }
        if (pending.hasDuplicate) {
            std::string bytes;
            Caver::Editor::ObjectTransform xf;
            if (m_viewport->SceneBytes(&bytes) && !bytes.empty() &&
                m_viewport->GetObjectTransform(pending.duplicateIndex, &xf)) {
                const QByteArray scene(bytes.data(), int(bytes.size()));
                const QByteArray single = ruby::native_scene::serializedObject(scene, pending.duplicateIndex);
                if (!single.isEmpty()) {
                    QString name = QString::fromStdString(m_viewport->ObjectName(pending.duplicateIndex));
                    if (name.isEmpty())
                        name = QStringLiteral("Object %1").arg(pending.duplicateIndex + 1);
                    const QByteArray edited = ruby::native_scene::appendObject(
                        scene, single, name + QStringLiteral(" copy"),
                        xf.position.x + 16.0f, xf.position.y + 16.0f, xf.position.z);
                    if (!edited.isEmpty()) reloadScene(edited, errorMsg);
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

        for (const auto& edit : pending.componentEdits) {
            QString editErr;
            if (!recaver_bridge::setObjectComponentProperty(
                    *m_session, edit.objectIndex, edit.componentIndex,
                    edit.propertyId, edit.value, &editErr)) {
                errorMsg = editErr;
            } else {
                m_viewport->MarkDirty();
                emitComponents = true;
                componentsIdx = edit.objectIndex;
            }
        }

        for (const auto& gn : pending.groundNodeEdits) {
            bool ok = false;
            m_session->WithSceneAssets([&] {
                if (gn.kind == RubyRecaverViewport::GroundNodeEdit::Set)
                    ok = recaver_bridge::setGroundPolygonNode(*m_session, gn.objectIndex, gn.index, gn.x, gn.y);
                else if (gn.kind == RubyRecaverViewport::GroundNodeEdit::Insert)
                    ok = recaver_bridge::insertGroundPolygonNode(*m_session, gn.objectIndex, gn.index, gn.x, gn.y);
                else if (gn.kind == RubyRecaverViewport::GroundNodeEdit::Remove)
                    ok = recaver_bridge::removeGroundPolygonNode(*m_session, gn.objectIndex, gn.index);
            });
            if (ok) m_viewport->MarkDirty();
        }

        for (const auto& wp : pending.waterPropEdits) {
            QString wErr;
            bool ok = false;
            m_session->WithSceneAssets([&] {
                ok = recaver_bridge::applyWaterProperties(*m_session, wp.objectIndex, wp.props, &wErr);
            });
            if (ok) m_viewport->MarkDirty();
            else if (!wErr.isEmpty()) errorMsg = wErr;
        }

        for (const auto& t : pending.touches) {
            switch (t.type) {
            case RubyRecaverViewport::TouchActionType::Begin:
                m_viewport->TouchBegin(t.id, t.x * m_renderScale, t.y * m_renderScale);
                break;
            case RubyRecaverViewport::TouchActionType::Move:
                m_viewport->TouchMove(t.id, t.x * m_renderScale, t.y * m_renderScale);
                break;
            case RubyRecaverViewport::TouchActionType::End:
                m_viewport->TouchEnd(t.id);
                break;
            case RubyRecaverViewport::TouchActionType::Cancel:
                m_viewport->CancelTouches();
                break;
            }
        }

        if (pending.panX != 0.0f || pending.panY != 0.0f)
            m_viewport->PanCamera(pending.panX * m_renderScale, pending.panY * m_renderScale);
        if (pending.orbitYaw != 0.0f || pending.orbitPitch != 0.0f)
            m_viewport->OrbitCamera(pending.orbitYaw, pending.orbitPitch);
        if (pending.dolly != 0.0f)
            m_viewport->DollyCamera(pending.dolly);

        if (pending.beginDrag) m_viewport->BeginTransformEdit();
        if (pending.nudgeX != 0.0f || pending.nudgeY != 0.0f || pending.nudgeZ != 0.0f)
            m_viewport->NudgeSelected(pending.nudgeX, pending.nudgeY, pending.nudgeZ);
        if (pending.rotX != 0.0f || pending.rotY != 0.0f || pending.rotZ != 0.0f)
            m_viewport->RotateSelected(pending.rotX, pending.rotY, pending.rotZ);
        if (pending.hasSetRotAngle)
            m_viewport->SetSelectedRotation(pending.setRotAxis, pending.setRotDeg);
        if (pending.endDrag) m_viewport->EndTransformEdit();

        if (pending.hasTransform) {
            Caver::Editor::ObjectTransform transform;
            if (m_viewport->GetSelectedTransform(&transform)) {
                const auto& p = pending.transformPosition;
                const auto& r = pending.transformRotation;
                transform.position = {p.x(), p.y(), p.z()};
                transform.scale = pending.transformScale;
                if (transform.hasOrientation3D || r.x() || r.y()) {
                    const auto q = QQuaternion::fromEulerAngles(r);
                    transform.orientation = {q.x(), q.y(), q.z(), q.scalar()};
                    transform.hasOrientation3D = true;
                    transform.rotation = 0.0f;
                } else {
                    transform.rotation = r.z();
                }
                if (!m_viewport->SetSelectedTransform(transform))
                    errorMsg = QStringLiteral("Could not apply the object transform.");
            }
        }

        if (!pending.renameObject.isEmpty() && m_viewport->Selection() >= 0) {
            std::string scene;
            const int idx = m_viewport->Selection();
            if (m_viewport->SceneBytes(&scene)) {
                const auto edited = ruby::native_scene::editObjectIdentity(
                    QByteArray::fromStdString(scene), idx, &pending.renameObject, nullptr);
                if (!edited.isEmpty()) {
                    reloadScene(edited, errorMsg);
                    if (errorMsg.isEmpty()) m_viewport->SetSelection(idx);
                }
            }
        }

        applyTerrain(pending, errorMsg);

        if (pending.requestComponents) {
            emitComponents = true;
            componentsIdx = pending.componentsObjectIndex >= 0
                ? pending.componentsObjectIndex
                : m_viewport->Selection();
        }
        if (pending.requestDiagnostics)
            emitDiagnostics = true;

        if (pending.hasSaveScene && !pending.savePath.isEmpty()) {
            if (!m_viewport->SaveScene(pending.savePath.toStdString()))
                errorMsg = QStringLiteral("Failed to save scene: %1").arg(pending.savePath);
            else
                savedPath = pending.savePath;
        }
    }

    void prepareSnapshot(QString errorMsg, QString savedPath, QStringList placedNames,
                         QString completedLoad, bool emitComponents, int componentsIdx,
                         bool emitDiagnostics) {
        const int count = int(m_viewport->ObjectCount());
        const int curSel = m_viewport->Selection();
        QVector3D selPos, selRot;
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

        QVector<QPair<int, bool>> taps;
        Caver::Editor::EditorViewportTouch::Tap tap;
        while (m_viewport->TakeTap(&tap))
            taps.push_back({tap.index, tap.doubleTap});

        QVector<RecaverObjectItem> items;
        QVariantList sceneNodes;
        const bool modelChanged = m_sceneDirtyModel;
        if (modelChanged) {
            sceneNodes = recaver_bridge::inspectSceneNodes(*m_session);
            items.reserve(sceneNodes.size());
            for (const auto& entryVar : sceneNodes) {
                const auto m = entryVar.toMap();
                RecaverObjectItem item;
                item.name = m.value(QStringLiteral("name")).toString();
                if (item.name.isEmpty())
                    item.name = QStringLiteral("Object %1").arg(m.value(QStringLiteral("index")).toInt());
                item.templateName = m.value(QStringLiteral("template")).toString();
                item.roleLabel = m.value(QStringLiteral("roleLabel")).toString();
                item.roleColor = m.value(QStringLiteral("roleColor")).toString();
                item.iconKey = m.value(QStringLiteral("iconKey")).toString();
                item.category = m.value(QStringLiteral("category")).toString();
                item.hidden = m.value(QStringLiteral("hidden")).toBool();
                item.isGround = m.value(QStringLiteral("isGround")).toBool();
                item.isWater = m.value(QStringLiteral("isWater")).toBool();
                items.push_back(std::move(item));
            }
            m_sceneDirtyModel = false;
        }

        const bool gameView = m_viewport->IsGameView();
        const bool canUndo = m_viewport->CanUndo();
        const bool canRedo = m_viewport->CanRedo();
        const bool dirty = m_viewport->IsDirty();
        const bool playing = m_viewport->IsPlaying();
        const bool simulating = m_viewport->IsSimulating();

        const bool terrainAvailable = curSel >= 0 && !simulating &&
            recaver_bridge::isGroundObject(*m_session, curSel);
        const bool isWater = curSel >= 0 && recaver_bridge::isWaterObject(*m_session, curSel);
        const QVariantMap waterProps = isWater
            ? recaver_bridge::readWaterProperties(*m_session, curSel)
            : QVariantMap{};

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
                handles.append(QVariantMap{
                    {QStringLiteral("index"), int(i)},
                    {QStringLiteral("x"), double(point.x)},
                    {QStringLiteral("y"), double(point.y)}
                });
            }
        }

        QVariantList components;
        if (emitComponents && componentsIdx >= 0 && componentsIdx < count)
            components = recaver_bridge::inspectObjectComponents(*m_session, componentsIdx);

        QVariantMap diagnostics;
        if (emitDiagnostics) {
#ifdef CAVER_VULKAN
            const bool vk = Caver::VulkanIsVulkanContext(m_viewport->Context()) &&
                            Caver::VulkanBackendIsActive(m_viewport->Context());
#else
            const bool vk = false;
#endif
            diagnostics = recaver_bridge::engineDiagnostics(*m_session, m_viewport->Context(), vk, m_lightingMode);
        }

        const int meshes = m_meshes, vertices = m_vertices, triangles = m_triangles;
        m_publish = [=, items = std::move(items), sceneNodes = std::move(sceneNodes),
                     components = std::move(components), diagnostics = std::move(diagnostics),
                     taps = std::move(taps)](RubyRecaverViewport* vp) mutable {
            vp->applyRenderState(count, curSel, selPos, selRot, selScale,
                                 camPos, camState.yawDeg, camState.pitchDeg, camState.distance,
                                 gameView, canUndo, canRedo, dirty, playing, simulating,
                                 std::move(items), modelChanged, taps, errorMsg, savedPath);
            if (modelChanged) vp->publishSceneNodes(sceneNodes);
            vp->publishTerrain(terrainAvailable, terrainOpened, terrainApplied, terrainVertices, terrainStatus);
            vp->publishMeshHandles(handles);
            vp->publishWaterState(isWater, waterProps);
            if (emitComponents) vp->publishComponents(componentsIdx, components);
            if (emitDiagnostics) vp->publishDiagnostics(diagnostics);
            if (!completedLoad.isEmpty())
                vp->finishSceneLoad(completedLoad, errorMsg, meshes, vertices, triangles);
            for (const auto& name : placedNames)
                emit vp->objectPlaced(name);
        };
    }

    std::unique_ptr<Caver::Editor::EditorSession> m_session;
    std::unique_ptr<Caver::Editor::EditorViewportTouch> m_viewport;
    QElapsedTimer m_timer;
    int m_lightingMode = int(Caver::Editor::ViewportLighting::Studio);
    int m_meshes = 0, m_vertices = 0, m_triangles = 0;
    float m_renderScale = 1.0f;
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
    std::vector<RubyRecaverViewport::PendingState> m_pendingFrames;
    std::function<void(RubyRecaverViewport*)> m_publish;
};

class RubyRecaverViewportRenderer final : public QQuickFramebufferObject::Renderer {
    QOpenGLFramebufferObject* createFramebufferObject(const QSize& size) override {
        QOpenGLFramebufferObjectFormat format;
        format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
        return new QOpenGLFramebufferObject(size, format);
    }
    void synchronize(QQuickFramebufferObject* item) override {
        m_item = static_cast<RubyRecaverViewport*>(item);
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

    QPointer<RubyRecaverViewport> m_item;
    RubyRecaverRenderSession m_session;
};

#ifdef CAVER_VULKAN
class RubyRecaverVulkanNode final : public QSGNode {
public:
    RubyRecaverVulkanNode(std::shared_ptr<RubyRecaverRenderSession> renderSession,
                          RubyRecaverViewport* viewport)
        : session(std::move(renderSession)), item(viewport) {
        setFlag(UsePreprocess, true);
    }

    ~RubyRecaverVulkanNode() override {
        Caver::VulkanBackendWaitIdle(session->context());
        delete textureNode;
        session->releaseVulkan();
    }

    void preprocess() override {
        if (!renderPending || failed || !item) return;
        renderPending = false;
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

    std::shared_ptr<RubyRecaverRenderSession> session;
    QPointer<RubyRecaverViewport> item;
    std::function<void(const QString&)> reportError;
    QSGSimpleTextureNode* textureNode = nullptr;
    QSize size;
    float renderScale = 1.0f;
    float displayPixelRatio = 1.0f;
    bool failed = false;
    bool renderPending = false;
};
#endif

// ---------------------------------------------------------------------------
// RubyRecaverViewport
// ---------------------------------------------------------------------------

RubyRecaverViewport::RubyRecaverViewport(QQuickItem* parent)
    : QQuickFramebufferObject(parent) {
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton | Qt::MiddleButton);
    setAcceptTouchEvents(true);
    setFlag(ItemHasContents, true);
    setMirrorVertically(true);

    QSettings s;
    m_lightingMode = recaver_bridge::clampLightingMode(
        s.value(QLatin1String(kLightingSettingKey),
                int(Caver::Editor::ViewportLighting::Studio)).toInt());
    enqueue([mode = m_lightingMode](PendingState& p) { p.lightingMode = mode; });
}

RubyRecaverViewport::~RubyRecaverViewport() = default;

QQuickFramebufferObject::Renderer* RubyRecaverViewport::createRenderer() const {
    return new RubyRecaverViewportRenderer();
}

QSGNode* RubyRecaverViewport::updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData* data) {
#ifdef CAVER_VULKAN
    auto* host = window();
    if (!host || host->rendererInterface()->graphicsApi() != QSGRendererInterface::Vulkan)
        return QQuickFramebufferObject::updatePaintNode(oldNode, data);

    const auto pixelRatio = host->effectiveDevicePixelRatio();
    const QSize displaySize = (boundingRect().size() * pixelRatio).toSize();
    constexpr qreal pixelBudget = 1000000.0;
    const qreal area = qreal(displaySize.width()) * displaySize.height();
    const auto scale = area > pixelBudget ? std::sqrt(pixelBudget / area) : 1.0;
    const QSize size = displaySize * scale;
    if (size.isEmpty()) return oldNode;

    auto* node = static_cast<RubyRecaverVulkanNode*>(oldNode);
    const auto reportError = [this](const QString& message) {
        qWarning().noquote() << message;
        QMetaObject::invokeMethod(this, [this, message] {
            m_lastError = message;
            emit lastErrorChanged();
            if (m_isSceneLoading) {
                m_isSceneLoading = false;
                emit isSceneLoadingChanged();
            }
            if (m_vulkanActive) {
                m_vulkanActive = false;
                emit vulkanActiveChanged();
            }
        }, Qt::QueuedConnection);
    };

    if (!node) {
        if (!m_vulkanSession)
            m_vulkanSession = std::make_shared<RubyRecaverRenderSession>();
        node = new RubyRecaverVulkanNode(m_vulkanSession, this);
        node->reportError = reportError;
        node->size = size;
        node->failed = !node->session->initializeVulkan(host, size);
        if (node->failed) {
            reportError(QStringLiteral("Could not start the ReCaver Vulkan viewport."));
        } else {
            qInfo("Ruby Touch ReCaver Vulkan viewport initialized at %dx%d", size.width(), size.height());
            QMetaObject::invokeMethod(this, [this] {
                if (!m_vulkanActive) {
                    m_vulkanActive = true;
                    emit vulkanActiveChanged();
                }
            }, Qt::QueuedConnection);
        }
    }
    if (node->failed) return node;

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
    node->renderScale = float(scale);
    node->displayPixelRatio = float(pixelRatio);
    node->session->synchronize(this);
    node->renderPending = true;
    return node;
#else
    return QQuickFramebufferObject::updatePaintNode(oldNode, data);
#endif
}

void RubyRecaverViewport::enqueue(const std::function<void(PendingState&)>& fn) {
    {
        QMutexLocker lock(&m_pendingMutex);
        fn(m_pending);
    }
    update();
}

RubyRecaverViewport::PendingState RubyRecaverViewport::takePendingState() {
    QMutexLocker lock(&m_pendingMutex);
    PendingState out = std::move(m_pending);
    m_pending = PendingState{};
    return out;
}

QString RubyRecaverViewport::resolveResourcesDir(const QString& filePath) const {
    const QFileInfo fi(filePath);
    const QString detected = swordigoResourceRoot(fi.absoluteDir());
    return detected.isEmpty() ? fi.absolutePath() : detected;
}

int RubyRecaverViewport::currentTerrainGenerator() const {
    const auto g = boulderx::ground_generator();
    if (g == boulderx::GroundGenerator::Zypher) return 3;
    if (g == boulderx::GroundGenerator::BoulderX) return 2;
    return 1;
}

QString RubyRecaverViewport::engineIdentity() const {
    return QString::fromUtf8(Caver::BuildInfo::Description());
}

QString RubyRecaverViewport::lightingModeName() const {
    return recaver_bridge::lightingModeName(m_lightingMode);
}

void RubyRecaverViewport::setLightingMode(int mode) {
    const int clamped = recaver_bridge::clampLightingMode(mode);
    if (m_lightingMode == clamped) return;
    m_lightingMode = clamped;
    QSettings s;
    s.setValue(QLatin1String(kLightingSettingKey), m_lightingMode);
    enqueue([m = m_lightingMode](PendingState& p) { p.lightingMode = m; });
    emit lightingModeChanged();
}

void RubyRecaverViewport::setGizmoMode(int mode) {
    if (m_gizmoMode == mode) return;
    m_gizmoMode = mode;
    enqueue([mode](PendingState& p) {
        p.hasGizmoMode = true;
        p.gizmoMode = mode;
    });
    emit gizmoModeChanged();
}

void RubyRecaverViewport::setFrame(float f) {
    if (m_frame == f) return;
    m_frame = f;
    emit frameChanged();
    update();
}

void RubyRecaverViewport::setHoldToSelect(bool val) {
    if (m_holdToSelect == val) return;
    m_holdToSelect = val;
    emit holdToSelectChanged();
}

void RubyRecaverViewport::setNavStep(float step) {
    const float clamped = std::clamp(step, 1.0f, 500.0f);
    if (m_navStep == clamped) return;
    m_navStep = clamped;
    emit navStepChanged();
}

void RubyRecaverViewport::cycleNavStep(int dir) {
    static const float kSteps[] = {5.0f, 10.0f, 25.0f, 50.0f, 100.0f, 250.0f};
    int best = 2;
    float bestDiff = 1e9f;
    for (int i = 0; i < 6; ++i) {
        const float d = std::fabs(kSteps[i] - m_navStep);
        if (d < bestDiff) { bestDiff = d; best = i; }
    }
    const int next = std::clamp(best + (dir >= 0 ? 1 : -1), 0, 5);
    setNavStep(kSteps[next]);
}

bool RubyRecaverViewport::loadScene(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        m_lastError = QStringLiteral("Cannot open scene file: %1").arg(path);
        emit lastErrorChanged();
        return false;
    }
    const QByteArray bytes = f.readAll();
    m_filePath = path;
    m_resourcesDir = resolveResourcesDir(path);
    m_isModel = false;
    m_isSceneLoading = true;
    m_loadingProgress = 0.25f;
    m_loadingStatus = QStringLiteral("Loading scene in ReCaver...");
    emit isSceneLoadingChanged();
    emit loadingProgressChanged();
    emit loadingStatusChanged();

    enqueue([path, res = m_resourcesDir, bytes](PendingState& p) {
        p.hasSceneLoad = true;
        p.modelPreview = false;
        p.scenePath = path;
        p.resDir = res;
        p.document = bytes;
    });
    return true;
}

void RubyRecaverViewport::loadSceneAsync(const QString& path) {
    loadScene(path);
}

bool RubyRecaverViewport::loadModel(const QString& path) {
    const QFileInfo fi(path);
    if (!fi.exists()) {
        m_lastError = QStringLiteral("Model file not found: %1").arg(path);
        emit lastErrorChanged();
        return false;
    }
    av::SceneData preview;
    preview.objects.push_back(av::scene_build_model_object(
        fi.completeBaseName().toStdString(), fi.completeBaseName().toStdString()));
    const QByteArray bytes = QByteArray::fromStdString(av::scene_serialize(preview));

    m_filePath = path;
    m_modelName = fi.completeBaseName();
    m_resourcesDir = resolveResourcesDir(path);
    m_isModel = true;
    m_isSceneLoading = true;
    m_loadingProgress = 0.3f;
    m_loadingStatus = QStringLiteral("Opening model preview...");
    emit isSceneLoadingChanged();
    emit loadingProgressChanged();
    emit loadingStatusChanged();

    enqueue([path, res = m_resourcesDir, bytes](PendingState& p) {
        p.hasSceneLoad = true;
        p.modelPreview = true;
        p.scenePath = path;
        p.resDir = res;
        p.document = bytes;
    });
    return true;
}

bool RubyRecaverViewport::saveScene() {
    if (m_filePath.isEmpty()) {
        m_lastError = QStringLiteral("No scene file path set.");
        emit lastErrorChanged();
        return false;
    }
    enqueue([path = m_filePath](PendingState& p) {
        p.hasSaveScene = true;
        p.savePath = path;
    });
    return true;
}

void RubyRecaverViewport::resetCamera() {
    enqueue([](PendingState& p) { p.cameraCmd = CameraCommandType::Reset; });
}

void RubyRecaverViewport::frameScene() {
    enqueue([](PendingState& p) { p.cameraCmd = CameraCommandType::Frame; });
}

void RubyRecaverViewport::focusObject(int idx) {
    enqueue([idx](PendingState& p) {
        p.cameraCmd = CameraCommandType::FocusObject;
        p.focusIndex = idx;
    });
}

void RubyRecaverViewport::frameObject(int idx) {
    selectObject(idx);
    focusObject(idx);
}

void RubyRecaverViewport::undo() {
    enqueue([](PendingState& p) { p.undoAction = UndoAction::Undo; });
}

void RubyRecaverViewport::redo() {
    enqueue([](PendingState& p) { p.undoAction = UndoAction::Redo; });
}

void RubyRecaverViewport::selectObject(int idx) {
    if (m_selectedObject == idx) return;
    m_selectedObject = idx;
    enqueue([idx](PendingState& p) {
        p.hasSelection = true;
        p.selection = idx;
    });
    emit selectedObjectChanged();
}

void RubyRecaverViewport::deselectObject() {
    selectObject(-1);
}

void RubyRecaverViewport::toggleObjectVisibility(int idx) {
    if (idx < 0 || idx >= m_sceneNodesCache.size()) return;
    const bool nextHidden = !m_sceneNodesCache[idx].toMap().value(QStringLiteral("hidden")).toBool();
    m_objectModel.toggleHidden(idx);
    enqueue([idx, nextHidden](PendingState& p) {
        p.hasVisibility = true;
        p.visibilityIndex = idx;
        p.visibilityHidden = nextHidden;
    });
}

QVariantMap RubyRecaverViewport::getSelectedObjectData() {
    if (m_selectedObject < 0 || m_selectedObject >= m_sceneNodesCache.size())
        return {};
    QVariantMap data = m_sceneNodesCache[m_selectedObject].toMap();
    data.insert(QStringLiteral("x"), double(m_selectedPos.x()));
    data.insert(QStringLiteral("y"), double(m_selectedPos.y()));
    data.insert(QStringLiteral("z"), double(m_selectedPos.z()));
    data.insert(QStringLiteral("rotX"), double(m_selectedRot.x()));
    data.insert(QStringLiteral("rotY"), double(m_selectedRot.y()));
    data.insert(QStringLiteral("rotZ"), double(m_selectedRot.z()));
    data.insert(QStringLiteral("scale"), double(m_selectedScale));
    data.insert(QStringLiteral("components"), m_selectedObjectComponents);
    return data;
}

void RubyRecaverViewport::panCamera(float dx, float dy) {
    enqueue([dx, dy](PendingState& p) { p.panX += dx; p.panY += dy; });
}

void RubyRecaverViewport::dollyCamera(float forward, float strafe) {
    enqueue([forward, strafe](PendingState& p) {
        p.dolly += forward;
        p.panX += strafe * 0.5f;
    });
}

QVariantList RubyRecaverViewport::objectsSnapshot() const {
    return m_objectModel.snapshot();
}

void RubyRecaverViewport::addObject() {
    importPrimitiveObject(QStringLiteral("Empty"));
}

void RubyRecaverViewport::deleteObject(int idx) {
    enqueue([idx](PendingState& p) {
        p.hasDelete = true;
        p.deleteIndex = idx;
    });
}

void RubyRecaverViewport::deleteCurrentObject() {
    if (m_selectedObject >= 0) deleteObject(m_selectedObject);
}

void RubyRecaverViewport::duplicateObject(int idx) {
    enqueue([idx](PendingState& p) {
        p.hasDuplicate = true;
        p.duplicateIndex = idx;
    });
}

bool RubyRecaverViewport::nudgeSelected(int axis, float steps) {
    if (m_selectedObject < 0 || m_gizmoMode == 0) return false;
    if (m_gizmoMode == 1) {
        const float d = 0.25f * steps * m_navStep * 0.04f;
        nudgeSelectedCoord(axis, d);
        return true;
    }
    if (m_gizmoMode == 2) {
        rotateSelectedAxis(axis, 15.0f * steps);
        return true;
    }
    if (m_gizmoMode == 3) {
        setSelectedScaleValue(std::max(0.05f, m_selectedScale * (1.0f + 0.05f * steps)));
        return true;
    }
    return false;
}

void RubyRecaverViewport::nudgeSelectedCoord(int axis, float delta) {
    enqueue([axis, delta](PendingState& p) {
        p.beginDrag = true;
        if (axis == 0) p.nudgeX += delta;
        else if (axis == 1) p.nudgeY += delta;
        else if (axis == 2) p.nudgeZ += delta;
        p.endDrag = true;
    });
}

void RubyRecaverViewport::dragSelected(float deltaX, float deltaY, float deltaZ) {
    enqueue([deltaX, deltaY, deltaZ](PendingState& p) {
        p.nudgeX += deltaX;
        p.nudgeY += deltaY;
        p.nudgeZ += deltaZ;
    });
}

void RubyRecaverViewport::finishDrag() {
    enqueue([](PendingState& p) { p.endDrag = true; });
}

void RubyRecaverViewport::rotateSelectedX(float angleDeg) { rotateSelectedAxis(0, angleDeg); }
void RubyRecaverViewport::rotateSelectedY(float angleDeg) { rotateSelectedAxis(1, angleDeg); }
void RubyRecaverViewport::rotateSelectedZ(float angleDeg) { rotateSelectedAxis(2, angleDeg); }

void RubyRecaverViewport::rotateSelectedAxis(int axis, float angleDeg) {
    enqueue([axis, angleDeg](PendingState& p) {
        p.beginDrag = true;
        if (axis == 0) p.rotX += angleDeg;
        else if (axis == 1) p.rotY += angleDeg;
        else p.rotZ += angleDeg;
        p.endDrag = true;
    });
}

void RubyRecaverViewport::setSelectedRotationAngle(int axis, float angleDeg) {
    enqueue([axis, angleDeg](PendingState& p) {
        p.hasSetRotAngle = true;
        p.setRotAxis = axis;
        p.setRotDeg = angleDeg;
    });
}

void RubyRecaverViewport::setSelectedScaleValue(float scale) {
    applyTransform(m_selectedPos.x(), m_selectedPos.y(), m_selectedPos.z(),
                   m_selectedRot.x(), m_selectedRot.y(), m_selectedRot.z(),
                   scale, scale, scale);
}

void RubyRecaverViewport::snapSelectedToGrid(float gridSize) {
    const float g = std::max(0.01f, gridSize);
    const auto snap = [g](float v) { return std::round(v / g) * g; };
    applyTransform(snap(m_selectedPos.x()), snap(m_selectedPos.y()), snap(m_selectedPos.z()),
                   m_selectedRot.x(), m_selectedRot.y(), m_selectedRot.z(),
                   m_selectedScale, m_selectedScale, m_selectedScale);
}

void RubyRecaverViewport::resetSelectedRotation() {
    applyTransform(m_selectedPos.x(), m_selectedPos.y(), m_selectedPos.z(),
                   0.0f, 0.0f, 0.0f,
                   m_selectedScale, m_selectedScale, m_selectedScale);
}

void RubyRecaverViewport::applyTransform(float px, float py, float pz,
                                         float rx, float ry, float rz,
                                         float sx, float sy, float sz) {
    Q_UNUSED(sy);
    Q_UNUSED(sz);
    enqueue([=](PendingState& p) {
        p.hasTransform = true;
        p.transformPosition = QVector3D(px, py, pz);
        p.transformRotation = QVector3D(rx, ry, rz);
        p.transformScale = std::max(0.01f, sx);
    });
}

void RubyRecaverViewport::setObjectName(const QString& name) {
    if (name.trimmed().isEmpty()) return;
    enqueue([name = name.trimmed()](PendingState& p) { p.renameObject = name; });
}

void RubyRecaverViewport::setObjectTemplate(const QString& tmpl) {
    Q_UNUSED(tmpl);
    m_lastError = QStringLiteral("Template reassignment requires unlinking or replacing the object.");
    emit lastErrorChanged();
}

void RubyRecaverViewport::setCameraPreset(const QString& name) {
    float yaw = 20.0f, pitch = -15.0f;
    if (name == QLatin1String("top")) { yaw = 0.0f; pitch = -85.0f; }
    else if (name == QLatin1String("front")) { yaw = 0.0f; pitch = 0.0f; }
    else if (name == QLatin1String("side")) { yaw = 90.0f; pitch = 0.0f; }
    enqueue([pivot = m_cameraTarget, yaw, pitch, dist = m_cameraDistance](PendingState& p) {
        p.cameraCmd = CameraCommandType::SetPreset;
        p.camPivot = pivot;
        p.camYaw = yaw;
        p.camPitch = pitch;
        p.camDistance = dist;
        p.targetGameView = false;
    });
}

void RubyRecaverViewport::setCameraMode(int mode) {
    if (m_cameraMode == mode) return;
    m_cameraMode = mode;
    const bool gv = (mode == CameraModeGameView);
    enqueue([gv](PendingState& p) {
        p.cameraCmd = CameraCommandType::SetGameView;
        p.targetGameView = gv;
    });
    emit cameraModeChanged();
}

void RubyRecaverViewport::toggleCameraMode() {
    setCameraMode(isGameView() ? CameraMode3DEdit : CameraModeGameView);
}

void RubyRecaverViewport::setGameView() { setCameraMode(CameraModeGameView); }
void RubyRecaverViewport::set3DEditMode() { setCameraMode(CameraMode3DEdit); }

void RubyRecaverViewport::placeCurrentObject() {
    addObject();
}

int RubyRecaverViewport::pickObjectAt(float x, float y) {
    enqueue([x, y](PendingState& p) {
        p.touches.push_back({TouchActionType::Begin, 99, x, y});
        p.touches.push_back({TouchActionType::End, 99, x, y});
    });
    return m_selectedObject;
}

QVariantMap RubyRecaverViewport::getCameraState() const {
    return QVariantMap{
        {QStringLiteral("x"), double(m_cameraTarget.x())},
        {QStringLiteral("y"), double(m_cameraTarget.y())},
        {QStringLiteral("z"), double(m_cameraTarget.z())},
        {QStringLiteral("yaw"), double(m_cameraYaw)},
        {QStringLiteral("pitch"), double(m_cameraPitch)},
        {QStringLiteral("distance"), double(m_cameraDistance)},
        {QStringLiteral("gameView"), isGameView()}
    };
}

void RubyRecaverViewport::setCameraState(const QVariantMap& state) {
    const QVector3D pivot(
        float(state.value(QStringLiteral("x"), m_cameraTarget.x()).toDouble()),
        float(state.value(QStringLiteral("y"), m_cameraTarget.y()).toDouble()),
        float(state.value(QStringLiteral("z"), m_cameraTarget.z()).toDouble()));
    const float yaw = float(state.value(QStringLiteral("yaw"), m_cameraYaw).toDouble());
    const float pitch = float(state.value(QStringLiteral("pitch"), m_cameraPitch).toDouble());
    const float dist = float(state.value(QStringLiteral("distance"), m_cameraDistance).toDouble());
    const bool gv = state.value(QStringLiteral("gameView"), isGameView()).toBool();
    enqueue([pivot, yaw, pitch, dist, gv](PendingState& p) {
        p.cameraCmd = CameraCommandType::SetState;
        p.camPivot = pivot;
        p.camYaw = yaw;
        p.camPitch = pitch;
        p.camDistance = dist;
        p.targetGameView = gv;
    });
}

void RubyRecaverViewport::clearTouchExclusionRects() {
    m_touchExclusionRects.clear();
}

void RubyRecaverViewport::addTouchExclusionRect(float x, float y, float width, float height) {
    m_touchExclusionRects.emplace_back(x, y, width, height);
}

bool RubyRecaverViewport::isPointInExclusion(float x, float y) const {
    const QPointF pt(x, y);
    for (const auto& r : m_touchExclusionRects)
        if (r.contains(pt)) return true;
    return false;
}

// ── Templates & Assets (with GX role classification & icon keys) ────────────

QVariantList RubyRecaverViewport::getAvailableLibraries() {
    QVariantList libs;
    if (m_resourcesDir.isEmpty()) return libs;
    QDir root(m_resourcesDir);
    QDirIterator it(m_resourcesDir, {QStringLiteral("*.scl")}, QDir::Files | QDir::Readable,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QFileInfo fi(it.next());
        const QString rel = root.relativeFilePath(fi.absoluteFilePath());
        libs.append(QVariantMap{
            {QStringLiteral("name"), fi.completeBaseName()},
            {QStringLiteral("path"), fi.absoluteFilePath()},
            {QStringLiteral("relative"), rel},
            {QStringLiteral("iconKey"), QStringLiteral("program")},
            {QStringLiteral("roleColor"), QStringLiteral("#E5AFFF")}
        });
    }
    return libs;
}

QVariantList RubyRecaverViewport::getTemplatesInLibrary(const QString& sclPathOrName) {
    QVariantList out;
    QString path = sclPathOrName;
    if (!QFileInfo::exists(path) && !m_resourcesDir.isEmpty()) {
        QString candidate = QDir(m_resourcesDir).filePath(sclPathOrName);
        if (!candidate.endsWith(QStringLiteral(".scl"), Qt::CaseInsensitive))
            candidate += QStringLiteral(".scl");
        path = candidate;
    }
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return out;
    const QByteArray bytes = f.readAll();
    Caver::Proto::ObjectLibrary lib;
    if (!lib.ParseFromArray(bytes.constData(), int(bytes.size()))) return out;

    const QString libName = QFileInfo(path).completeBaseName();
    for (int i = 0; i < lib.template__size(); ++i) {
        const auto& tmpl = lib.template_(i);
        const auto& obj = tmpl.object();
        const QString name = QString::fromStdString(obj.identifier());
        if (name.isEmpty()) continue;
        QVariantMap meta = recaver_bridge::classifyProtoObject(obj);
        meta.insert(QStringLiteral("name"), name);
        meta.insert(QStringLiteral("library"), libName);
        meta.insert(QStringLiteral("path"), path);
        meta.insert(QStringLiteral("scaling"), double(tmpl.scaling()));
        out.append(meta);
    }
    return out;
}

QVariantList RubyRecaverViewport::getAvailableModels() {
    QVariantList models;
    if (m_resourcesDir.isEmpty()) return models;
    QDir root(m_resourcesDir);
    QDirIterator it(m_resourcesDir,
                    {QStringLiteral("*.pod"), QStringLiteral("*.POD"),
                     QStringLiteral("*.glb"), QStringLiteral("*.GLB")},
                    QDir::Files | QDir::Readable, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QFileInfo fi(it.next());
        models.append(QVariantMap{
            {QStringLiteral("name"), fi.completeBaseName()},
            {QStringLiteral("path"), root.relativeFilePath(fi.absoluteFilePath())},
            {QStringLiteral("absolutePath"), fi.absoluteFilePath()},
            {QStringLiteral("iconKey"), QStringLiteral("model")},
            {QStringLiteral("roleColor"), QStringLiteral("#86B7FA")}
        });
    }
    return models;
}

int RubyRecaverViewport::importModelObject(const QString& podPathOrStem) {
    enqueue([podPathOrStem](PendingState& p) {
        p.placements.push_back({PlacementKind::Model, podPathOrStem, {}});
    });
    return m_objectCount;
}

int RubyRecaverViewport::importTemplateObject(const QString& sclPathOrName, const QString& templateName) {
    const QString lib = QFileInfo(sclPathOrName).completeBaseName();
    enqueue([lib, templateName](PendingState& p) {
        p.placements.push_back({PlacementKind::Template, templateName, lib});
    });
    return m_objectCount;
}

int RubyRecaverViewport::importPrimitiveObject(const QString& typeName) {
    enqueue([typeName](PendingState& p) {
        p.placements.push_back({PlacementKind::Primitive, typeName, {}});
    });
    return m_objectCount;
}

// ── Terrain / Mesh Edit ─────────────────────────────────────────────────────

bool RubyRecaverViewport::beginMeshEdit() {
    if (m_selectedObject < 0 || !m_terrainAvailable) return false;
    enqueue([gen = currentTerrainGenerator()](PendingState& p) {
        p.terrainAction = TerrainAction::Begin;
        p.terrainGenerator = gen;
    });
    return true;
}

bool RubyRecaverViewport::applyMeshEdit() {
    if (!m_meshEditActive) return false;
    enqueue([verts = m_terrainVertices, gen = currentTerrainGenerator()](PendingState& p) {
        p.terrainAction = TerrainAction::Apply;
        p.terrainGenerator = gen;
        p.terrainVertices = verts;
    });
    return true;
}

void RubyRecaverViewport::discardMeshEdit() {
    if (!m_meshEditActive) return;
    m_meshEditActive = false;
    m_terrainVertices.clear();
    m_meshEditHandles.clear();
    enqueue([](PendingState& p) { p.terrainAction = TerrainAction::Discard; });
    emit meshEditActiveChanged();
    emit meshEditVerticesChanged();
    emit meshEditHandlesChanged();
}

bool RubyRecaverViewport::refreshMeshEditPreview() {
    if (!m_meshEditActive) return false;
    enqueue([verts = m_terrainVertices, gen = currentTerrainGenerator()](PendingState& p) {
        p.terrainAction = TerrainAction::Preview;
        p.terrainGenerator = gen;
        p.terrainVertices = verts;
    });
    return true;
}

QVariantList RubyRecaverViewport::getMeshEditVertices() const {
    QVariantList list;
    list.reserve(m_terrainVertices.size());
    for (qsizetype i = 0; i < m_terrainVertices.size(); ++i) {
        const auto& v = m_terrainVertices[i];
        list.append(QVariantMap{
            {QStringLiteral("index"), int(i)},
            {QStringLiteral("x"), v.position.x()},
            {QStringLiteral("y"), v.position.y()},
            {QStringLiteral("frontDepth"), double(v.frontDepth)},
            {QStringLiteral("backDepth"), double(v.backDepth)}
        });
    }
    return list;
}

void RubyRecaverViewport::moveMeshVertex(int index, float worldDx, float worldDy) {
    if (index < 0 || index >= m_terrainVertices.size()) return;
    m_terrainVertices[index].position += QPointF(worldDx, worldDy);
    emit meshEditVerticesChanged();
    refreshMeshEditPreview();
}

void RubyRecaverViewport::insertMeshVertex(int edgeIndex, float worldX, float worldY) {
    if (m_terrainVertices.size() < 2) return;
    const int pos = std::clamp(edgeIndex + 1, 0, int(m_terrainVertices.size()));
    ruby::native_scene::TerrainVertex nv;
    nv.position = QPointF(worldX, worldY);
    const auto& ref = m_terrainVertices[std::clamp(edgeIndex, 0, int(m_terrainVertices.size()) - 1)];
    nv.frontDepth = ref.frontDepth;
    nv.backDepth = ref.backDepth;
    m_terrainVertices.insert(pos, nv);
    m_selectedMeshVertex = pos;
    emit meshEditVerticesChanged();
    emit selectedMeshVertexChanged();
    refreshMeshEditPreview();
}

void RubyRecaverViewport::deleteMeshVertex(int index) {
    if (m_terrainVertices.size() <= 3 || index < 0 || index >= m_terrainVertices.size()) return;
    m_terrainVertices.removeAt(index);
    m_selectedMeshVertex = std::clamp(m_selectedMeshVertex, 0, int(m_terrainVertices.size()) - 1);
    emit meshEditVerticesChanged();
    emit selectedMeshVertexChanged();
    refreshMeshEditPreview();
}

void RubyRecaverViewport::selectMeshVertex(int index) {
    if (m_selectedMeshVertex == index) return;
    m_selectedMeshVertex = index;
    emit selectedMeshVertexChanged();
}

void RubyRecaverViewport::selectNextMeshVertex() {
    if (m_terrainVertices.isEmpty()) return;
    selectMeshVertex((m_selectedMeshVertex + 1) % int(m_terrainVertices.size()));
}

void RubyRecaverViewport::selectPrevMeshVertex() {
    if (m_terrainVertices.isEmpty()) return;
    const int n = int(m_terrainVertices.size());
    selectMeshVertex((m_selectedMeshVertex - 1 + n) % n);
}

void RubyRecaverViewport::nudgeSelectedMeshVertex(float dx, float dy) {
    moveMeshVertex(m_selectedMeshVertex, dx, dy);
}

void RubyRecaverViewport::setMeshEditZ(double z) {
    if (m_meshEditZ == z) return;
    m_meshEditZ = z;
    emit meshEditZChanged();
}

void RubyRecaverViewport::adjustMeshEditZ(double delta) {
    setMeshEditZ(m_meshEditZ + delta);
}

bool RubyRecaverViewport::simplifyMeshPolygon(float tolerance) {
    if (m_terrainVertices.size() <= 4) return false;
    QList<ruby::native_scene::TerrainVertex> out;
    out.append(m_terrainVertices.first());
    for (qsizetype i = 1; i + 1 < m_terrainVertices.size(); ++i) {
        const auto d = QLineF(out.last().position, m_terrainVertices[i].position).length();
        if (d >= tolerance) out.append(m_terrainVertices[i]);
    }
    out.append(m_terrainVertices.last());
    if (out.size() < 3 || out.size() == m_terrainVertices.size()) return false;
    m_terrainVertices = out;
    emit meshEditVerticesChanged();
    refreshMeshEditPreview();
    return true;
}

bool RubyRecaverViewport::setGroundMeshTextures(const QString& topTexture,
                                                const QString& groundTexture,
                                                float textureScale) {
    m_groundTopTexture = topTexture;
    m_groundFrontTexture = groundTexture;
    if (textureScale > 0.0f) m_groundTextureScale = textureScale;
    emit groundGeneratorStatusChanged();
    return true;
}

bool RubyRecaverViewport::randomiseGroundRelief(float frontMagnitude, float backMagnitude, int seed) {
    Q_UNUSED(frontMagnitude);
    Q_UNUSED(backMagnitude);
    Q_UNUSED(seed);
    if (!boulderx::kPerNodeReliefUnlocked) {
        m_groundGeneratorStatus = QStringLiteral("Per-node relief is staged off in this release.");
        emit groundGeneratorStatusChanged();
        return false;
    }
    return false;
}

void RubyRecaverViewport::clearGroundRelief() {
    m_reliefSeed = 0;
    emit groundReliefChanged();
}

bool RubyRecaverViewport::hasGroundRelief() const {
    return false;
}

bool RubyRecaverViewport::zypherActive() const {
    return boulderx::ground_generator() == boulderx::GroundGenerator::Zypher;
}

bool RubyRecaverViewport::setZypherLook(const QString& hatStyle, const QString& topStyle,
                                        float frequency, float depth, float minCollisionRadius) {
    QSettings s;
    s.setValue(QStringLiteral("ruby_mobile/zypher_hat_style"), hatStyle);
    s.setValue(QStringLiteral("ruby_mobile/zypher_top_style"), topStyle);
    s.setValue(QStringLiteral("ruby_mobile/zypher_frequency"), frequency);
    s.setValue(QStringLiteral("ruby_mobile/zypher_depth"), depth);
    s.setValue(QStringLiteral("ruby_mobile/zypher_min_collision"), minCollisionRadius);
    if (m_meshEditActive) refreshMeshEditPreview();
    return true;
}

QVariantMap RubyRecaverViewport::getZypherLook() const {
    QSettings s;
    return QVariantMap{
        {QStringLiteral("hatStyle"), s.value(QStringLiteral("ruby_mobile/zypher_hat_style"), QStringLiteral("vanilla")).toString()},
        {QStringLiteral("topStyle"), s.value(QStringLiteral("ruby_mobile/zypher_top_style"), QStringLiteral("plain")).toString()},
        {QStringLiteral("frequency"), s.value(QStringLiteral("ruby_mobile/zypher_frequency"), 6.0).toDouble()},
        {QStringLiteral("depth"), s.value(QStringLiteral("ruby_mobile/zypher_depth"), 14.0).toDouble()},
        {QStringLiteral("minCollisionRadius"), s.value(QStringLiteral("ruby_mobile/zypher_min_collision"), 8.0).toDouble()}
    };
}

// ── Water Studio ────────────────────────────────────────────────────────────

void RubyRecaverViewport::setSelectedWaterDepth(double depth) {
    if (m_selectedWaterDepth == depth) return;
    m_selectedWaterDepth = depth;
    emit selectedWaterPropertiesChanged();
}

QVariantMap RubyRecaverViewport::getSelectedWaterProperties() const {
    return m_selectedWaterProps;
}

bool RubyRecaverViewport::setSelectedWaterProperties(const QVariantMap& props) {
    if (m_selectedObject < 0 || !m_isSelectedWater) return false;
    enqueue([idx = m_selectedObject, props](PendingState& p) {
        p.waterPropEdits.push_back({idx, props});
    });
    return true;
}

bool RubyRecaverViewport::setWaterPreset(const QString& presetName) {
    QVariantMap props;
    if (presetName == QLatin1String("emerald")) {
        props.insert(QStringLiteral("frontColor"), QStringLiteral("#B81E7A62"));
        props.insert(QStringLiteral("surfaceColor"), QStringLiteral("#E664E2BE"));
    } else if (presetName == QLatin1String("lava")) {
        props.insert(QStringLiteral("frontColor"), QStringLiteral("#D8C83C10"));
        props.insert(QStringLiteral("surfaceColor"), QStringLiteral("#FFFFA820"));
    } else if (presetName == QLatin1String("poison")) {
        props.insert(QStringLiteral("frontColor"), QStringLiteral("#C84C7A1A"));
        props.insert(QStringLiteral("surfaceColor"), QStringLiteral("#E69CF048"));
    } else {
        props.insert(QStringLiteral("frontColor"), QStringLiteral("#B82882B8"));
        props.insert(QStringLiteral("surfaceColor"), QStringLiteral("#E674D4FF"));
    }
    return setSelectedWaterProperties(props);
}

int RubyRecaverViewport::createWaterObject(float x, float y, float width, float height, const QString& preset) {
    const QByteArray waterSingle = buildWaterSceneTemplate(x, y, width, height, preset);
    if (!m_vulkanSession) return -1;
    const QByteArray current = m_vulkanSession->currentSceneBytes();
    if (current.isEmpty()) return -1;
    const QByteArray edited = ruby::native_scene::appendObject(
        current, waterSingle, QStringLiteral("water_%1").arg(m_objectCount + 1), x, y, 0.0f);
    if (edited.isEmpty()) return -1;
    const int newIndex = m_objectCount;
    enqueue([edited, newIndex](PendingState& p) {
        p.hasReloadBytes = true;
        p.reloadBytes = edited;
        p.reloadSelectIndex = newIndex;
    });
    return newIndex;
}

bool RubyRecaverViewport::addWaterSheetFront() { return false; }
bool RubyRecaverViewport::removeWaterSheetFront() { return false; }
bool RubyRecaverViewport::addWaterSheetBack() { return false; }
bool RubyRecaverViewport::removeWaterSheetBack() { return false; }
bool RubyRecaverViewport::setWaterSheets(int, int) { return false; }

double RubyRecaverViewport::waterEditWidth() const {
    return m_selectedWaterProps.value(QStringLiteral("width"), 300.0).toDouble();
}
double RubyRecaverViewport::waterEditHeight() const {
    return m_selectedWaterProps.value(QStringLiteral("height"), 80.0).toDouble();
}
double RubyRecaverViewport::waterEditSurfaceY() const {
    return m_selectedWaterProps.value(QStringLiteral("y"), 0.0).toDouble() + waterEditHeight();
}
double RubyRecaverViewport::waterEditBedY() const {
    return m_selectedWaterProps.value(QStringLiteral("y"), 0.0).toDouble();
}
void RubyRecaverViewport::adjustWaterZ(double delta) { nudgeSelectedCoord(2, float(delta)); }
void RubyRecaverViewport::adjustWaterMeshDepth(double delta) { setSelectedWaterDepth(m_selectedWaterDepth + delta); }
void RubyRecaverViewport::adjustWaterWidth(float delta) { setWaterDimensions(float(waterEditWidth()) + delta, float(waterEditHeight())); }
void RubyRecaverViewport::adjustWaterHeight(float delta) { setWaterDimensions(float(waterEditWidth()), float(waterEditHeight()) + delta); }
void RubyRecaverViewport::adjustWaterSurface(float delta) { nudgeSelectedCoord(1, delta); }
void RubyRecaverViewport::adjustWaterBed(float delta) { nudgeSelectedCoord(1, delta); }
void RubyRecaverViewport::setWaterDimensions(float width, float height) {
    m_selectedWaterProps.insert(QStringLiteral("width"), double(std::max(10.0f, width)));
    m_selectedWaterProps.insert(QStringLiteral("height"), double(std::max(10.0f, height)));
    emit waterEditVerticesChanged();
}

bool RubyRecaverViewport::beginWaterMeshEdit() {
    if (!m_isSelectedWater) return false;
    m_waterEditActive = true;
    emit waterEditActiveChanged();
    return true;
}
bool RubyRecaverViewport::applyWaterMeshEdit() {
    m_waterEditActive = false;
    emit waterEditActiveChanged();
    return true;
}
void RubyRecaverViewport::discardWaterMeshEdit() {
    m_waterEditActive = false;
    emit waterEditActiveChanged();
}
QVariantList RubyRecaverViewport::getWaterEditVertices() const { return {}; }
void RubyRecaverViewport::moveWaterVertex(int, float, float) {}
void RubyRecaverViewport::insertWaterVertex(int, float, float) {}
void RubyRecaverViewport::deleteWaterVertex(int) {}
void RubyRecaverViewport::selectWaterVertex(int i) { m_selectedWaterVertex = i; emit selectedWaterVertexChanged(); }
void RubyRecaverViewport::selectNextWaterVertex() {}
void RubyRecaverViewport::selectPrevWaterVertex() {}
void RubyRecaverViewport::nudgeSelectedWaterVertex(float, float) {}
void RubyRecaverViewport::resetWaterEditToRect() {}
bool RubyRecaverViewport::liveWaterMeshPreview() { return m_waterEditActive; }

// ── New ReCaver Dev8 Extensions ─────────────────────────────────────────────

QVariantList RubyRecaverViewport::getLightingModes() const {
    return recaver_bridge::lightingModeCatalog();
}

void RubyRecaverViewport::cycleLightingMode() {
    setLightingMode((m_lightingMode + 1) % 3);
}

QVariantList RubyRecaverViewport::getRoleIconCatalog() const {
    return recaver_bridge::roleIconCatalog();
}

QVariantList RubyRecaverViewport::getSceneNodes() const {
    return m_sceneNodesCache;
}

QVariantList RubyRecaverViewport::getObjectComponents(int objectIndex) {
    enqueue([objectIndex](PendingState& p) {
        p.requestComponents = true;
        p.componentsObjectIndex = objectIndex;
    });
    return m_selectedObjectComponents;
}

bool RubyRecaverViewport::setObjectComponentProperty(int objectIndex, int componentIndex,
                                                     int propertyId, const QVariant& value) {
    enqueue([objectIndex, componentIndex, propertyId, value](PendingState& p) {
        p.componentEdits.push_back({objectIndex, componentIndex, propertyId, value});
    });
    return true;
}

QVariantMap RubyRecaverViewport::getEngineDiagnostics() {
    enqueue([](PendingState& p) { p.requestDiagnostics = true; });
    return m_engineDiagnostics;
}

QVariantList RubyRecaverViewport::getGroundPolygonNodes(int) const {
    return getMeshEditVertices();
}

bool RubyRecaverViewport::setGroundPolygonNode(int objectIndex, int vertexIndex, float x, float y) {
    enqueue([objectIndex, vertexIndex, x, y](PendingState& p) {
        p.groundNodeEdits.push_back({GroundNodeEdit::Set, objectIndex, vertexIndex, x, y});
    });
    return true;
}

bool RubyRecaverViewport::insertGroundPolygonNode(int objectIndex, int edgeIndex, float x, float y) {
    enqueue([objectIndex, edgeIndex, x, y](PendingState& p) {
        p.groundNodeEdits.push_back({GroundNodeEdit::Insert, objectIndex, edgeIndex, x, y});
    });
    return true;
}

bool RubyRecaverViewport::removeGroundPolygonNode(int objectIndex, int vertexIndex) {
    enqueue([objectIndex, vertexIndex](PendingState& p) {
        p.groundNodeEdits.push_back({GroundNodeEdit::Remove, objectIndex, vertexIndex, 0.0f, 0.0f});
    });
    return true;
}

bool RubyRecaverViewport::playSimulation() {
    enqueue([](PendingState& p) { p.simAction = SimAction::Play; });
    return true;
}

void RubyRecaverViewport::pauseSimulation() {
    enqueue([](PendingState& p) { p.simAction = SimAction::Pause; });
}

void RubyRecaverViewport::stopSimulation() {
    enqueue([](PendingState& p) { p.simAction = SimAction::Stop; });
}

void RubyRecaverViewport::setGameControl(int button, bool pressed) {
    enqueue([button, pressed](PendingState& p) { p.gameControls.push_back({button, pressed}); });
}

// ── State Publish Callbacks (GUI thread) ────────────────────────────────────

void RubyRecaverViewport::applyRenderState(
    int objectCount, int selectedObject,
    const QVector3D& selPos, const QVector3D& selRot, float selScale,
    const QVector3D& camPivot, float camYaw, float camPitch, float camDist,
    bool gameView, bool canUndo, bool canRedo, bool dirty,
    bool playing, bool simulating,
    QVector<RecaverObjectItem> items, bool modelChanged,
    const QVector<QPair<int, bool>>& taps,
    const QString& errorMsg, const QString& savedPath) {
    if (m_objectCount != objectCount) {
        m_objectCount = objectCount;
        emit sceneLoaded();
    }
    if (modelChanged) {
        m_objectModel.setObjects(std::move(items));
        emit objectListChanged();
    }
    if (m_selectedObject != selectedObject) {
        m_selectedObject = selectedObject;
        emit selectedObjectChanged();
    }
    if (m_selectedPos != selPos || m_selectedRot != selRot || m_selectedScale != selScale) {
        m_selectedPos = selPos;
        m_selectedRot = selRot;
        m_selectedScale = selScale;
        emit objectTransformChanged();
    }
    if (m_cameraTarget != camPivot || m_cameraYaw != camYaw ||
        m_cameraPitch != camPitch || m_cameraDistance != camDist) {
        m_cameraTarget = camPivot;
        m_cameraYaw = camYaw;
        m_cameraPitch = camPitch;
        m_cameraDistance = camDist;
        emit cameraChanged();
    }
    const int mode = gameView ? CameraModeGameView : CameraMode3DEdit;
    if (m_cameraMode != mode) {
        m_cameraMode = mode;
        emit cameraModeChanged();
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
    if (m_isPlaying != playing || m_isSimulating != simulating) {
        m_isPlaying = playing;
        m_isSimulating = simulating;
        emit simulationStateChanged();
    }
    for (const auto& tap : taps)
        emit objectTapped(tap.first, tap.second);
    if (!errorMsg.isEmpty()) {
        m_lastError = errorMsg;
        emit lastErrorChanged();
    }
    if (!savedPath.isEmpty())
        emit sceneSaved(savedPath);
}

void RubyRecaverViewport::publishTerrain(
    bool available, bool opened, bool applied,
    const QList<ruby::native_scene::TerrainVertex>& vertices,
    const QString& status) {
    if (m_terrainAvailable != available) {
        m_terrainAvailable = available;
        emit selectedObjectChanged();
    }
    if (opened) {
        m_terrainVertices = vertices;
        m_meshEditActive = true;
        m_selectedMeshVertex = vertices.isEmpty() ? -1 : 0;
        emit meshEditActiveChanged();
        emit meshEditVerticesChanged();
        emit selectedMeshVertexChanged();
    }
    if (applied) {
        m_meshEditActive = false;
        m_terrainVertices.clear();
        emit meshEditActiveChanged();
        emit meshEditVerticesChanged();
    }
    if (m_groundGeneratorStatus != status) {
        m_groundGeneratorStatus = status;
        emit groundGeneratorStatusChanged();
    }
}

void RubyRecaverViewport::publishMeshHandles(const QVariantList& handles) {
    if (m_meshEditHandles == handles) return;
    m_meshEditHandles = handles;
    emit meshEditHandlesChanged();
}

void RubyRecaverViewport::publishSceneNodes(const QVariantList& nodes) {
    m_sceneNodesCache = nodes;
}

void RubyRecaverViewport::publishComponents(int objectIndex, const QVariantList& components) {
    m_selectedObjectComponents = components;
    emit objectComponentsChanged(objectIndex);
}

void RubyRecaverViewport::publishDiagnostics(const QVariantMap& diagnostics) {
    m_engineDiagnostics = diagnostics;
    emit diagnosticsChanged();
}

void RubyRecaverViewport::publishWaterState(bool isWater, const QVariantMap& props) {
    const bool changedWater = (m_isSelectedWater != isWater);
    m_isSelectedWater = isWater;
    m_selectedWaterProps = props;
    if (changedWater) emit selectedWaterChanged();
    if (isWater) emit selectedWaterPropertiesChanged();
}

void RubyRecaverViewport::finishSceneLoad(const QString& path, const QString& errorMsg,
                                          int meshes, int vertices, int triangles) {
    Q_UNUSED(path);
    m_isSceneLoading = false;
    m_loadingProgress = 1.0f;
    m_loadingStatus = errorMsg.isEmpty() ? QStringLiteral("Ready") : errorMsg;
    m_meshCount = meshes;
    m_vertexCount = vertices;
    m_triangleCount = triangles;
    emit isSceneLoadingChanged();
    emit loadingProgressChanged();
    emit loadingStatusChanged();
    if (!errorMsg.isEmpty()) {
        m_lastError = errorMsg;
        emit lastErrorChanged();
    } else if (m_isModel) {
        emit modelLoaded();
    } else {
        emit sceneLoaded();
    }
}

// ── Touch & Mouse Routing ───────────────────────────────────────────────────

void RubyRecaverViewport::touchEvent(QTouchEvent* event) {
    const auto pts = event->points();
    if (pts.isEmpty()) return;
    const float dpr = window() ? float(window()->effectiveDevicePixelRatio()) : 1.0f;
    std::vector<TouchCommand> cmds;
    cmds.reserve(pts.size());
    for (const auto& pt : pts) {
        const QPointF pos = pt.position();
        if (pt.state() == QEventPoint::Pressed) {
            if (isPointInExclusion(float(pos.x()), float(pos.y()))) continue;
            cmds.push_back({TouchActionType::Begin, pt.id(), float(pos.x()) * dpr, float(pos.y()) * dpr});
        } else if (pt.state() == QEventPoint::Updated) {
            cmds.push_back({TouchActionType::Move, pt.id(), float(pos.x()) * dpr, float(pos.y()) * dpr});
        } else if (pt.state() == QEventPoint::Released) {
            cmds.push_back({TouchActionType::End, pt.id(), float(pos.x()) * dpr, float(pos.y()) * dpr});
        }
    }
    if (!cmds.empty()) {
        enqueue([dpr, cmds = std::move(cmds)](PendingState& p) {
            p.pixelRatio = dpr;
            p.touches.insert(p.touches.end(), cmds.begin(), cmds.end());
        });
    }
    event->accept();
}

void RubyRecaverViewport::mousePressEvent(QMouseEvent* event) {
    const QPointF pos = event->position();
    if (isPointInExclusion(float(pos.x()), float(pos.y()))) {
        m_mouseStartedInExclusion = true;
        event->ignore();
        return;
    }
    m_mouseStartedInExclusion = false;
    m_mouseDragging = true;
    const float dpr = window() ? float(window()->effectiveDevicePixelRatio()) : 1.0f;
    enqueue([dpr, x = float(pos.x()) * dpr, y = float(pos.y()) * dpr](PendingState& p) {
        p.pixelRatio = dpr;
        p.touches.push_back({TouchActionType::Begin, 0, x, y});
    });
    event->accept();
}

void RubyRecaverViewport::mouseMoveEvent(QMouseEvent* event) {
    if (!m_mouseDragging || m_mouseStartedInExclusion) return;
    const QPointF pos = event->position();
    const float dpr = window() ? float(window()->effectiveDevicePixelRatio()) : 1.0f;
    enqueue([dpr, x = float(pos.x()) * dpr, y = float(pos.y()) * dpr](PendingState& p) {
        p.pixelRatio = dpr;
        p.touches.push_back({TouchActionType::Move, 0, x, y});
    });
    event->accept();
}

void RubyRecaverViewport::mouseReleaseEvent(QMouseEvent* event) {
    if (m_mouseStartedInExclusion) {
        m_mouseStartedInExclusion = false;
        return;
    }
    m_mouseDragging = false;
    enqueue([](PendingState& p) {
        p.touches.push_back({TouchActionType::End, 0, 0.0f, 0.0f});
    });
    event->accept();
}

} // namespace ruby::android
