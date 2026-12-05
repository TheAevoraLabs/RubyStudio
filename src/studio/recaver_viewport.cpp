#include "recaver_viewport.h"
#include "studio_theme.h"
#include "ruby/theme/ruby_theme.h"
#include "ruby/editor/native_scene_tools.h"
#include "ruby/editor/filerift_highlighter.h"
#include "tools/rubymesh_meta.h"

#include "caver/component/ModelComponent.h"
#include "caver/component/ComponentManager.h"
#include "caver/component/ComponentOutlet.h"
#include "caver/animation/AnimKeysNode.h"
#include "caver/component/AnimationControllerComponent.h"
#include "caver/component/Body3DComponent.h"
#include "caver/component/EntityComponent.h"
#include "caver/component/HealthComponent.h"
#include "caver/component/GroundMeshComponent.h"
#include "caver/component/SpriteComponent.h"
#include "caver/component/WaterMeshComponent.h"
#include "caver/component/MonsterAI3DComponent.h"
#include "caver/component/NavigationComponents3D.h"
#include "caver/component/PhysicsObjectComponent.h"
#include "caver/component/ProgramComponent.h"
#include "caver/core/Camera.h"
#include "caver/editor/FileRift.h"
#include "caver/component/WorldMeshComponent.h"
#include "caver/editor/EditorSession.h"
#include "caver/editor/EditorViewport.h"
#include "caver/editor/SceneObjectRoles.h"
#include "caver/gui/GameOverlayView.h"
#include "caver/render/RenderingContext.h"
#include "caver/render/WorldMeshAsset.h"
#include "caver/scene/SceneObject.h"
#include "caver/scene/Scene.h"
#include "caver/scene/ObjectTemplate.h"
#include "caver/systems/ObjectLibrary.h"
#include "caver/proto/Scene.pb.h"
#include "tools/scene_loader.h"

#include <QApplication>
#include <QDialog>
#include <QQuickItem>
#include <QQuickTextDocument>
#include <QQuickWidget>
#include <QSignalMapper>
#include <QVBoxLayout>
#include <QDragEnterEvent>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHash>
#include <QKeyEvent>
#include <QMenu>
#include <QCryptographicHash>
#include <QSettings>
#include <QToolTip>
#include <QMimeData>
#include <QOpenGLContext>
#include <QPainter>
#include <QQuaternion>
#include <QtMath>
#include <QtEndian>
#include <array>
#include <cstring>
#include <QSet>
#include <QSurfaceFormat>
#include <QTimer>
#include <QtConcurrentRun>
#include <cmath>
#include <algorithm>
#include <limits>
#include <optional>
#include <utility>

namespace {

using Caver::Editor::ViewportButton;
using Caver::Editor::ViewportKey;

QString runtimeVector(const Caver::Vector3& value) {
    return QStringLiteral("%1, %2, %3").arg(value.x, 0, 'f', 2).arg(value.y, 0, 'f', 2).arg(value.z, 0, 'f', 2);
}

template <class Value, std::size_t Count>
QString runtimeEnum(Value value, const QString (&names)[Count]) {
    const auto index = static_cast<std::size_t>(value);
    return index < Count ? names[index] : QString::number(static_cast<int>(value));
}

boost::intrusive_ptr<Caver::Component> componentForValidation(const Caver::Proto::Component& packet) {
    boost::intrusive_ptr<Caver::Component> component(
        Caver::ComponentFactory::sharedManager()->NewComponentWithClassName(packet.class_name()));
    if (component) component->LoadFromProtobufMessage(packet);
    return component;
}

template <typename FindTarget>
QString checkComponentOutlets(const Caver::Component& component, const Caver::Component* previous,
                              FindTarget findTarget) {
    for (const auto& entry : component.outlets()) {
        const auto& binding = entry.second;
        const int targetId = binding.outlet->identifier();
        if (targetId == 0) continue;
        if (previous) {
            const auto old = previous->outlets().find(entry.first);
            if (old != previous->outlets().end() && old->second.outlet->identifier() == targetId)
                continue;
        }
        auto* target = findTarget(targetId);
        if (!target || !target->ImplementsInterface(binding.outlet->Interface())) {
            return QObject::tr("The %1 outlet cannot use component #%2.")
                .arg(QString::fromStdString(binding.name)).arg(targetId);
        }
    }
    return {};
}

constexpr auto TemplateMime = "application/x-ruby-template";
constexpr auto ModelMime = "application/x-ruby-model";

QStringList modelDropPaths(const QMimeData& mime) {
    QStringList paths;
    for (const auto& url : mime.urls()) {
        if (!url.isLocalFile()) continue;
        const QFileInfo file(url.toLocalFile());
        const auto suffix = file.suffix().toLower();
        if (file.isFile() && (suffix == "glb" || suffix == "pod" || suffix == "wmesh"))
            paths.append(file.absoluteFilePath());
    }
    return paths;
}

QList<ruby::native_scene::TerrainVertex> terrainVertices(const Caver::Editor::EditorViewport& viewport) {
    QList<ruby::native_scene::TerrainVertex> points;
    points.reserve(viewport.MeshPoints().size());
    for (const auto& point : viewport.MeshPoints())
        points.append({{point.position.x, point.position.y}, point.frontDepth, point.backDepth});
    return points;
}

QList<QByteArray> inheritedTerrainComponents(const std::optional<ruby::InspectedSceneObject>& object) {
    QList<QByteArray> components;
    if (!object) return components;
    for (const auto& component : object->components) {
        if (component.origin == ruby::ComponentOrigin::Inherited && component.uniqueId &&
            !component.source.isEmpty())
            components.append(component.source);
    }
    return components;
}

struct TerrainFace {
    std::array<Caver::Vector3, 3> vertices;
    bool surface;
};

QList<TerrainFace> terrainFaces(const QByteArray& preview) {
    using namespace Caver::Proto;
    Component packet;
    if (!packet.ParseFromArray(preview.constData(), preview.size()) ||
        !packet.HasExtension(GroundMeshComponent::extension)) return {};
    QList<TerrainFace> faces;
    const auto& mesh = packet.GetExtension(GroundMeshComponent::extension);
    const auto readFloat = [](const char* bytes) {
        const auto bits = qFromLittleEndian<quint32>(bytes);
        float value;
        std::memcpy(&value, &bits, sizeof(value));
        return value;
    };
    const auto collect = [&](const auto& parts, bool surface) {
        for (int i = 0; i < parts.size(); ++i) {
            const auto& part = parts.Get(i);
            const auto& stream = part.vertices();
            const auto& positions = part.vertex_data();
            const auto& indices = part.index_data();
            if (stream.value_type() != MeshData::VALUE_TYPE_FLOAT || stream.values_per_vertex() != 3 ||
                stream.stride() < 12 || stream.data_offset() < 0) continue;
            const auto readIndex = [&](quint64 index) -> quint64 {
                if (indices.empty()) return index;
                if (part.indices().value_type() == MeshData::VALUE_TYPE_USHORT && index < indices.size() / 2)
                    return qFromLittleEndian<quint16>(indices.data() + index * 2);
                if (part.indices().value_type() == MeshData::VALUE_TYPE_UINT && index < indices.size() / 4)
                    return qFromLittleEndian<quint32>(indices.data() + index * 4);
                return part.num_vertices();
            };
            const auto indexSize = part.indices().value_type() == MeshData::VALUE_TYPE_UINT ? 4 : 2;
            const auto faceCount = std::min<quint64>(part.num_faces(),
                indices.empty() ? part.num_vertices() / 3 : indices.size() / (3 * indexSize));
            for (quint64 face = 0; face < faceCount && faces.size() < 12000; ++face) {
                TerrainFace triangle{{}, surface};
                bool valid = true;
                for (int corner = 0; corner < 3; ++corner) {
                    const auto index = readIndex(face * 3 + corner);
                    const quint64 offset = stream.data_offset() + index * stream.stride();
                    if (index >= part.num_vertices() || offset + 12 > positions.size()) {
                        valid = false;
                        break;
                    }
                    const auto pos = positions.data() + offset;
                    triangle.vertices[corner] = {
                        readFloat(pos),
                        readFloat(pos + 4),
                        readFloat(pos + 8)};
                }
                if (valid) faces.append(triangle);
            }
        }
    };
    collect(mesh.mesh(), true);
    collect(mesh.surface_mesh(), true);
    collect(mesh.front_mesh(), false);
    return faces;
}

Caver::Color engineColor(const char* value) {
    const QColor color(QString::fromLatin1(value));
    return {static_cast<unsigned char>(color.red()), static_cast<unsigned char>(color.green()),
            static_cast<unsigned char>(color.blue()), static_cast<unsigned char>(color.alpha())};
}

class CurrentEngineContext {
public:
    explicit CurrentEngineContext(Caver::RenderingContext* current)
        : previous(Caver::RenderingContext::CurrentContext()) {
        Caver::RenderingContext::SetCurrentContext(current);
    }
    ~CurrentEngineContext() { Caver::RenderingContext::SetCurrentContext(previous); }
private:
    Caver::RenderingContext* previous;
};

const Caver::ObjectLibrary::ObjectTemplateInfo* findTemplate(
    const Caver::ObjectLibrary* library, const std::string& name,
    QSet<const Caver::ObjectLibrary*>& visited) {
    if (!library || visited.contains(library)) return nullptr;
    visited.insert(library);
    const auto match = library->m_templates.find(name);
    if (match != library->m_templates.end()) return &match->second;
    for (const auto& imported : library->m_importedLibraries)
        if (const auto* found = findTemplate(imported.get(), name, visited))
            return found;
    return nullptr;
}

const Caver::ObjectLibrary::ObjectTemplateInfo* findTemplate(
    const Caver::Scene& scene, const std::string& name) {
    QSet<const Caver::ObjectLibrary*> visited;
    return findTemplate(scene.m_objectLibrary.get(), name, visited);
}

bool hasModelCollision(const Caver::Scene& scene, const Caver::SceneObject& object) {
    for (const auto& component : object.m_components)
        if (component->ImplementsInterface(Caver::ModelComponent::Interface()) &&
            scene.m_worldMeshBodyIds.count(component.get()))
            return true;
    return false;
}

bool canAddModelCollision(const Caver::SceneObject& object) {
    for (const auto& component : object.m_components)
        if (component->ImplementsInterface(Caver::ModelComponent::Interface()) &&
            static_cast<const Caver::ModelComponent*>(component.get())->HasStaticModelCollision())
            return true;
    return false;
}

QString cameraBookmarkKey(const QString& scene) {
    auto path = QFileInfo(scene).canonicalFilePath();
    if (path.isEmpty()) path = QFileInfo(scene).absoluteFilePath();
    return QStringLiteral("ruby/studio/editorCamera/%1").arg(QString::fromLatin1(
        QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha256).toHex()));
}

std::optional<ViewportKey> cameraKey(int key) {
    switch (key) {
    case Qt::Key_W: return ViewportKey::Forward;
    case Qt::Key_S: return ViewportKey::Backward;
    case Qt::Key_A: return ViewportKey::Left;
    case Qt::Key_D: return ViewportKey::Right;
    case Qt::Key_Q: return ViewportKey::Down;
    case Qt::Key_E: return ViewportKey::Up;
    case Qt::Key_Shift: return ViewportKey::Fast;
    case Qt::Key_F: return ViewportKey::Frame;
    default: return {};
    }
}

std::optional<ViewportButton> mouseButton(Qt::MouseButton button) {
    switch (button) {
    case Qt::LeftButton: return ViewportButton::Select;
    case Qt::RightButton: return ViewportButton::Look;
    case Qt::MiddleButton: return ViewportButton::Pan;
    default: return {};
    }
}

Caver::GameControlButton gameButton(int key) {
    switch (key) {
    case Qt::Key_Left: return Caver::GameControlButton1;
    case Qt::Key_Right: return Caver::GameControlButton2;
    case Qt::Key_Space: return Caver::GameControlButton3;
    default: return Caver::GameControlButtonNone;
    }
}

}

struct RecaverViewport::State {
    bool meshLodPreview = false;
    std::unique_ptr<Caver::Editor::EditorSession> session = std::make_unique<Caver::Editor::EditorSession>();
    std::unique_ptr<Caver::Editor::EditorViewport> renderer = std::make_unique<Caver::Editor::EditorViewport>(*session);
    std::unique_ptr<ruby::WorldMeshViewportTool> worldMeshTool = std::make_unique<ruby::WorldMeshViewportTool>();
    QElapsedTimer elapsed;
    QTimer timer;
    QString path;
    QString resources;
    QString error;
    QColor canvasColor;
    QColor textColor;
    std::optional<QByteArray> pendingBytes;
    QFutureWatcher<QByteArray> meshBake;
    QByteArray meshSource;
    QList<QByteArray> meshInherited;
    QStringList meshRecipe;
    QStringList meshDiagnostics;
    QList<TerrainFace> terrainOverlayFaces;
    bool mesh2dCollision = false;
    bool terrainMaterialOverlay = false;
    bool terrainCollisionOverlay = false;
    QByteArray meshPreview;
    std::uint64_t meshEditId = 0;
    std::uint64_t meshBakeEditId = 0;
    bool meshBakeRunning = false;
    bool meshPreviewDirty = false;
    bool pendingOpen = false;
    std::optional<QPointF> contextPress;
    unsigned int objectMenuGeneration = 0;
    int contextRow = -1;
    std::optional<QPointF> overlapPress;
    std::optional<QPointF> cameraMarkerPress;
    QSet<int> previewHeroKeys;
    Caver::Editor::ObjectHandle lastSelectedHandle;
    int lastSelection = -1;
    QList<int> lastSelectionSet;
};

RecaverViewport::RecaverViewport(QWidget* parent)
    : QOpenGLWidget(parent), state_(std::make_unique<State>()) {
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setVersion(3, 3);
    format.setDepthBufferSize(24);
    format.setStencilBufferSize(8);
    setFormat(format);
    setFocusPolicy(Qt::StrongFocus);
    setAcceptDrops(true);
    setMouseTracking(true);
    state_->timer.setInterval(16);
    applyStudioTheme();
    state_->worldMeshTool->setOnMeshMutated([this] { commitWorldMeshEdit(true); });
    connect(&state_->timer, &QTimer::timeout, this, qOverload<>(&RecaverViewport::update));
    connect(&state_->meshBake, &QFutureWatcher<QByteArray>::finished, this, [this] {
        state_->meshBakeRunning = false;
        if (state_->meshBakeEditId == state_->meshEditId && state_->renderer &&
            state_->renderer->MeshObject() >= 0)
            state_->meshPreview = state_->meshBake.result();
        update();
    });
}

RecaverViewport::~RecaverViewport() {
    saveCameraBookmark();
    if (context()) disconnect(context(), nullptr, this, nullptr);
    cleanupGL(false);
}

bool RecaverViewport::openScene(const QString& path, const QString& resources, const QByteArray& encoded) {
    return openSceneImpl(path, resources, encoded.isNull() ? nullptr : &encoded);
}

bool RecaverViewport::openSceneBytes(const QString& path, const QString& resources, const QByteArray& encoded) {
    return openSceneImpl(path, resources, &encoded);
}

bool RecaverViewport::openSceneImpl(const QString& path, const QString& resources, const QByteArray* encoded) {
    if (!state_->renderer->Context()) {
        state_->path = path;
        state_->resources = resources;
        state_->pendingBytes = encoded ? std::optional<QByteArray>(*encoded) : std::nullopt;
        state_->pendingOpen = true;
        update();
        return true;
    }

    if (!state_->path.isEmpty() && state_->path != path)
        saveCameraBookmark();
    // A caller outside paintGL must make the widget's share group current.
    QByteArray upgradedBytes;
    bool legacyUpgraded = false;
    const QByteArray* effectiveEncoded = encoded;
    if (!effectiveEncoded && !path.isEmpty()) {
        QFile sceneFile(path);
        if (sceneFile.open(QIODevice::ReadOnly)) {
            const QByteArray raw = sceneFile.readAll();
            upgradedBytes = ruby::native_scene::autoUpgradeLegacyJoltScene(raw, &legacyUpgraded);
            if (legacyUpgraded)
                effectiveEncoded = &upgradedBytes;
        }
    }

    const bool switchContext = QOpenGLContext::currentContext() != context();
    if (switchContext) makeCurrent();
    bool opened;
    {
        const CurrentEngineContext scoped(state_->renderer->Context());
        state_->session->SetResourcesDirectory(resources.toStdString());
        opened = effectiveEncoded
            ? state_->session->OpenSceneBytes(effectiveEncoded->constData(),
                                              static_cast<std::size_t>(effectiveEncoded->size()))
            : state_->session->OpenScene(QFile::encodeName(path).toStdString());
        if (!opened) state_->session->SetResourcesDirectory(state_->resources.toStdString());
    }
    if (switchContext) doneCurrent();
    if (!opened) return fail(tr("Could not open scene %1").arg(path));
    state_->path = path;
    state_->resources = resources;
    state_->error.clear();
    state_->renderer->SceneOpened();
    if (!path.isEmpty()) {
        const auto values = QSettings().value(cameraBookmarkKey(path)).toList();
        if (values.size() == 6) {
            state_->renderer->RestoreCameraBookmark({
                {values[0].toFloat(), values[1].toFloat(), values[2].toFloat()},
                values[3].toFloat(), values[4].toFloat(), values[5].toFloat()});
        }
    }
    clearPendingPicks();
    state_->worldMeshTool->resetSelection();
    reportSelection();
    if (legacyUpgraded) emit sceneModified();
    emit stateChanged();
    update();
    return true;
}

void RecaverViewport::applyStudioTheme() {
    const auto applied = qApp->property(ruby::theme::kAppliedThemeProperty);
    const auto& palette = ruby::theme::get_palette(static_cast<ruby::theme::ThemeId>(applied.toInt()));
    const Caver::Editor::ViewportPalette colors{
        engineColor(palette.bg_darkest), engineColor(palette.bg_medium), engineColor(palette.bg_light),
        engineColor(palette.bg_highlight), engineColor(palette.border), engineColor(palette.text_primary),
        engineColor(palette.text_secondary), engineColor(palette.accent), engineColor(palette.info)
    };
    state_->canvasColor = QColor(colors.background.r, colors.background.g, colors.background.b);
    state_->textColor = QColor(colors.text.r, colors.text.g, colors.text.b);
    state_->renderer->SetPalette(colors);
}

void RecaverViewport::changeEvent(QEvent* event) {
    QOpenGLWidget::changeEvent(event);
    if (event->type() == QEvent::StyleChange || event->type() == QEvent::PaletteChange) {
        applyStudioTheme();
        update();
    }
}

void RecaverViewport::initializeGL() {
    state_->renderer->SetUiFontFile(QFile::encodeName(StudioTheme::inter_font_path()).toStdString());
    connect(context(), &QOpenGLContext::aboutToBeDestroyed, this, [this] { cleanupGL(true); }, Qt::DirectConnection);
    if (!state_->renderer->Initialize([](const char* name) -> Caver::GL3ProcAddress {
            auto* current = QOpenGLContext::currentContext();
            return current ? current->getProcAddress(name) : nullptr;
        })) {
        fail(tr("Could not initialize the ReCaver OpenGL 3.3 viewport."));
        return;
    }
    state_->elapsed.start();
    if (state_->pendingOpen) {
        state_->pendingOpen = false;
        const auto bytes = std::exchange(state_->pendingBytes, std::nullopt);
        openSceneImpl(state_->path, state_->resources, bytes ? &*bytes : nullptr);
    }
}

void RecaverViewport::cleanupGL(bool recreate) {
    if (!state_->renderer->Context()) return;
    const bool lighting = gameLighting();
    // The scene is reloaded from the authoring message when Qt recreates
    // this surface. Simulation state belongs to the old rendering context.
    if (recreate && hasScene()) {
        const auto bytes = sceneBytes();
        if (!bytes.isNull()) {
            state_->pendingBytes = bytes;
            state_->pendingOpen = true;
        }
    }
    makeCurrent();
    {
        const CurrentEngineContext scoped(state_->renderer->Context());
        state_->worldMeshTool->releaseGL();
        state_->session.reset();
    }
    state_->renderer->Release();
    state_->renderer.reset();
    doneCurrent();
    if (recreate) {
        state_->session = std::make_unique<Caver::Editor::EditorSession>();
        state_->session->SetMeshLodPreview(state_->meshLodPreview);
        state_->renderer = std::make_unique<Caver::Editor::EditorViewport>(*state_->session);
        state_->lastSelection = -1;
        state_->lastSelectionSet.clear();
        state_->renderer->SetGameLighting(lighting);
        applyStudioTheme();
    }
}

void RecaverViewport::paintGL() {
    if (!hasScene() || !state_->renderer->Context()) {
        QPainter painter(this);
        painter.fillRect(rect(), state_->canvasColor);
        painter.setPen(state_->textColor);
        painter.drawText(rect().adjusted(16, 0, -16, 0), Qt::AlignCenter | Qt::TextWordWrap,
                         state_->error.isEmpty() ? tr("Loading...") : state_->error);
        return;
    }
    const float seconds = state_->elapsed.restart() / 1000.0f;
    const qreal ratio = devicePixelRatioF();
    const int meshIndex = state_->renderer->MeshObject();
    if (!state_->meshPreview.isEmpty()) {
        if (meshIndex >= 0) {
            const CurrentEngineContext scoped(state_->renderer->Context());
            if (state_->session->SetGroundMeshPreview(state_->session->ObjectAt(meshIndex),
                    state_->meshPreview.constData(), static_cast<std::size_t>(state_->meshPreview.size())))
                state_->terrainOverlayFaces = terrainFaces(state_->meshPreview);
        }
        state_->meshPreview.clear();
    }
    const int prevMeshObj = state_->renderer->MeshObject();
    const int prevMeshVert = state_->renderer->SelectedMeshVertex();
    const int prevMeshCount = static_cast<int>(state_->renderer->MeshPoints().size());
    const int prevMeshTool = state_->renderer->MeshToolMode();

    const auto changes = state_->renderer->Render(defaultFramebufferObject(),
        qRound(width() * ratio), qRound(height() * ratio), width(), height(), seconds);
    if (const auto* camera = state_->session->GetDisplayCamera())
        state_->worldMeshTool->setView(*camera, snapTranslate() ? snapGridStep() : 0.0f);
    state_->worldMeshTool->renderGL(state_->session.get(), selectedObjectIndex(),
                                    qRound(width() * ratio), qRound(height() * ratio), width(), height());
    if (state_->renderer->MeshObject() >= 0) {
        state_->meshPreviewDirty |= changes.meshPreviewChanged;
        // Only queue the latest contour after the current bake completes.
        // Render each completed valid result while the next one is baking.
        if (state_->meshPreviewDirty && !state_->meshBakeRunning) {
            state_->meshPreviewDirty = false;
            const int generator = state_->renderer->MeshGenerator();
            const auto vertices = terrainVertices(*state_->renderer);
            if (generator == rubymeta::GenZenith) {
                // Texture resolution and the recovered random generator are engine-thread state.
                state_->session->WithSceneAssets([&] {
                    state_->meshPreview = ruby::native_scene::previewTerrain(state_->meshSource, vertices, generator);
                });
                if (!state_->meshPreview.isEmpty()) update();
            } else {
                state_->meshBakeRunning = true;
                state_->meshBakeEditId = state_->meshEditId;
                state_->meshBake.setFuture(QtConcurrent::run(
                    ruby::native_scene::previewTerrain, state_->meshSource, vertices, generator));
            }
        }
    } else {
        state_->meshPreviewDirty = false;
        state_->meshSource.clear();
    }
    if (state_->renderer->MeshObject() >= 0 &&
        (state_->terrainMaterialOverlay || state_->terrainCollisionOverlay))
        drawTerrainOverlays();
    if (changes.transformedObject >= 0) reportTransformEdit(changes.transformedObject);
    if (changes.sceneMutated) emit sceneModified();
    if (changes.shapeEdit.object >= 0) {
        const auto edit = changes.shapeEdit;
        // Rebuilding a scene switches the Qt GL context. Commit after painting.
        QMetaObject::invokeMethod(this, [this, edit] { commitShapeEdit(edit); }, Qt::QueuedConnection);
    }
    reportSelection();
    if (changes.simulationChanged) emit stateChanged();
    if (changes.lightingChanged) emit gameLightingChanged(gameLighting());
    if (changes.meshEditRequested)
        QMetaObject::invokeMethod(this, &RecaverViewport::beginMeshEdit, Qt::QueuedConnection);
    if (changes.meshApplyRequested)
        QMetaObject::invokeMethod(this, &RecaverViewport::applyMeshEdit, Qt::QueuedConnection);
    if (prevMeshObj != state_->renderer->MeshObject() ||
        prevMeshVert != state_->renderer->SelectedMeshVertex() ||
        prevMeshCount != static_cast<int>(state_->renderer->MeshPoints().size()) ||
        prevMeshTool != state_->renderer->MeshToolMode() ||
        changes.meshPreviewChanged) {
        emit meshEditChanged();
    }
}

void RecaverViewport::drawTerrainOverlays() {
    const auto handle = state_->session->ObjectAt(state_->renderer->MeshObject());
    const auto* object = state_->session->FindObject(handle);
    const auto* camera = state_->session->GetDisplayCamera();
    if (!object || !camera) return;
    const auto matrix = object->WorldMatrix();
    const auto forward = camera->ForwardDirection();
    const Caver::Rectangle screen{0, 0, float(width()), float(height())};
    const auto project = [&](const Caver::Vector3& point) -> std::optional<QPointF> {
        const Caver::Vector4 local{point.x, point.y, point.z, 1};
        Caver::Vector4 world{};
        C_Matrix4Vector4Mul(matrix.m, &local.x, &world.x);
        const float depth = (world.x - camera->m_position.x) * forward.x +
                            (world.y - camera->m_position.y) * forward.y +
                            (world.z - camera->m_position.z) * forward.z;
        if (!(depth > camera->m_nearP)) return {};
        const auto pos = camera->ScreenPointFromWorldPosition({world.x, world.y, world.z}, screen, nullptr);
        if (!std::isfinite(pos.x) || !std::isfinite(pos.y)) return {};
        return QPointF(pos.x, height() - pos.y);
    };

    QPainter painter(this);
    const bool jolt = state_->session->GetScene()->GetWorld3DSession();
    const QColor collision(255, 188, 88, 200);
    if (state_->terrainMaterialOverlay || (state_->terrainCollisionOverlay && jolt)) {
        for (const auto& face : state_->terrainOverlayFaces) {
            const auto a = project(face.vertices[0]);
            const auto b = project(face.vertices[1]);
            const auto c = project(face.vertices[2]);
            if (!a || !b || !c) continue;
            const QPolygonF triangle{*a, *b, *c};
            if (state_->terrainMaterialOverlay) {
                painter.setPen(Qt::NoPen);
                painter.setBrush(face.surface ? QColor(20, 222, 177, 52) : QColor(104, 148, 255, 46));
                painter.drawPolygon(triangle);
            }
            if (state_->terrainCollisionOverlay && jolt) {
                painter.setPen(QPen(collision, 1));
                painter.setBrush(Qt::NoBrush);
                painter.drawPolygon(triangle);
            }
        }
    }
    if (state_->terrainCollisionOverlay && !jolt && state_->mesh2dCollision) {
        painter.setPen(QPen(collision, 2, Qt::DashLine));
        const auto& points = state_->renderer->MeshPoints();
        for (std::size_t i = 0; i < points.size(); ++i) {
            const auto& a = points[i].position;
            const auto& b = points[(i + 1) % points.size()].position;
            const auto p = project({a.x, a.y, 0});
            const auto q = project({b.x, b.y, 0});
            if (p && q) painter.drawLine(*p, *q);
        }
    }
}

bool RecaverViewport::hasScene() const { return state_->session->GetScene() != nullptr; }
QString RecaverViewport::errorString() const { return state_->error; }
bool RecaverViewport::isPlaying() const { return state_->session->IsPlaying(); }
bool RecaverViewport::isSimulating() const { return state_->session->IsSimulating(); }

bool RecaverViewport::evaluateSimulationLua(const QString& source, QString& output) {
    makeCurrent();
    std::string result;
    bool ok;
    {
        const CurrentEngineContext scoped(state_->renderer->Context());
        ok = state_->session->EvaluateSimulationLua(source.toStdString(), result);
    }
    doneCurrent();
    output = QString::fromStdString(result);
    update();
    return ok;
}

ruby::RuntimeSnapshot RecaverViewport::runtimeSnapshot(const QString& target) const {
    ruby::RuntimeSnapshot snapshot;
    const auto* scene = state_->session->GetScene();
    if (!scene) return snapshot;

    const bool simulating = isSimulating();
    const bool threeDimensional = scene->IsWorld3DActive();
    const auto simulation = simulating ? (isPlaying() ? tr("Playing") : tr("Paused")) : tr("Authoring");
    snapshot.status = tr("%1 · %2 · Read-only").arg(simulation, threeDimensional ? tr("3D") : tr("2.5D"));
    const auto flag = [this](bool value) { return value ? tr("Yes") : tr("No"); };

    const auto& named = scene->m_objectsByIdentifier;
    snapshot.namedObjects.reserve(named.size());
    for (const auto& entry : named)
        snapshot.namedObjects.append(QString::fromStdString(entry.first));
    ruby::RuntimeSection world{tr("Scene"), {
        {tr("Simulation frame"), QString::number(scene->m_frameCounter)},
        {tr("Named objects"), QString::number(named.size())},
        {tr("Active objects"), QString::number(scene->_list232.size())},
        {tr("Collision backend"), threeDimensional ? tr("Jolt") : tr("Legacy 2.5D")},
    }};
    if (const auto* physics = scene->GetWorld3DSession()) {
        const auto counts = physics->GetRuntimeCounts();
        world.fields.append({tr("Rigid bodies"), QString::number(counts.rigidBodies)});
        world.fields.append({tr("Character controllers"), QString::number(counts.characters)});
        world.fields.append({tr("Static mesh colliders"), QString::number(scene->m_worldMeshBodyIds.size())});
        world.fields.append({tr("World gravity"), runtimeVector(physics->GetGravity())});
    }
    snapshot.sections.append(std::move(world));
    snapshot.sections.append({tr("Lua VM"), {
        {tr("Root state loaded"), flag(scene->m_rootState.GetLuaState() != nullptr)},
        {tr("Direct child programs"), QString::number(scene->m_rootState.ChildProgramCount())},
        {tr("Child updates enabled"), flag(scene->m_childStatesEnabled)},
    }});

    if (const auto* camera = state_->session->GetDisplayCamera()) {
        ruby::RuntimeSection view{tr("Viewport Camera"), {
            {tr("Position"), runtimeVector(camera->m_position)},
            {tr("Forward"), runtimeVector(camera->ForwardDirection())},
            {tr("Projection"), camera->m_isOrtho ? tr("Orthographic") : tr("Perspective")},
            {tr("Clip planes"), tr("%1 to %2").arg(camera->m_nearP).arg(camera->m_farP)},
        }};
        if (!camera->m_isOrtho)
            view.fields.append({tr("Vertical FOV"), tr("%1°").arg(qRadiansToDegrees(camera->m_fov), 0, 'f', 1)});
        snapshot.sections.append(std::move(view));
    }
    if (state_->renderer->Context() && isValid()) {
        const auto format = context()->format();
        snapshot.sections.append({tr("Renderer"), {
            {tr("Pipeline"), tr("ReCaver GL3")},
            {tr("OpenGL context"), tr("%1.%2").arg(format.majorVersion()).arg(format.minorVersion())},
            {tr("Framebuffer"), tr("%1 × %2 px").arg(qRound(width() * devicePixelRatioF())).arg(qRound(height() * devicePixelRatioF()))},
            {tr("Game lighting"), flag(gameLighting())},
        }});
    }

    const Caver::SceneObject* object = nullptr;
    auto lookup = target.toStdString();
    if (lookup.empty() && state_->renderer->IsPreviewHeroSelected()) {
        object = state_->session->PreviewHero();
    } else if (lookup.empty()) {
        const int index = selectedObjectIndex();
        if (index >= 0) object = state_->session->FindObject(state_->session->ObjectAt(index));
        if (object && simulating) lookup = object->m_identifier;
    }
    if (!lookup.empty()) {
        const auto found = named.find(lookup);
        object = found == named.end() ? nullptr : found->second.get();
    }
    if (!object || object->m_scene != scene) return snapshot;

    const auto identifier = QString::fromStdString(object->m_identifier);
    const auto* tmpl = object->m_template.get();
    snapshot.sections.append({tr("Object"), {
        {tr("Identifier"), identifier.isEmpty() ? tr("Unnamed") : identifier},
        {tr("Template"), tmpl ? QString::fromStdString(tmpl->m_identifier) : tr("Standalone")},
        {tr("Position"), runtimeVector(object->m_position)},
        {tr("Hidden"), flag(object->isHidden())},
        {tr("Components"), QString::number(object->m_components.size())},
    }});
    const auto* health = static_cast<const Caver::HealthComponent*>(
        object->ComponentWithInterface(Caver::HealthComponent::Interface()));
    if (health)
        snapshot.sections.append({tr("Health"), {
            {tr("Current / maximum"), tr("%1 / %2").arg(health->m_currentHealth).arg(health->m_maxHealth)},
            {tr("Dead"), flag(health->m_dead)},
        }});

    const auto* body = static_cast<const Caver::Body3DComponent*>(
        object->ComponentWithInterface(Caver::Body3DComponent::Interface()));
    if (body) {
        const QString modes[] = {tr("Static"), tr("Dynamic"), tr("Kinematic"), tr("Character")};
        const QString shapes[] = {tr("Box"), tr("Capsule"), tr("Sphere"), tr("Mesh")};
        const auto handle = body->GetBodyId();
        const bool character = body->GetMode() == Caver::Body3DMode::Character;
        const auto* physics = body->GetWorldSession();
        const bool bound = handle && physics && (character ? physics->HasCharacter(handle) : physics->HasBody(handle));
        Caver::Vector3 velocity = body->GetVelocity();
        if (bound) {
            if (character) velocity = physics->GetCharacterVelocity(handle);
            else physics->GetBodyVelocity(handle, &velocity);
        }
        ruby::RuntimeSection bodySection{tr("Body3D"), {
            {tr("Mode"), runtimeEnum(body->GetMode(), modes)},
            {tr("Shape"), runtimeEnum(body->GetShapeType(), shapes)},
            {tr("Jolt handle"), bound ? QString::number(handle) : tr("Unbound")},
            {tr("Velocity"), runtimeVector(velocity)},
            {tr("Collision layer"), QStringLiteral("0x%1").arg(body->GetCollisionLayer(), 0, 16)},
            {tr("Collision mask"), QStringLiteral("0x%1").arg(body->GetCollisionMask(), 0, 16)},
        }};
        if (bound && character) {
            bodySection.fields.append({tr("Grounded"), flag(body->IsOnFloor())});
            bodySection.fields.append({tr("Wall contact"), flag(body->IsOnWall())});
            bodySection.fields.append({tr("Ceiling contact"), flag(body->IsOnCeiling())});
            bodySection.fields.append({tr("Foot position"), runtimeVector(body->CharacterFootPosition())});
            bodySection.fields.append({tr("Real velocity"), runtimeVector(body->GetRealVelocity())});
            if (body->IsOnFloor())
                bodySection.fields.append({tr("Floor normal"), runtimeVector(body->GetFloorNormal())});
        }
        snapshot.sections.append(std::move(bodySection));
    }

    const Caver::PhysicsObjectState* legacy = nullptr;
    if (const auto* entity = static_cast<const Caver::EntityComponent*>(
            object->ComponentWithInterface(Caver::EntityComponent::Interface())))
        legacy = &entity->m_physicsState;
    else if (const auto* physics = static_cast<const Caver::PhysicsObjectComponent*>(
                 object->ComponentWithInterface(Caver::PhysicsObjectComponent::Interface())))
        legacy = &physics->m_state;
    if (legacy) {
        const auto velocity = legacy->velocity();
        snapshot.sections.append({tr("Legacy Physics State"), {
            {tr("Enabled"), flag(legacy->m_enabled)},
            {tr("Velocity XY"), QStringLiteral("%1, %2").arg(velocity.x, 0, 'f', 2).arg(velocity.y, 0, 'f', 2)},
            {tr("Gravity"), QString::number(legacy->m_gravity)},
        }});
    }

    if (const auto* ai = static_cast<const Caver::MonsterAI3DComponent*>(
            object->ComponentWithInterface(Caver::MonsterAI3DComponent::Interface()))) {
        const QString states[] = {tr("Idle"), tr("Chase"), tr("Strafe"), tr("Attack"), tr("Leap"),
            tr("Dead"), tr("Windup"), tr("Charge"), tr("Stunned"), tr("Swoop"), tr("Hop"), tr("Retreat")};
        const QString archetypes[] = {tr("Ground Walker"), tr("Flying Bat"), tr("Bouncer"), tr("Charger"),
            tr("Shooter"), tr("Snapping"), tr("Static"), tr("Skelly"), tr("Generic"), tr("Lua Driven")};
        const auto navigation = ai->GetRuntimeNavigation();
        const auto* candidate = simulating ? ai->FindTarget() : nullptr;
        auto targetText = candidate ? QString::fromStdString(candidate->m_identifier) : tr("None");
        if (targetText.isEmpty()) targetText = tr("Unnamed");
        snapshot.sections.append({tr("Monster AI 3D"), {
            {tr("Archetype"), runtimeEnum(ai->GetArchetype(), archetypes)},
            {tr("State"), runtimeEnum(ai->GetState(), states)},
            {tr("Target lookup"), targetText},
            {tr("Move intent"), runtimeVector(navigation.moveIntent)},
            {tr("Move goal"), navigation.hasMoveGoal ? runtimeVector(navigation.moveGoal) : tr("None")},
            {tr("Waypoints traversed"), tr("%1 / %2").arg(navigation.nextWaypoint).arg(navigation.waypointCount)},
            {tr("Lua behavior started"), flag(navigation.luaStarted)},
        }});
    }
    if (const auto* agent = static_cast<const Caver::NavigationAgent3DComponent*>(
            object->ComponentWithInterface(Caver::NavigationAgent3DComponent::Interface()))) {
        const auto* scene = object->m_scene;
        snapshot.sections.append({tr("Navigation Agent 3D"), {
            {tr("Enabled"), flag(agent->Enabled())},
            {tr("Status"), scene && scene->Is3DSession()
                ? QString::fromLatin1(Caver::NavigationStatusName(agent->Status())) : tr("Inactive in this scene mode")},
            {tr("Destination"), agent->HasDestination() ? runtimeVector(agent->Destination()) : tr("None")},
        }});
    }
    if (const auto* controller = static_cast<const Caver::AnimationControllerComponent*>(
            object->ComponentWithInterface(Caver::AnimationControllerComponent::Interface()))) {
        ruby::RuntimeSection animation{tr("Animation"), {
            {tr("Default clip outlet ID"), QString::number(controller->m_defaultAnimationOutlet.identifier())},
            {tr("Self-updating"), flag(controller->m_selfUpdate)},
            {tr("Blending"), flag(static_cast<bool>(controller->m_currentBlend))},
        }};
        const auto* clip = dynamic_cast<const Caver::AnimKeysNode*>(controller->m_currentNode.get());
        if (clip) {
            if (clip->m_animation) animation.fields.append({tr("Clip"), QString::fromStdString(clip->m_animation->name)});
            animation.fields.append({tr("Keyframe"), QString::number(clip->m_currentFrame)});
            animation.fields.append({tr("Looping"), flag(clip->m_loop)});
        }
        snapshot.sections.append(std::move(animation));
    }
    ruby::RuntimeSection programs{tr("Object Programs"), {}};
    for (const auto& component : object->m_components) {
        if (!component->ImplementsInterface(Caver::ProgramComponent::Interface())) continue;
        const auto& program = static_cast<const Caver::ProgramComponent&>(*component);
        const auto* state = program.m_programState.get();
        auto status = tr("Not started");
        if (!program.m_enabled) status = tr("Disabled");
        else if (state && state->IsFinished()) status = tr("Finished");
        else if (state && state->IsWaitingForTimer()) status = tr("Waiting %1 s").arg(state->RemainingWaitTime(), 0, 'f', 2);
        else if (state) status = tr("Active");
        programs.fields.append({tr("Program #%1").arg(program.m_identifier), status});
    }
    if (!programs.fields.isEmpty()) snapshot.sections.append(std::move(programs));
    return snapshot;
}
bool RecaverViewport::gameLighting() const { return state_->renderer->GameLighting(); }

void RecaverViewport::setMeshLodPreview(bool enabled) {
    state_->meshLodPreview = enabled;
    state_->session->SetMeshLodPreview(enabled);
    update();
}

void RecaverViewport::setGameLighting(bool enabled) {
    if (gameLighting() == enabled) return;
    state_->renderer->SetGameLighting(enabled);
    emit gameLightingChanged(enabled);
    update();
}

bool RecaverViewport::fail(const QString& message) {
    state_->error = message;
    emit errorOccurred(message);
    update();
    return false;
}

bool RecaverViewport::play() {
    if (!hasScene()) return false;
    if (state_->renderer->MeshObject() >= 0) {
        emit errorOccurred(tr("Apply or cancel the mesh edit before starting simulation."));
        return false;
    }
    resetInput();
    makeCurrent();
    bool started;
    {
        const CurrentEngineContext scoped(state_->renderer->Context());
        started = state_->session->Play();
    }
    doneCurrent();
    if (!started) return fail(tr("Could not start scene simulation."));
    emit stateChanged();
    update();
    return true;
}

void RecaverViewport::pause() {
    if (!isPlaying()) return;
    resetInput();
    state_->session->Pause();
    emit stateChanged();
    update();
}

bool RecaverViewport::stop() {
    if (!hasScene()) return false;
    if (!isSimulating()) return true;
    resetInput();
    makeCurrent();
    {
        const CurrentEngineContext scoped(state_->renderer->Context());
        state_->session->Stop();
    }
    doneCurrent();
    emit stateChanged();
    update();
    return true;
}

bool RecaverViewport::saveScene(const QString& path) {
    const auto bytes = sceneBytes();
    return !bytes.isNull() && av::scene_save_bytes(QFile::encodeName(path).toStdString(),
        {bytes.constData(), static_cast<std::size_t>(bytes.size())});
}

QByteArray RecaverViewport::sceneBytes() const {
    std::string bytes;
    if (!state_->session->SaveSceneBytes(&bytes)) return {};
    return QByteArray(bytes.data(), static_cast<qsizetype>(bytes.size()));
}

int RecaverViewport::objectCount() const { return static_cast<int>(state_->session->ObjectCount()); }

QString RecaverViewport::objectName(int index) const {
    if (index < 0 || index >= objectCount()) return {};
    const auto* object = state_->session->FindObject(state_->session->ObjectAt(index));
    return object ? QString::fromStdString(object->m_identifier) : QString();
}

bool RecaverViewport::setObjectIdentity(int index, const QString* name, const bool* hidden) {
    if (isSimulating() || hasPlacementDraft() || index < 0) return false;
    const auto* object = state_->session->FindObject(state_->session->ObjectAt(index));
    if (!object || object->IsInLockedGroup()) return false;
    return applySceneEdit(ruby::native_scene::editObjectIdentity(sceneBytes(), index, name, hidden), index);
}

QString RecaverViewport::objectComponentSearchText(int index) const {
    if (index < 0 || index >= objectCount()) return {};
    const auto* object = state_->session->FindObject(state_->session->ObjectAt(index));
    if (!object) return {};
    QStringList terms;
    if (object->m_template)
        terms.append(QString::fromStdString(object->m_template->m_identifier));
    for (const auto& component : object->m_components) {
        terms.append(QString::fromStdString(component->className()));
        if (!component->m_label.empty())
            terms.append(QString::fromStdString(component->m_label));
    }
    return terms.join(' ');
}

QStringList RecaverViewport::objectGroupNames(int index) const {
    if (index < 0) return {};
    const auto* object = state_->session->FindObject(state_->session->ObjectAt(index));
    QStringList groups;
    if (!object || !object->m_groups) return groups;
    for (int i = 0; i < object->m_groups->m_count; ++i) {
        const auto* group = object->m_groups->m_items[i];
        if (group && !group->identifier().empty())
            groups.append(QString::fromStdString(group->identifier()));
    }
    groups.sort(Qt::CaseInsensitive);
    return groups;
}

std::optional<ruby::InspectedSceneObject> RecaverViewport::inspectObject(int index) const {
    if (index < 0 || index >= objectCount()) return std::nullopt;
    const auto* object = state_->session->FindObject(state_->session->ObjectAt(index));
    if (!object) return std::nullopt;

    Caver::Proto::SceneObject authored;
    const auto scene = sceneBytes();
    const auto bytes = ruby::native_scene::serializedObject(scene, index);
    if (bytes.isNull() || !authored.ParseFromArray(bytes.constData(), bytes.size()))
        return std::nullopt;

    ruby::InspectedSceneObject inspection;
    inspection.sceneIndex = index;
    using Role = Caver::Editor::SceneObjectRole;
    const auto role = state_->renderer->ObjectRole(index);
    if (role != Role::Anchor)
        inspection.roleLabel = QString::fromUtf8(Caver::Editor::SceneObjectRoleInfo(role).label);
    inspection.name = QString::fromStdString(authored.identifier());
    inspection.templateName = QString::fromStdString(authored.template_name());
    inspection.templateResolved = bool(object->m_template);
    const auto handle = state_->session->ObjectAt(index);
    if (state_->session->IsGroundMeshObject(handle))
        inspection.shapeReadOnlyReason = tr("GroundMesh collision is generated by the terrain tool.");
    else if (!state_->session->CanEditObjectShape(handle) && !object->IsInLockedGroup() && !isSimulating())
        inspection.shapeReadOnlyReason = tr("Unlink this object or make a unique scene template to edit its geometry.");
    inspection.locked = object->IsInLockedGroup();
    inspection.modelCollision = hasModelCollision(*state_->session->GetScene(), *object);
    inspection.canAddModelCollision = !inspection.modelCollision && !inspection.locked &&
        !isSimulating() && canAddModelCollision(*object);
    inspection.hidden = authored.hidden();
    if (authored.has_local_aabb())
        inspection.bounds = QByteArray::fromStdString(authored.local_aabb().SerializeAsString());
    if (authored.has_on_load())
        inspection.onLoad = QByteArray::fromStdString(authored.on_load().SerializeAsString());

    const auto definition = sourceTemplateDefinition(index, scene);
    inspection.templateSourceAvailable = !definition.isEmpty();
    if (object->m_template) {
        const auto name = QString::fromStdString(object->m_template->m_identifier);
        inspection.templateCollision = name.endsWith("_co");
        inspection.sceneTemplate = object->m_template->m_library == state_->session->GetScene()->m_objectLibrary.get();
        const auto path = QString::fromStdString(state_->session->TemplateLibraryPath(state_->session->ObjectAt(index)));
        if (!path.isEmpty())
            inspection.templateSourcePath = QFileInfo(path).canonicalFilePath();
    }

    const auto describe = [](const Caver::Proto::Component& component, const QByteArray& source,
                             ruby::ComponentOrigin origin, int localIndex = -1) {
        return ruby::InspectedComponent{
            QString::fromStdString(component.class_name()),
            QString::fromStdString(component.label()),
            component.has_identifier() ? std::optional<int>(component.identifier()) : std::nullopt,
            source, origin, localIndex
        };
    };

    QHash<int, int> templateIds;
    QHash<int, int> templateParents;
    QList<ruby::InspectedComponent> sources;
    for (const auto& raw : ruby::native_scene::serializedComponents(ruby::native_scene::templateObject(definition))) {
        Caver::Proto::Component component;
        if (!component.ParseFromArray(raw.constData(), raw.size())) continue;
        sources.append(describe(component, raw, ruby::ComponentOrigin::Inherited));
        ++templateIds[component.identifier()];
        if (component.parent_component_identifier() != 0)
            templateParents.insert(component.identifier(), component.parent_component_identifier());
    }

    QHash<int, int> localIds;
    const auto packets = ruby::native_scene::serializedComponents(bytes);
    for (int i = 0; i < authored.component_size() && i < packets.size(); ++i) {
        const auto& component = authored.component(i);
        ++localIds[component.identifier()];
        const bool overridden = templateIds.contains(component.identifier());
        inspection.components.append(describe(component, packets[i],
            overridden ? ruby::ComponentOrigin::Override : ruby::ComponentOrigin::Local, i));
    }

    std::vector<boost::intrusive_ptr<Caver::Component>> inherited;
    object->GetTemplateComponents(&inherited);
    QHash<int, int> inheritedIds;
    for (const auto& component : inherited)
        ++inheritedIds[component->m_identifier];
    QSet<int> activeParents;
    for (auto it = templateParents.cbegin(); it != templateParents.cend(); ++it) {
        if (inheritedIds.contains(it.key())) activeParents.insert(it.value());
    }
    for (const auto& source : sources) {
        if (source.id && !localIds.contains(*source.id) && inheritedIds.contains(*source.id))
            inspection.components.append(source);
    }
    for (const auto& component : inherited) {
        if (templateIds.contains(component->m_identifier)) continue;
        inspection.components.append({QString::fromStdString(component->className()), {},
                                      component->m_identifier, {}, ruby::ComponentOrigin::Inherited});
    }
    const auto addAsset = [](QStringList& references, const std::string& name) {
        const auto key = QString::fromStdString(name);
        if (!key.isEmpty() && !references.contains(key)) references.append(key);
    };
    for (auto& component : inspection.components) {
        using namespace Caver::Proto;
        Component packet;
        if (!component.source.isEmpty() && packet.ParseFromArray(component.source.constData(), component.source.size())) {
            if (packet.HasExtension(ModelComponent::extension))
                addAsset(inspection.meshes, packet.GetExtension(ModelComponent::extension).name());
            if (packet.HasExtension(BackgroundComponent::extension))
                addAsset(inspection.backgrounds, packet.GetExtension(BackgroundComponent::extension).texture_name());
            if (packet.HasExtension(SpriteComponent::extension))
                addAsset(inspection.textures, packet.GetExtension(SpriteComponent::extension).texture_name());
            if (packet.HasExtension(TextureMappingComponent::extension))
                addAsset(inspection.textures, packet.GetExtension(TextureMappingComponent::extension).texture_name());
            if (packet.HasExtension(ParticleComponent::extension))
                addAsset(inspection.textures, packet.GetExtension(ParticleComponent::extension).texture_name());
            if (packet.HasExtension(GroundMeshComponent::extension)) {
                const auto& mesh = packet.GetExtension(GroundMeshComponent::extension);
                const auto addTextures = [&](const auto& surfaces) {
                    for (int i = 0; i < surfaces.size(); ++i)
                        addAsset(inspection.textures, surfaces.Get(i).material().texture().name());
                };
                addTextures(mesh.mesh());
                addTextures(mesh.front_mesh());
                addTextures(mesh.surface_mesh());
            }
        }
        if (!component.id || *component.id <= 0) continue;
        component.uniqueId = component.origin == ruby::ComponentOrigin::Inherited
            ? templateIds.value(*component.id) == 1 && inheritedIds.value(*component.id) == 1
            : localIds.value(*component.id) == 1 &&
              (component.origin != ruby::ComponentOrigin::Override || templateIds.value(*component.id) == 1);
        component.templateDependent = component.origin == ruby::ComponentOrigin::Inherited &&
            (templateParents.contains(*component.id) || activeParents.contains(*component.id));
    }
    QStringList preferred;
    switch (role) {
    case Role::Spawn: preferred = {"SpawnPoint"}; break;
    case Role::Portal: preferred = {"Portal"}; break;
    case Role::PointLight:
    case Role::LightRig: preferred = {"Light"}; break;
    case Role::CameraRegion: preferred = {"UtilityShape", "CollisionShape"}; break;
    case Role::TeleportRegion:
    case Role::Trigger:
    case Role::Collider: preferred = {"CollisionShape"}; break;
    case Role::UtilityShape: preferred = {"UtilityShape"}; break;
    case Role::Effects: preferred = {"FireEmitter", "ParticleEmitter", "SimpleGlow"}; break;
    case Role::Audio: preferred = {"SoundEffect"}; break;
    case Role::Program: preferred = {"Program"}; break;
    case Role::Trigger3D: preferred = {"Trigger3D"}; break;
    case Role::Anchor:
    case Role::TeleportDestination: break;
    }
    for (const auto& name : preferred) {
        const auto item = std::find_if(inspection.components.cbegin(), inspection.components.cend(),
            [&name](const auto& candidate) {
                return !candidate.source.isEmpty() &&
                    (candidate.className == name || candidate.className == name + "Component");
            });
        if (item != inspection.components.cend()) {
            inspection.roleComponent = static_cast<int>(item - inspection.components.cbegin());
            break;
        }
    }
    return inspection;
}

QByteArray RecaverViewport::sourceTemplateDefinition(int index, const QByteArray& scene) const {
    const auto handle = state_->session->ObjectAt(index);
    const auto* object = state_->session->FindObject(handle);
    if (!object || !object->m_template) return {};
    const auto name = QString::fromStdString(object->m_template->m_identifier);
    if (object->m_template->m_library == state_->session->GetScene()->m_objectLibrary.get())
        return ruby::native_scene::serializedTemplate(ruby::native_scene::serializedObjectLibrary(scene), name);
    QFile library(QString::fromStdString(state_->session->TemplateLibraryPath(handle)));
    return library.open(QIODevice::ReadOnly)
        ? ruby::native_scene::serializedTemplate(library.readAll(), name) : QByteArray();
}

QStringList RecaverViewport::componentClasses() const {
    Caver::DefaultComponents::RegisterAll();
    const auto& registry = *Caver::ComponentFactory::sharedManager();
    QStringList classes;
    for (const auto& name : registry.m_classNames) {
        const auto key = QString::fromStdString(name);
        if (key.endsWith("Component") && registry.m_creators.count(key.chopped(9).toStdString()))
            continue;
        classes.append(key);
    }
    classes.removeDuplicates();
    classes.sort(Qt::CaseInsensitive);
    return classes;
}

static bool isLegacyShapePacket(const Caver::Proto::Component& packet) {
    return packet.HasExtension(Caver::Proto::ShapeComponent::extension) ||
           packet.HasExtension(Caver::Proto::CollisionShapeComponent::extension);
}

bool RecaverViewport::appendComponents(const QList<int>& indices, const QList<QByteArray>& components,
                                       QString& error) {
    if (indices.isEmpty() || components.isEmpty() ||
        isSimulating() || hasPlacementDraft()) {
        error = tr("Select an editable scene object before adding components.");
        return false;
    }

    bool addsShape = false;
    QList<int> sourceIds;
    QSet<int> copied;
    QHash<int, boost::intrusive_ptr<Caver::Component>> bundleTargets;
    QList<boost::intrusive_ptr<Caver::Component>> bundle;
    for (const auto& bytes : components) {
        Caver::Proto::Component component;
        if (!component.ParseFromArray(bytes.constData(), bytes.size()) || component.class_name().empty() ||
            (component.identifier() > 0 && copied.contains(component.identifier()))) {
            error = tr("The component bundle contains invalid or ambiguous IDs.");
            return false;
        }
        addsShape |= isLegacyShapePacket(component);
        if (component.identifier() > 0) copied.insert(component.identifier());
        sourceIds.append(component.identifier());
        if (auto native = componentForValidation(component)) {
            if (component.identifier() > 0) bundleTargets.insert(component.identifier(), native);
            bundle.append(std::move(native));
        }
    }
    for (const auto& component : bundle) {
        error = checkComponentOutlets(*component, nullptr, [&](int id) { return bundleTargets.value(id).get(); });
        if (!error.isEmpty()) return false;
    }
    for (const auto& bytes : components) {
        for (const int link : Caver::FileRift::ComponentReferences(bytes.toStdString())) {
            if (!copied.contains(link)) {
                error = tr("The component bundle is missing dependency #%1.").arg(link);
                return false;
            }
        }
    }

    auto next = sceneBytes();
    for (const auto index : indices) {
        const auto handle = state_->session->ObjectAt(index);
        const auto* object = state_->session->FindObject(handle);
        if (!object || object->IsInLockedGroup()) {
            error = tr("The selection contains a locked or unavailable object.");
            return false;
        }
        if (addsShape && !state_->session->CanEditObjectShape(handle)) {
            error = state_->session->IsGroundMeshObject(handle)
                ? tr("Use the terrain tool to change GroundMesh collision.")
                : tr("Unlink this object or make a unique scene template before adding shapes.");
            return false;
        }
        int highest = 99;
        const auto reserve = [&highest](const auto& list) {
            for (const auto& component : list)
                highest = std::max(highest, component->m_identifier);
        };
        reserve(object->m_components);
        if (object->m_template) reserve(object->m_template->m_components);
        for (const auto& raw : ruby::native_scene::serializedComponents(
                 ruby::native_scene::serializedObject(next, index))) {
            Caver::Proto::Component component;
            if (component.ParseFromArray(raw.constData(), raw.size()))
                highest = std::max(highest, component.identifier());
        }
        if (highest > std::numeric_limits<int>::max() - components.size()) {
            error = tr("This object has exhausted its component IDs.");
            return false;
        }
        std::map<int, int> remap;
        for (int i = 0; i < sourceIds.size(); ++i) {
            if (sourceIds[i] > 0) remap.emplace(sourceIds[i], highest + i + 1);
        }
        QList<QByteArray> appended;
        for (int i = 0; i < components.size(); ++i) {
            std::string rewritten;
            const auto& source = components[i];
            if (!Caver::FileRift::RemapComponentReferences(source.toStdString(), remap, rewritten)) {
                error = tr("Could not remap component references.");
                return false;
            }
            const auto packet = ruby::native_scene::withComponentId(
                QByteArray::fromStdString(rewritten), highest + i + 1);
            if (packet.isEmpty()) return false;
            appended.append(packet);
        }
        next = ruby::native_scene::editComponents(next, index, -1, {}, appended);
        if (next.isNull()) {
            error = tr("Could not write components to the scene.");
            return false;
        }
    }
    const int primary = selectedObjectIndex();
    if (!applySceneEdit(next, primary)) {
        error = tr("ReCaver could not reload the component changes.");
        return false;
    }
    if (indices.size() > 1) selectObjects(indices, primary);
    return true;
}

void RecaverViewport::openLuaHookEditor(int index, QWidget* parent, std::optional<int> componentId,
                                        const std::vector<int>& preferredPath) {
    const auto object = inspectObject(index);
    if (!object || object->locked || isSimulating() || hasPlacementDraft()) return;
    const auto originalScene = sceneBytes();

    struct Target {
        std::optional<ruby::InspectedComponent> component;
        QByteArray data;
        Caver::FileRift::LuaHook hook;
        QString readOnlyReason;
    };
    std::vector<Target> targets;
    QVariantList choices;
    int preferred = -1;
    const auto collect = [&](const QByteArray& data, const char* type, const QString& label,
                             const std::optional<ruby::InspectedComponent>& component, const QString& readOnlyReason = {}) {
        for (const auto& hook : Caver::FileRift::LuaHooks(data.toStdString(), type)) {
            if (preferred < 0 && component && componentId && component->id == componentId &&
                (preferredPath.empty() || preferredPath == hook.path))
                preferred = static_cast<int>(targets.size());
            targets.push_back({component, data, hook, readOnlyReason});
            const QString state = hook.bytecodeOnly ? tr("Compiled only")
                : hook.source.empty() ? tr("Empty") : tr("Has script");
            choices.append(QVariantMap{{"label", label + QStringLiteral(" · ") + QString::fromStdString(hook.label)},
                                       {"source", QString::fromStdString(hook.source)},
                                       {"detail", readOnlyReason.isEmpty() ? state : tr("Read-only")},
                                       {"readOnlyReason", readOnlyReason}, {"bytecodeOnly", hook.bytecodeOnly}});
        }
    };

    Caver::Proto::SceneObject objectSource;
    const auto raw = ruby::native_scene::serializedObject(originalScene, index);
    if (!objectSource.ParseFromArray(raw.constData(), raw.size())) return;
    if (!objectSource.has_on_load()) {
        const auto inherited = ruby::native_scene::templateObject(sourceTemplateDefinition(index, originalScene));
        Caver::Proto::SceneObject definition;
        if (definition.ParseFromArray(inherited.constData(), inherited.size()) && definition.has_on_load())
            objectSource.mutable_on_load()->CopyFrom(definition.on_load());
    }
    // Object-level hooks only need the Program itself. Component hooks are collected separately.
    Caver::Proto::SceneObject objectHook;
    if (objectSource.has_on_load()) objectHook.mutable_on_load()->CopyFrom(objectSource.on_load());
    collect(QByteArray::fromStdString(objectHook.SerializeAsString()), "object", tr("Scene Object"), std::nullopt);
    const bool ground = state_->session->IsGroundMeshObject(state_->session->ObjectAt(index));
    for (const auto& component : object->components) {
        const auto data = component.source.isEmpty()
            ? QByteArray::fromStdString(Caver::FileRift::NewComponent(component.className.toStdString()))
            : component.source;
        Caver::Proto::Component packet;
        if (!packet.ParseFromArray(data.constData(), data.size())) continue;
        QString reason;
        if (component.source.isEmpty())
            reason = tr("This component is generated by the engine.");
        else if (ground && packet.HasExtension(Caver::Proto::CollisionShapeComponent::extension))
            reason = tr("GroundMesh collision is managed by the terrain tool.");
        else if (component.templateDependent ||
                 (component.origin == ruby::ComponentOrigin::Inherited && !component.uniqueId))
            reason = tr("Edit the source template or unlink the object to change this hook.");

        auto label = QString::fromStdString(Caver::FileRift::ComponentDisplayName(component.className.toStdString()));
        if (component.id) label += tr(" #%1").arg(*component.id);
        collect(data, "component", label, component, reason);
    }

    QDialog dialog(parent, Qt::Dialog | Qt::FramelessWindowHint);
    dialog.setWindowTitle(tr("Add Lua Script"));
    dialog.setAttribute(Qt::WA_TranslucentBackground);
    dialog.setMinimumSize(500, 420);
    dialog.resize(660, 485);
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* view = new QQuickWidget(&dialog);
    auto format = view->format();
    format.setAlphaBufferSize(8);
    view->setFormat(format);
    view->setClearColor(Qt::transparent);
    view->setResizeMode(QQuickWidget::SizeRootObjectToView);
    layout->addWidget(view);
    const auto& palette = ruby::theme::get_palette(ruby::theme::get_current_theme());
    view->setInitialProperties({{QStringLiteral("theme"), ruby::theme::qml_tokens(palette)}});
    view->setSource(QUrl(QStringLiteral("qrc:/ruby/authoring/LuaHookDialog.qml")));
    auto* picker = view->rootObject();
    if (!picker) {
        const auto errors = view->errors();
        emit errorOccurred(errors.isEmpty() ? tr("Could not open the Lua hook editor.") : errors.first().description());
        return;
    }
    if (auto* document = picker->property("scriptDocument").value<QQuickTextDocument*>()) {
        auto* highlighter = new ruby::filerift::FileRiftHighlighter(document->textDocument());
        highlighter->set_is_pure_lua(true);
    }
    picker->setProperty("targetName", object->name);
    picker->setProperty("hooks", choices);
    picker->setProperty("selectedHook", std::max(0, preferred));
    QObject::connect(picker, SIGNAL(cancelled()), &dialog, SLOT(reject()));

    QSignalMapper submit;
    submit.setMapping(picker, 0);
    QObject::connect(picker, SIGNAL(submitted()), &submit, SLOT(map()));
    connect(&submit, &QSignalMapper::mappedInt, &dialog, [&](int) {
        const int chosen = picker->property("selectedHook").toInt();
        if (chosen < 0 || static_cast<std::size_t>(chosen) >= targets.size()) return;
        const auto& target = targets[chosen];
        if (!target.readOnlyReason.isEmpty()) return;
        if (isSimulating() || hasPlacementDraft() || sceneBytes() != originalScene) {
            picker->setProperty("errorText", tr("The scene changed. Reopen this editor to choose the current hook."));
            return;
        }
        const auto source = picker->property("scriptText").toString().toStdString();
        if (source == target.hook.source) {
            dialog.accept();
            return;
        }
        std::string result, diagnostic;
        if (!Caver::FileRift::SetLuaHook(target.data.toStdString(), target.component ? "component" : "object",
                                       target.hook.path, source, result, &diagnostic)) {
            picker->setProperty("errorText", QString::fromStdString(diagnostic));
            return;
        }
        QString error;
        if (target.component) {
            if (editComponent(index, *target.component, QByteArray::fromStdString(result), error)) {
                dialog.accept();
                return;
            }
        } else {
            Caver::Proto::SceneObject updated;
            if (updated.ParseFromString(result) && updated.has_on_load() &&
                applySceneEdit(ruby::native_scene::editObjectOnLoad(originalScene, index,
                    QByteArray::fromStdString(updated.on_load().SerializeAsString())), index)) {
                dialog.accept();
                return;
            }
            error = tr("Could not save the object’s On Load hook.");
        }
        picker->setProperty("errorText", error);
    });
    view->setFocus(Qt::OtherFocusReason);
    dialog.exec();
}

void RecaverViewport::commitShapeEdit(const Caver::Editor::ViewportShapeEdit& edit) {
    const auto handle = state_->session->ObjectAt(edit.object);
    if (handle.generation != edit.generation || isSimulating() || hasPlacementDraft()) return;

    if (!state_->session->CanEditObjectShape(handle)) return;

    const auto object = inspectObject(edit.object);
    if (!object || object->locked) return;
    const ruby::InspectedComponent* target = nullptr;
    Caver::Proto::Component packet;
    for (const auto& component : object->components) {
        if (component.id.value_or(0) != edit.component || component.source.isEmpty()) continue;
        Caver::Proto::Component candidate;
        if (!candidate.ParseFromArray(component.source.constData(), component.source.size()) ||
            !candidate.HasExtension(Caver::Proto::ShapeComponent::extension)) continue;
        if (target) {
            emit errorOccurred(tr("More than one shape uses component ID %1. Give the shapes unique IDs before editing.")
                                   .arg(edit.component));
            return;
        }
        target = &component;
        packet.Swap(&candidate);
    }
    if (!target || !Caver::Editor::ResizeAuthoredShape(packet, edit.before, edit.after)) {
        emit errorOccurred(tr("This shape has no editable geometry in the scene or its template."));
        return;
    }

    QString error;
    if (!editComponent(edit.object, *target, QByteArray::fromStdString(packet.SerializeAsString()), error))
        emit errorOccurred(error);
}

static bool shapeGeometryChanged(const Caver::Proto::Component& before,
                                 const Caver::Proto::Component& after) {
    using Caver::Proto::ShapeComponent;
    return before.HasExtension(ShapeComponent::extension) != after.HasExtension(ShapeComponent::extension) ||
        before.GetExtension(ShapeComponent::extension).SerializeAsString() !=
        after.GetExtension(ShapeComponent::extension).SerializeAsString();
}

bool RecaverViewport::editComponent(int index, const ruby::InspectedComponent& component,
                                    const QByteArray& replacement, QString& error) {
    const auto object = inspectObject(index);
    if (!object || object->locked || isSimulating() || hasPlacementDraft() ||
        component.source.isEmpty()) {
        error = tr("This component is unavailable for authoring.");
        return false;
    }
    if (component.origin == ruby::ComponentOrigin::Inherited && (!component.uniqueId || replacement.isNull())) {
        error = tr("Only an unambiguous inherited component can be overridden.");
        return false;
    }
    const auto current = std::find_if(object->components.begin(), object->components.end(),
        [&](const auto& candidate) {
            return candidate.id == component.id && candidate.localIndex == component.localIndex &&
                candidate.origin == component.origin && candidate.source == component.source;
        });
    if (current == object->components.end()) {
        error = tr("The component changed while it was being edited.");
        return false;
    }
    const auto handle = state_->session->ObjectAt(index);
    Caver::Proto::Component previousPacket, nextPacket;
    previousPacket.ParseFromArray(component.source.constData(), component.source.size());
    if (!replacement.isNull() && !nextPacket.ParseFromArray(replacement.constData(), replacement.size())) {
        error = tr("Could not read the edited component.");
        return false;
    }
    const bool changedShape = shapeGeometryChanged(previousPacket, nextPacket);
    const auto& terrain = Caver::Proto::GroundPolygonComponent::extension;
    const bool changedGroundOutline = previousPacket.HasExtension(terrain) &&
        previousPacket.GetExtension(terrain).polygon().SerializeAsString() !=
        nextPacket.GetExtension(terrain).polygon().SerializeAsString();
    if (state_->session->IsGroundMeshObject(handle) &&
        (isLegacyShapePacket(previousPacket) || isLegacyShapePacket(nextPacket) || changedGroundOutline)) {
        error = tr("GroundMesh collision follows its terrain outline. Edit the terrain in the GroundMesh tool.");
        return false;
    }
    if (changedShape && !state_->session->CanEditObjectShape(handle)) {
        error = tr("Unlink this object or make a unique scene template before changing its shape.");
        return false;
    }
    if (changedShape && component.origin == ruby::ComponentOrigin::Inherited) {
        const auto original = sceneTemplateSource(index);
        Caver::Proto::ObjectTemplate definition;
        if (original.isEmpty() || !definition.ParseFromArray(original.constData(), original.size())) {
            error = tr("Could not read this scene template.");
            return false;
        }
        auto* templateObject = definition.mutable_object();
        for (int i = 0; i < templateObject->component_size(); ++i) {
            auto& authored = *templateObject->mutable_component(i);
            if (authored.identifier() != previousPacket.identifier() ||
                authored.class_name() != previousPacket.class_name()) continue;
            // Geometry gestures update the owned template. Existing instance overrides stay local.
            authored.CopyFrom(nextPacket);
            return editSceneTemplate(index, original, QByteArray::fromStdString(definition.SerializeAsString()), error);
        }
        error = tr("The shape component no longer exists in this scene template.");
        return false;
    }
    if (current->templateDependent) {
        error = tr("This component is linked to another inherited component. Edit the template or unlink the object.");
        return false;
    }
    if (component.localIndex >= 0 && replacement == component.source) return true;
    const int id = component.id.value_or(0);
    QList<QByteArray> replacements;
    if (replacement.isNull()) {
        if (id > 0 && component.origin == ruby::ComponentOrigin::Local) {
            for (const auto& row : object->components) {
                if (row.localIndex == component.localIndex) continue;
                const auto links = Caver::FileRift::ComponentReferences(row.source.toStdString());
                if (std::find(links.begin(), links.end(), id) != links.end()) {
                    error = tr("%1 references component #%2. Update that reference before removing it.")
                        .arg(row.className).arg(id);
                    return false;
                }
            }
        }
    } else {
        Caver::Proto::Component patched;
        if (!patched.ParseFromArray(replacement.constData(), replacement.size()) ||
            patched.identifier() != id || QString::fromStdString(patched.class_name()) != component.className) {
            error = tr("The component class and ID must stay the same when editing properties.");
            return false;
        }
        const auto previousLinks = Caver::FileRift::ComponentReferences(component.source.toStdString());
        for (const int link : Caver::FileRift::ComponentReferences(replacement.toStdString())) {
            if (std::find(previousLinks.begin(), previousLinks.end(), link) != previousLinks.end()) continue;
            const auto matches = std::count_if(object->components.begin(), object->components.end(),
                [link](const auto& candidate) { return candidate.id == link; });
            if (matches != 1 || (link == id && patched.parent_component_identifier() == id)) {
                error = tr("Component reference #%1 is missing or ambiguous.").arg(link);
                return false;
            }
        }
        if (const auto native = componentForValidation(patched)) {
            Caver::Proto::Component original;
            original.ParseFromArray(component.source.constData(), component.source.size());
            const auto previous = componentForValidation(original);
            auto* instance = state_->session->FindObject(state_->session->ObjectAt(index));
            error = checkComponentOutlets(*native, previous.get(), [&](int targetId) {
                return instance->ComponentWithIdentifier(targetId);
            });
            if (!error.isEmpty()) return false;
        }
        replacements.append(replacement);
    }

    const auto before = sceneBytes();
    auto edited = ruby::native_scene::editComponents(before, index, component.localIndex,
                                                      component.source, replacements);
    if (!edited.isEmpty() && !replacements.isEmpty()) {
        Caver::Proto::Component updated;
        updated.ParseFromArray(replacements.front().constData(), replacements.front().size());
        const bool recipeChanged = updated.HasExtension(Caver::Proto::GroundMeshGeneratorComponent::extension) ||
                                   updated.HasExtension(Caver::Proto::GroundPolygonComponent::extension) ||
                                   updated.HasExtension(Caver::Proto::TextureMappingComponent::extension);
        const auto inherited = inheritedTerrainComponents(object);
        if (recipeChanged && ruby::native_scene::terrainOutline(before, index, inherited).nativeCaver) {
            const auto terrain = ruby::native_scene::terrainOutline(edited, index, inherited);
            state_->session->WithSceneAssets([&] {
                edited = ruby::native_scene::regenerateTerrain(edited, index, terrain.vertices,
                                                                terrain.generator, error, inherited);
            });
            if (edited.isEmpty()) return false;
        }
    }
    if (!applySceneEdit(edited, index)) {
        error = tr("ReCaver could not apply the component edit.");
        return false;
    }
    return true;
}

bool RecaverViewport::changeTemplateLink(int index, bool unlink, QString& error) {
    const auto object = inspectObject(index);
    const auto before = sceneBytes();
    const auto definition = sourceTemplateDefinition(index, before);
    if (!object || object->locked || definition.isEmpty() || isSimulating() || hasPlacementDraft()) {
        error = tr("The linked template is unavailable for authoring.");
        return false;
    }
    QByteArray next;
    if (unlink) {
        if (object->templateCollision) {
            error = tr("This template owns static model collision. Make a unique scene template to keep it.");
            return false;
        }
        const auto* instance = state_->session->FindObject(state_->session->ObjectAt(index));
        std::vector<boost::intrusive_ptr<Caver::Component>> inherited;
        instance->GetTemplateComponents(&inherited);
        QSet<int> inheritedIds;
        for (const auto& component : inherited) inheritedIds.insert(component->m_identifier);
        next = ruby::native_scene::unlinkTemplate(before, index, definition, instance->m_scale, inheritedIds);
    } else {
        auto base = object->templateName;
        const QString suffix = object->templateCollision ? QStringLiteral("_co") : QString();
        if (object->templateCollision && base.endsWith(suffix)) base.chop(3);
        QString name = base + "_local" + suffix;
        for (int number = 2; hasTemplate(name) || hasTemplate(name + "_3d"); ++number)
            name = base + "_local" + QString::number(number) + suffix;
        next = ruby::native_scene::localizeTemplate(before, index, definition, name);
    }
    if (!applySceneEdit(next, index)) {
        error = tr("Could not change the template link. Check the template and its component IDs.");
        return false;
    }
    return true;
}

bool RecaverViewport::createSceneTemplate(int index, const QString& name, QString& error) {
    const auto object = inspectObject(index);
    if (!object || object->locked || isSimulating() || hasPlacementDraft() ||
        !object->templateName.isEmpty()) {
        error = tr("Select an editable standalone object to create a scene template.");
        return false;
    }
    if (name.trimmed().isEmpty() || name.endsWith("_co") ||
        hasTemplate(name) || hasTemplate(name + "_3d")) {
        error = tr("Choose a unique name without the reserved _co suffix.");
        return false;
    }
    if (!applySceneEdit(ruby::native_scene::createSceneTemplate(sceneBytes(), index, name), index)) {
        error = tr("Could not create the scene template. Check for duplicate or missing component IDs.");
        return false;
    }
    return true;
}

QByteArray RecaverViewport::sceneTemplateSource(int index) const {
    const auto handle = state_->session->ObjectAt(index);
    const auto* object = state_->session->FindObject(handle);
    if (!object || !object->m_template ||
        object->m_template->m_library != state_->session->GetScene()->m_objectLibrary.get()) return {};
    return sourceTemplateDefinition(index, sceneBytes());
}

bool RecaverViewport::editSceneTemplate(int index, const QByteArray& expected,
                                        const QByteArray& replacement, QString& error) {
    const auto* object = state_->session->FindObject(state_->session->ObjectAt(index));
    if (!object || !object->m_template || isSimulating() || hasPlacementDraft() ||
        expected.isEmpty() || expected != sceneTemplateSource(index)) {
        error = tr("The scene template changed or is unavailable.");
        return false;
    }

    Caver::Proto::ObjectTemplate before, after;
    if (!before.ParseFromArray(expected.constData(), expected.size()) ||
        !after.ParseFromArray(replacement.constData(), replacement.size()) ||
        !after.has_object() || after.object().identifier() != before.object().identifier() ||
        !std::isfinite(after.scaling())) {
        error = tr("Keep the template name and use a finite scale.");
        return false;
    }
    const auto handle = state_->session->ObjectAt(index);
    for (int i = 0; i < before.object().component_size(); ++i) {
        const auto& previous = before.object().component(i);
        const Caver::Proto::Component* updated = nullptr;
        for (int i = 0; i < after.object().component_size(); ++i) {
            const auto& candidate = after.object().component(i);
            if (candidate.identifier() == previous.identifier()) {
                updated = &candidate;
                break;
            }
        }
        if (!updated) continue;
        const auto& terrain = Caver::Proto::GroundPolygonComponent::extension;
        const bool changedGroundOutline = previous.HasExtension(terrain) &&
            previous.GetExtension(terrain).polygon().SerializeAsString() !=
            updated->GetExtension(terrain).polygon().SerializeAsString();
        const bool changedShape = shapeGeometryChanged(previous, *updated);
        if (state_->session->IsGroundMeshObject(handle) && (changedGroundOutline ||
            ((isLegacyShapePacket(previous) || isLegacyShapePacket(*updated)) &&
             previous.SerializeAsString() != updated->SerializeAsString()))) {
            error = tr("Edit the GroundMesh outline with the terrain tool to regenerate its collision.");
            return false;
        }
        if (changedShape && !state_->session->CanEditObjectShape(handle)) {
            error = tr("Make a unique scene template before changing its shapes.");
            return false;
        }
    }
    QHash<int, QString> identifiers;
    QHash<int, boost::intrusive_ptr<Caver::Component>> updatedComponents;
    for (int i = 0; i < after.object().component_size(); ++i) {
        const auto& component = after.object().component(i);
        const int id = component.identifier();
        if (id <= 0 || identifiers.contains(id) || component.class_name().empty()) {
            error = tr("Each template component needs a unique positive ID and a class.");
            return false;
        }
        identifiers.insert(id, QString::fromStdString(component.class_name()));
        if (auto native = componentForValidation(component))
            updatedComponents.insert(id, std::move(native));
    }
    QHash<int, boost::intrusive_ptr<Caver::Component>> originalComponents;
    for (int i = 0; i < before.object().component_size(); ++i) {
        const auto& component = before.object().component(i);
        if (identifiers.value(component.identifier()) != QString::fromStdString(component.class_name())) {
            error = tr("Keep existing component IDs and classes so instance overrides and references stay bound.");
            return false;
        }
        originalComponents.insert(component.identifier(), componentForValidation(component));
    }
    for (int row = 0; row < objectCount(); ++row) {
        auto* instance = state_->session->FindObject(state_->session->ObjectAt(row));
        if (!instance || instance->m_template != object->m_template) continue;
        if (instance->IsInLockedGroup()) {
            error = tr("A locked object uses this template.");
            return false;
        }
        for (auto entry = updatedComponents.constBegin(); entry != updatedComponents.constEnd(); ++entry) {
            const auto previous = originalComponents.constFind(entry.key());
            if (previous == originalComponents.constEnd() && instance->ComponentWithIdentifier(entry.key())) {
                error = tr("A template instance already uses component ID #%1.").arg(entry.key());
                return false;
            }
            error = checkComponentOutlets(*entry.value(),
                previous == originalComponents.constEnd() ? nullptr : previous.value().get(),
                [&](int targetId) -> Caver::Component* {
                    if (auto* target = instance->ComponentWithIdentifier(targetId)) return target;
                    return updatedComponents.value(targetId).get();
                });
            if (!error.isEmpty()) return false;
        }
    }
    const auto name = QString::fromStdString(object->m_template->m_identifier);
    if (!applySceneEdit(ruby::native_scene::replaceSceneTemplate(sceneBytes(), name, expected, replacement), index)) {
        error = tr("ReCaver could not apply the template changes.");
        return false;
    }
    return true;
}

bool RecaverViewport::objectTransform(int index, QVector3D* position, QVector3D* rotation, float* scale) const {
    if (index < 0 || index >= objectCount()) return false;
    Caver::Editor::ObjectTransform transform;
    if (!state_->session->GetObjectTransform(state_->session->ObjectAt(index), &transform)) return false;
    if (position) *position = {transform.position.x, transform.position.y, transform.position.z};
    if (rotation) {
        const auto& q = transform.orientation;
        *rotation = transform.hasOrientation3D ? QQuaternion(q.w, q.x, q.y, q.z).toEulerAngles()
                                              : QVector3D(0, 0, qRadiansToDegrees(transform.rotation));
    }
    if (scale) *scale = transform.scale;
    return true;
}

bool RecaverViewport::setObjectTransform(int index, const QVector3D& position, float scale) {
    if (index < 0 || index >= objectCount() || isSimulating()) return false;
    Caver::Editor::ObjectTransform transform;
    if (!state_->session->GetObjectTransform(state_->session->ObjectAt(index), &transform)) return false;
    transform.position = {position.x(), position.y(), position.z()};
    transform.scale = scale;
    makeCurrent();
    bool changed;
    {
        const CurrentEngineContext scoped(state_->renderer->Context());
        changed = state_->renderer->SetTransform(index, transform);
    }
    doneCurrent();
    if (changed) reportTransformEdit(index);
    return changed;
}

bool RecaverViewport::setObjectRotation(int index, const QVector3D& degrees) {
    if (index < 0 || index >= objectCount() || isSimulating()) return false;
    Caver::Editor::ObjectTransform transform;
    if (!state_->session->GetObjectTransform(state_->session->ObjectAt(index), &transform)) return false;
    if (transform.hasOrientation3D || degrees.x() != 0.0f || degrees.y() != 0.0f) {
        const auto rotation = QQuaternion::fromEulerAngles(degrees);
        transform.orientation = {rotation.x(), rotation.y(), rotation.z(), rotation.scalar()};
        transform.hasOrientation3D = true;
    } else {
        transform.rotation = qDegreesToRadians(degrees.z());
    }
    makeCurrent();
    bool changed;
    {
        const CurrentEngineContext scoped(state_->renderer->Context());
        changed = state_->renderer->SetTransform(index, transform);
    }
    doneCurrent();
    if (changed) reportTransformEdit(index);
    return changed;
}

bool RecaverViewport::replayTransform(bool redo) {
    if (!hasScene() || isSimulating()) return false;
    const bool editingMesh = state_->renderer->MeshObject() >= 0;
    makeCurrent();
    int index;
    {
        const CurrentEngineContext scoped(state_->renderer->Context());
        index = redo ? state_->renderer->RedoTransform() : state_->renderer->UndoTransform();
    }
    doneCurrent();
    if (index == -1) return false;
    if (editingMesh) {
        state_->meshPreviewDirty = true;
        update();
        return true;
    }
    clearPendingPicks();
    if (index >= 0 && selectedObjectIndices().contains(index))
        selectObjects(selectedObjectIndices(), index);
    else
        selectObject(index);
    emit stateChanged();
    reportTransformEdit(index);
    return true;
}

QVector3D RecaverViewport::placementPoint(std::optional<QPointF> cursor) const {
    const auto point = cursor && width() > 0 && height() > 0
        ? state_->renderer->PlacementPoint(2.f * cursor->x() / width() - 1.f,
                                           1.f - 2.f * cursor->y() / height())
        : state_->renderer->PlacementPoint();
    return {point.x, point.y, point.z};
}

bool RecaverViewport::hasPlacementDraft() const {
    return state_->renderer->MeshObject() >= 0 || state_->worldMeshTool->isInteracting();
}

QByteArray RecaverViewport::copySelection() const {
    const auto* scene = state_->session->GetScene();
    const auto selected = selectedObjectIndices();
    if (!scene || selected.isEmpty() || isSimulating()) return {};
    const auto bytes = sceneBytes();
    Caver::Proto::Scene source;
    if (!source.ParseFromArray(bytes.constData(), bytes.size())) return {};
    QMap<QString, QByteArray> templates;
    QMap<QString, QString> resolvedNames;
    QHash<QString, QMap<QString, QByteArray>> libraries;
    for (int row : selected) {
        if (row < 0 || row >= source.object_size()) return {};
        const auto handle = state_->session->ObjectAt(row);
        const auto* object = state_->session->FindObject(handle);
        if (!object) return {};
        if (!object->m_template) continue;
        const auto name = QString::fromStdString(object->m_template->m_identifier);
        const auto authored = QString::fromStdString(source.object(row).template_name());
        if (!authored.isEmpty() && authored != name)
            resolvedNames.insert(authored, name);
        if (templates.contains(name)) continue;
        const bool local = object->m_template->m_library == scene->m_objectLibrary.get();
        const QString path = local ? QString() : QString::fromStdString(state_->session->TemplateLibraryPath(handle));
        const auto key = local ? state_->path : path;
        auto library = libraries.constFind(key);
        if (library == libraries.cend()) {
            QFile file(path);
            QByteArray serialized;
            if (local)
                serialized = ruby::native_scene::serializedObjectLibrary(bytes);
            else if (!path.isEmpty() && file.open(QIODevice::ReadOnly))
                serialized = file.readAll();
            libraries.insert(key, ruby::native_scene::serializedTemplates(serialized));
            library = libraries.constFind(key);
        }
        auto definition = library->value(name);
        if (definition.isEmpty()) definition = templateDefinition(name);
        if (!definition.isEmpty()) templates.insert(name, definition);
    }
    return ruby::native_scene::copyObjects(bytes, selected, templates, resolvedNames);
}

bool RecaverViewport::pasteSelection(const QByteArray& clipboard, bool duplicate) {
    if (hasPlacementDraft()) return false;
    const int first = objectCount();
    auto anchor = placementPoint();
    if (duplicate) {
        const auto rows = selectedObjectIndices();
        QVector3D center;
        for (int row : rows) {
            QVector3D position;
            if (objectTransform(row, &position, nullptr, nullptr))
                center += position / rows.size();
        }
        anchor = center + placementPoint(QPointF(width() * .5f + 24.f, height() * .5f + 18.f)) - anchor;
    }
    int count = 0;
    const auto bytes = ruby::native_scene::pasteObjects(sceneBytes(), clipboard, anchor,
        [this](const auto& name) { return templateDefinition(name); }, count);
    if (count == 0 || !applySceneEdit(bytes, first)) return false;
    QList<int> indices;
    indices.reserve(count);
    for (int row = first; row < first + count; ++row) indices.append(row);
    selectObjects(indices, first);
    return true;
}

bool RecaverViewport::selectionCanBeRemoved() const {
    const auto indices = selectedObjectIndices();
    if (!hasScene() || isSimulating() || hasPlacementDraft() || indices.isEmpty()) return false;
    for (int row : indices) {
        const auto* object = state_->session->FindObject(state_->session->ObjectAt(row));
        if (!object || object->IsInLockedGroup()) return false;
    }
    return true;
}

bool RecaverViewport::removeSelection() {
    return selectionCanBeRemoved() &&
           applySceneEdit(ruby::native_scene::removeObjects(sceneBytes(), selectedObjectIndices()), -1);
}

bool RecaverViewport::refreshSceneAssets() {
    if (!hasScene() || isSimulating() || hasPlacementDraft() ||
        !context() || !context()->isValid()) return false;
    makeCurrent();
    bool reloaded;
    {
        const CurrentEngineContext scoped(state_->renderer->Context());
        reloaded = state_->renderer->RefreshSceneAssets();
    }
    doneCurrent();
    if (reloaded) {
        clearPendingPicks();
        state_->worldMeshTool->resetSelection();
        reportSelection();
        emit stateChanged();
        update();
    }
    return reloaded;
}

bool RecaverViewport::applySceneEdit(const QByteArray& bytes, int select, bool requireModel,
                                      bool requireModelCollision) {
    if (!hasScene() || isSimulating() || bytes.isNull()) return false;
    makeCurrent();
    bool changed;
    {
        const CurrentEngineContext scoped(state_->renderer->Context());
        changed = state_->renderer->ApplySceneEdit(bytes.toStdString(), select, requireModel, requireModelCollision);
    }
    doneCurrent();
    if (changed) {
        clearPendingPicks();
        state_->worldMeshTool->resetSelection();
        reportSelection();
        emit stateChanged();
        reportTransformEdit(select);
    }
    return changed;
}

bool RecaverViewport::appendObject(const QByteArray& object, const QString& name, const QVector3D& position,
                                   bool requireModel) {
    const int index = objectCount();
    QSet<QString> names;
    for (int row = 0; row < index; ++row)
        names.insert(objectName(row));
    QString unique = name;
    for (int suffix = 2; names.contains(unique); ++suffix)
        unique = name + QString::number(suffix);
    const auto bytes = ruby::native_scene::appendObject(sceneBytes(), object, unique,
                                                        position.x(), position.y(), position.z());
    return applySceneEdit(bytes, index, requireModel);
}

bool RecaverViewport::hasTemplate(const QString& name) const {
    const auto* scene = state_->session->GetScene();
    return scene && findTemplate(*scene, name.toStdString());
}

QByteArray RecaverViewport::templateDefinition(const QString& name) const {
    const auto* scene = state_->session->GetScene();
    const auto* entry = scene ? findTemplate(*scene, name.toStdString()) : nullptr;
    return entry && entry->protoTemplate ? QByteArray::fromStdString(entry->protoTemplate->SerializeAsString())
                                        : QByteArray();
}

bool RecaverViewport::appendGLB(const QString& resourceKey, const QString& name,
                               const QVector3D& position) {
    const auto* scene = state_->session->GetScene();
    if (!scene || resourceKey.isEmpty() || name.isEmpty() || isSimulating()) return false;

    Caver::Proto::ObjectTemplate created;
    auto* component = created.mutable_object()->add_component();
    component->set_class_name("Model");
    component->set_identifier(Caver::Proto::ModelComponent::kExtensionFieldNumber);
    auto* model = component->MutableExtension(Caver::Proto::ModelComponent::extension);
    model->set_name(resourceKey.toStdString());

    // Keep Caver's collision suffix at the end even if the name is taken.
    const QString collisionSuffix = name.endsWith("_co") ? QStringLiteral("_co") : QString();
    const QString base = name.chopped(collisionSuffix.size());
    QString templateName = name;
    bool reuse = false;
    for (int suffix = 2;; ++suffix) {
        const auto key = templateName.toStdString();
        created.mutable_object()->set_identifier(key);
        const auto* existing = findTemplate(*scene, key);
        if (!existing) break;
        if (existing->protoTemplate &&
            existing->protoTemplate->SerializeAsString() == created.SerializeAsString()) {
            reuse = true;
            break;
        }
        templateName = base + "_" + QString::number(suffix) + collisionSuffix;
    }

    Caver::Proto::Scene single;
    single.add_object()->set_template_name(templateName.toStdString());
    if (!reuse)
        *single.mutable_object_library()->add_template_() = created;
    return appendObject(QByteArray::fromStdString(single.SerializeAsString()), name, position, true);
}

bool RecaverViewport::addModelCollision(int index) {
    const auto* scene = state_->session->GetScene();
    if (!scene || index < 0 || index >= objectCount() || isSimulating())
        return false;
    const auto* object = state_->session->FindObject(state_->session->ObjectAt(index));
    if (!object || object->IsInLockedGroup() || hasModelCollision(*scene, *object) ||
        !canAddModelCollision(*object))
        return false;

    const auto before = sceneBytes();
    QByteArray sourceTemplate;
    QString base = objectName(index);
    if (const auto& original = object->m_template) {
        base = QString::fromStdString(original->m_identifier);
        QByteArray library;
        if (original->m_library == scene->m_objectLibrary.get()) {
            library = ruby::native_scene::serializedObjectLibrary(before);
        } else {
            const auto path = state_->session->TemplateLibraryPath(state_->session->ObjectAt(index));
            QFile file(QString::fromStdString(path));
            if (file.open(QIODevice::ReadOnly))
                library = file.readAll();
        }
        sourceTemplate = ruby::native_scene::serializedTemplate(library, base);
        if (sourceTemplate.isNull())
            return false;
    }
    if (base.endsWith("_co")) base.chop(3);
    if (base.isEmpty()) base = QStringLiteral("model");
    QString name = base + "_co";
    for (int suffix = 2; hasTemplate(name) || hasTemplate(name + "_3d"); ++suffix)
        name = base + "_" + QString::number(suffix) + "_co";

    return applySceneEdit(ruby::native_scene::addModelCollision(before, index, sourceTemplate, name),
                          index, false, true);
}

int RecaverViewport::sceneType() const {
    const auto* scene = state_->session->GetScene();
    if (!scene) return 0;
    return static_cast<int>(scene->GetSceneType());
}

bool RecaverViewport::setSceneType(int sceneType) {
    if (!hasScene() || isSimulating())
        return false;
    const QByteArray updated = ruby::native_scene::setSceneType(sceneBytes(), sceneType);
    if (updated.isEmpty())
        return false;
    if (!openSceneBytes(state_->path, state_->resources, updated))
        return false;
    emit sceneModified();
    return true;
}

bool RecaverViewport::modelRotation(int index, float& x, float& y) const {
    if (index < 0 || index >= objectCount()) return false;
    const auto* object = state_->session->FindObject(state_->session->ObjectAt(index));
    if (!object) return false;
    const auto* model = static_cast<const Caver::ModelComponent*>(
        object->ComponentWithInterface(Caver::ModelComponent::Interface()));
    if (!model || model->m_flag48) return false;
    x = model->m_xRotation;
    y = model->m_yRotation;
    return true;
}

bool RecaverViewport::setModelRotation(int index, float x, float y) {
    float beforeX, beforeY;
    if (!std::isfinite(x) || !std::isfinite(y) || !modelRotation(index, beforeX, beforeY)) return false;
    if (std::abs(x - beforeX) < 1e-6f && std::abs(y - beforeY) < 1e-6f) return true;
    if (state_->session->FindObject(state_->session->ObjectAt(index))->IsInLockedGroup()) return false;
    return applySceneEdit(ruby::native_scene::setModelRotation(sceneBytes(), index, x, y), index);
}

void RecaverViewport::beginMeshEdit() {
    if (!hasScene() || isSimulating()) return;
    const int index = selectedObjectIndex();
    const auto object = inspectObject(index);
    const auto inherited = inheritedTerrainComponents(object);
    QSet<int> overrides;
    if (object) {
        for (const auto& component : object->components)
            if (component.origin == ruby::ComponentOrigin::Override && component.id)
                overrides.insert(*component.id);
    }
    auto outline = ruby::native_scene::terrainOutline(sceneBytes(), index, inherited, overrides);
    std::vector<Caver::Editor::MeshVertex> points;
    points.reserve(outline.vertices.size());
    for (const auto& point : outline.vertices)
        points.push_back({{static_cast<float>(point.position.x()), static_cast<float>(point.position.y())},
                          point.frontDepth, point.backDepth});
    if (state_->renderer->BeginMeshEdit(index, std::move(points), outline.generator)) {
        ++state_->meshEditId;
        state_->meshSource = std::move(outline.source);
        state_->meshInherited = inherited;
        state_->meshRecipe = std::move(outline.recipe);
        state_->meshDiagnostics = std::move(outline.diagnostics);
        state_->mesh2dCollision = outline.collides;
        state_->meshPreview.clear();
        state_->terrainOverlayFaces = terrainFaces(outline.bakedMesh);
        state_->meshPreviewDirty = false;
        emit meshEditChanged();
    } else {
        emit errorOccurred(tr("Select an unlocked object with an authored terrain outline."));
    }
    update();
}

QStringList RecaverViewport::meshRecipe() const { return state_->meshRecipe; }
QStringList RecaverViewport::meshDiagnostics() const { return state_->meshDiagnostics; }

void RecaverViewport::setTerrainOverlays(bool materials, bool collision) {
    if (state_->terrainMaterialOverlay == materials && state_->terrainCollisionOverlay == collision)
        return;
    state_->terrainMaterialOverlay = materials;
    state_->terrainCollisionOverlay = collision;
    update();
}

bool RecaverViewport::isEditingMesh() const {
    return state_->renderer->MeshObject() >= 0;
}

int RecaverViewport::meshToolMode() const {
    return state_->renderer->MeshToolMode();
}

void RecaverViewport::setMeshToolMode(int mode) {
    state_->renderer->SetMeshToolMode(mode);
    emit meshEditChanged();
    update();
}

int RecaverViewport::meshGenerator() const {
    return state_->renderer->MeshGenerator();
}

void RecaverViewport::setMeshGenerator(int generator) {
    state_->renderer->SetMeshGenerator(generator);
    emit meshEditChanged();
    update();
}

float RecaverViewport::meshSnap() const {
    return state_->renderer->MeshSnap();
}

void RecaverViewport::setMeshSnap(float snap) {
    state_->renderer->SetMeshSnap(snap);
    emit meshEditChanged();
}

int RecaverViewport::meshVertexCount() const {
    return static_cast<int>(state_->renderer->MeshPoints().size());
}

int RecaverViewport::selectedMeshVertex() const {
    return state_->renderer->SelectedMeshVertex();
}

void RecaverViewport::selectMeshVertex(int index) {
    state_->renderer->SelectMeshVertex(index);
    emit meshEditChanged();
    update();
}

bool RecaverViewport::meshVertexCoords(int index, float& x, float& y, float& frontZ, float& backZ) const {
    const auto& pts = state_->renderer->MeshPoints();
    if (index < 0 || index >= static_cast<int>(pts.size()))
        return false;
    x = pts[index].position.x;
    y = pts[index].position.y;
    frontZ = pts[index].frontDepth;
    backZ = pts[index].backDepth;
    return true;
}

bool RecaverViewport::setMeshVertexCoords(int index, float x, float y, float frontZ, float backZ) {
    if (!state_->renderer->SetMeshVertex(index, x, y, frontZ, backZ))
        return false;
    emit meshEditChanged();
    update();
    return true;
}

bool RecaverViewport::canMeshUndo() const {
    return state_->renderer->CanMeshUndo();
}

bool RecaverViewport::canMeshRedo() const {
    return state_->renderer->CanMeshRedo();
}

void RecaverViewport::undoMeshEdit() {
    if (state_->renderer->UndoMeshEdit()) {
        emit meshEditChanged();
        update();
    }
}

void RecaverViewport::redoMeshEdit() {
    if (state_->renderer->RedoMeshEdit()) {
        emit meshEditChanged();
        update();
    }
}

void RecaverViewport::applyMeshEdit() {
    const int index = state_->renderer->MeshObject();
    if (index < 0) return;
    QString error;
    QByteArray bytes;
    state_->session->WithSceneAssets([&] {
        bytes = ruby::native_scene::regenerateTerrain(
            sceneBytes(), index, terrainVertices(*state_->renderer), state_->renderer->MeshGenerator(), error,
            state_->meshInherited);
    });
    if (bytes.isNull() || !applySceneEdit(bytes, index))
        emit errorOccurred(error.isEmpty() ? tr("Could not apply the terrain edit.") : error);
    emit meshEditChanged();
}

void RecaverViewport::cancelMeshEdit() {
    state_->renderer->EndMeshEdit();
    state_->meshPreviewDirty = false;
    state_->meshPreview.clear();
    state_->meshSource.clear();
    state_->meshInherited.clear();
    state_->terrainOverlayFaces.clear();
    emit meshEditChanged();
    update();
}

bool RecaverViewport::undo() { return replayTransform(false); }
bool RecaverViewport::redo() { return replayTransform(true); }

void RecaverViewport::frameScene() {
    state_->renderer->Key(ViewportKey::Frame, true);
    state_->renderer->Key(ViewportKey::Frame, false);
    update();
}

Caver::Editor::EditorSession* RecaverViewport::editorSession() const {
    return state_->session.get();
}

ruby::WorldMeshViewportTool* RecaverViewport::worldMeshTool() const {
    return state_->worldMeshTool.get();
}

void RecaverViewport::setWorldMeshToolMode(ruby::WorldMeshToolMode mode) {
    state_->worldMeshTool->setMode(mode);
    update();
}

ruby::WorldMeshToolMode RecaverViewport::worldMeshToolMode() const {
    return state_->worldMeshTool->mode();
}

void RecaverViewport::setCollisionOverlayVisible(bool visible) {
    state_->worldMeshTool->setShowCollisionOverlay(visible);
    update();
}

bool RecaverViewport::collisionOverlayVisible() const {
    return state_->worldMeshTool->showCollisionOverlay();
}

void RecaverViewport::setGizmoOp(int op) {
    state_->renderer->SetGizmoOp(op);
    update();
    emit stateChanged();
}
int RecaverViewport::gizmoOp() const { return state_->renderer->GetGizmoOp(); }
void RecaverViewport::setGizmoLocal(bool local) {
    state_->renderer->SetGizmoLocal(local);
    update();
    emit stateChanged();
}
bool RecaverViewport::isGizmoLocal() const { return state_->renderer->IsGizmoLocal(); }
void RecaverViewport::setPivotCenter(bool center) {
    state_->renderer->SetPivotCenter(center);
    update();
    emit stateChanged();
}
bool RecaverViewport::isPivotCenter() const { return state_->renderer->IsPivotCenter(); }
void RecaverViewport::setRotationAxisMask(int mask) {
    state_->renderer->SetRotationAxisMask(mask);
    update();
    emit stateChanged();
}
int RecaverViewport::rotationAxisMask() const { return state_->renderer->GetRotationAxisMask(); }
void RecaverViewport::setSnapTranslate(bool enabled, float gridStep) {
    state_->renderer->SetSnapTranslate(enabled, gridStep);
    update();
    emit stateChanged();
}
bool RecaverViewport::snapTranslate() const { return state_->renderer->SnapTranslate(); }
float RecaverViewport::snapGridStep() const { return state_->renderer->SnapGridStep(); }
void RecaverViewport::setSnapRotation(bool enabled, float degrees) {
    state_->renderer->SetSnapRotation(enabled, degrees);
    update();
    emit stateChanged();
}
bool RecaverViewport::snapRotation() const { return state_->renderer->SnapRotation(); }
float RecaverViewport::snapDegrees() const { return state_->renderer->SnapDegrees(); }
void RecaverViewport::setShowGrid(bool show) {
    state_->renderer->SetShowGrid(show);
    update();
    emit stateChanged();
}
bool RecaverViewport::showGrid() const { return state_->renderer->ShowGrid(); }
void RecaverViewport::setShowMarkers(bool show) {
    state_->renderer->SetShowMarkers(show);
    update();
    emit stateChanged();
}
bool RecaverViewport::showMarkers() const { return state_->renderer->ShowMarkers(); }
void RecaverViewport::setShowBounds(bool show) {
    state_->renderer->SetShowBounds(show);
    update();
    emit stateChanged();
}
bool RecaverViewport::showBounds() const { return state_->renderer->ShowBounds(); }

void RecaverViewport::setShowSceneBounds(bool show) {
    state_->renderer->SetShowSceneBounds(show);
    update();
    emit stateChanged();
}
bool RecaverViewport::showSceneBounds() const { return state_->renderer->ShowSceneBounds(); }

void RecaverViewport::setShowObjectFocusAreas(bool show) {
    state_->renderer->SetShowObjectFocusAreas(show);
    update();
    emit stateChanged();
}
bool RecaverViewport::showObjectFocusAreas() const { return state_->renderer->ShowObjectFocusAreas(); }

bool RecaverViewport::supportsCollisionOverlay() const { return state_->session->SupportsCollisionOverlay(); }
bool RecaverViewport::showCollisionShapes() const { return state_->renderer->ShowCollisionShapes(); }

void RecaverViewport::setShowCollisionShapes(bool enabled) {
    state_->renderer->SetShowCollisionShapes(enabled);
    update();
}

void RecaverViewport::setShowViewCube(bool show) {
    state_->renderer->SetShowViewCube(show);
    update();
    emit stateChanged();
}
bool RecaverViewport::showViewCube() const { return state_->renderer->ShowViewCube(); }
bool RecaverViewport::canEditMesh() const { return state_->renderer->CanEditMesh(); }

bool RecaverViewport::commitWorldMeshEdit(bool embedGeometry) {
    const int index = selectedObjectIndex();
    const auto inspected = inspectObject(index);
    if (!inspected || inspected->locked || isSimulating() || hasPlacementDraft()) return false;
    auto* owner = state_->session->FindObject(state_->session->ObjectAt(index));
    if (!owner) return false;
    auto* mesh = static_cast<Caver::WorldMeshComponent*>(
        owner->ComponentWithInterface(Caver::WorldMeshComponent::Interface()));
    if (!mesh) return false;

    const auto component = std::find_if(inspected->components.begin(), inspected->components.end(),
        [mesh](const auto& row) {
            return (row.className == QStringLiteral("WorldMesh") ||
                    row.className == QStringLiteral("WorldMeshComponent")) &&
                   row.id.value_or(0) == mesh->m_identifier;
        });
    if (component == inspected->components.end()) return false;

    Caver::Proto::Component encoded;
    if (!encoded.ParseFromArray(component->source.constData(), component->source.size())) return false;
    Caver::WorldMeshComponent snapshot;
    snapshot.InitWithComponent(mesh);
    // Geometry edits on an imported local file belong to this scene revision.
    // Preserve the external file so Undo can recover the original reference.
    if (embedGeometry && !snapshot.IsLinkedTemplate() && !snapshot.LocalWMeshPath().empty())
        snapshot.SetLocalAsset(snapshot.Asset(), {});
    snapshot.SaveToProtobufMessage(&encoded);
    encoded.set_class_name(component->className.toStdString());

    QString error;
    if (editComponent(index, *component, QByteArray::fromStdString(encoded.SerializeAsString()), error))
        return true;

    // The document remained unchanged. Restore the live component before the
    // next draw so an unsuccessful commit cannot masquerade as a saved edit.
    Caver::Proto::Component before;
    if (before.ParseFromArray(component->source.constData(), component->source.size())) {
        Caver::WorldMeshComponent original;
        original.LoadFromProtobufMessage(before);
        mesh->InitWithComponent(&original);
        mesh->Prepare();
    }
    emit errorOccurred(error);
    update();
    return false;
}

bool RecaverViewport::appendWorldMeshObject(const QString& templateName,
                                            const boost::shared_ptr<Caver::WorldMeshAsset>& asset,
                                            const QString& name, bool linked,
                                            std::optional<QVector3D> placement) {
    if (!hasScene() || isSimulating()) return false;
    const int index = objectCount();
    QSet<QString> names;
    for (int row = 0; row < index; ++row)
        names.insert(objectName(row));
    QString unique = name.isEmpty() ? QStringLiteral("world_mesh") : name;
    for (int suffix = 2; names.contains(unique); ++suffix)
        unique = (name.isEmpty() ? QStringLiteral("world_mesh") : name) + QString::number(suffix);

    const QVector3D pos = placement.value_or(placementPoint());
    Caver::Proto::SceneObject objProto;
    objProto.set_identifier(unique.toStdString());
    auto* p = objProto.mutable_position();
    p->set_x(pos.x());
    p->set_y(pos.y());
    objProto.set_depth(pos.z());

    auto* compProto = objProto.add_component();
    compProto->set_class_name("WorldMeshComponent");
    compProto->set_identifier(1);

    Caver::WorldMeshComponent tempComp;
    if (linked && !templateName.isEmpty()) {
        tempComp.SetSharedAsset(asset, templateName.toStdString());
    } else {
        tempComp.SetLocalAsset(asset ? asset->Clone() : boost::shared_ptr<Caver::WorldMeshAsset>(), "");
    }
    tempComp.SaveToProtobufMessage(compProto);

    Caver::Proto::Scene singleScene;
    *singleScene.add_object() = std::move(objProto);
    const std::string singleBytes = singleScene.SerializeAsString();
    const QByteArray merged = ruby::native_scene::appendObject(
        sceneBytes(), QByteArray(singleBytes.data(), static_cast<qsizetype>(singleBytes.size())),
        unique, pos.x(), pos.y(), pos.z());
    return applySceneEdit(merged, index, false);
}

QString RecaverViewport::selectedObject() const { return objectName(selectedObjectIndex()); }
int RecaverViewport::selectedObjectIndex() const { return state_->renderer->Selection(); }

void RecaverViewport::selectObject(int index) {
    state_->renderer->SetSelection(index);
    reportSelection();
    update();
}

QList<int> RecaverViewport::selectedObjectIndices() const {
    const auto& selected = state_->renderer->Selections();
    return {selected.begin(), selected.end()};
}

void RecaverViewport::selectObjects(const QList<int>& indices, int primary) {
    state_->renderer->SetSelections({indices.cbegin(), indices.cend()}, primary);
    reportSelection();
    update();
}

void RecaverViewport::reportSelection() {
    const int selection = selectedObjectIndex();
    const auto indices = selectedObjectIndices();
    const auto handle = selection >= 0 ? state_->session->ObjectAt(static_cast<std::size_t>(selection))
                                        : Caver::Editor::ObjectHandle{};
    const bool changedPrimary = selection != state_->lastSelection ||
        handle.generation != state_->lastSelectedHandle.generation;
    if (changedPrimary || indices != state_->lastSelectionSet) {
        if (changedPrimary) state_->worldMeshTool->resetSelection();
        state_->lastSelectedHandle = handle;
        state_->lastSelection = selection;
        state_->lastSelectionSet = indices;
        emit selectionChanged(selectedObject());
        emit objectSelectionChanged(selection);
        emit objectSelectionSetChanged(indices, selection);
    }
}

void RecaverViewport::reportTransformEdit(int index) {
    emit objectTransformChanged(index);
    emit sceneModified();
    update();
}

void RecaverViewport::clearPendingPicks() {
    state_->overlapPress.reset();
    state_->contextPress.reset();
    state_->cameraMarkerPress.reset();
    state_->contextRow = -1;
    ++state_->objectMenuGeneration;
}

void RecaverViewport::resetInput() {
    clearPendingPicks();
    state_->renderer->FocusLost();
    state_->worldMeshTool->onFocusLost();
    state_->previewHeroKeys.clear();
    state_->session->ClearPreviewInput();
}

void RecaverViewport::showEvent(QShowEvent* event) {
    QOpenGLWidget::showEvent(event);
    state_->elapsed.start();
    state_->timer.start();
}

void RecaverViewport::saveCameraBookmark() const {
    Caver::Editor::ViewportCameraBookmark bookmark;
    if (state_->path.isEmpty() || !hasScene() || !state_->renderer->GetCameraBookmark(bookmark))
        return;
    const auto& p = bookmark.position;
    QSettings().setValue(cameraBookmarkKey(state_->path),
                         QVariantList{p.x, p.y, p.z, bookmark.yaw, bookmark.pitch, bookmark.distance});
}

void RecaverViewport::hideEvent(QHideEvent* event) {
    saveCameraBookmark();
    state_->timer.stop();
    resetInput();
    QOpenGLWidget::hideEvent(event);
}

void RecaverViewport::focusInEvent(QFocusEvent* event) {
    state_->renderer->FocusGained();
    QOpenGLWidget::focusInEvent(event);
}

void RecaverViewport::focusOutEvent(QFocusEvent* event) {
    resetInput();
    QOpenGLWidget::focusOutEvent(event);
}

void RecaverViewport::leaveEvent(QEvent* event) {
    state_->contextPress.reset();
    state_->renderer->PointerLeft();
    QOpenGLWidget::leaveEvent(event);
}

void RecaverViewport::dragEnterEvent(QDragEnterEvent* event) {
    const auto* mime = event->mimeData();
    if (hasScene() && !isSimulating() && !hasPlacementDraft() &&
        (mime->hasFormat(TemplateMime) || mime->hasFormat(ModelMime) || !modelDropPaths(*mime).isEmpty())) {
        event->setDropAction(Qt::CopyAction);
        event->accept();
    } else {
        QOpenGLWidget::dragEnterEvent(event);
    }
}

void RecaverViewport::dragMoveEvent(QDragMoveEvent* event) {
    // A drag has already passed the format check in dragEnterEvent.
    if (hasScene() && !isSimulating() && !hasPlacementDraft()) {
        event->setDropAction(Qt::CopyAction);
        event->accept();
    } else {
        event->ignore();
    }
}

void RecaverViewport::dropEvent(QDropEvent* event) {
    const auto* mime = event->mimeData();
    if (!hasScene() || isSimulating() || hasPlacementDraft()) {
        QOpenGLWidget::dropEvent(event);
        return;
    }
    const auto position = placementPoint(event->position());
    if (mime->hasFormat(TemplateMime)) {
        emit templateDropped(QString::fromUtf8(mime->data(TemplateMime)), position);
    } else if (mime->hasFormat(ModelMime)) {
        emit modelDropped(QString::fromUtf8(mime->data(ModelMime)), position);
    } else {
        const auto paths = modelDropPaths(*mime);
        if (paths.isEmpty()) {
            QOpenGLWidget::dropEvent(event);
            return;
        }
        QPointF cursor = event->position();
        for (const auto& path : paths) {
            emit modelDropped(path, placementPoint(cursor));
            cursor += QPointF(18, 18);
        }
    }
    event->setDropAction(Qt::CopyAction);
    event->accept();
}

void RecaverViewport::mouseMoveEvent(QMouseEvent* event) {
    if (state_->contextPress &&
        (event->position() - *state_->contextPress).manhattanLength() > QApplication::startDragDistance())
        state_->contextPress.reset();
    if (state_->overlapPress) {
        event->accept();
        return;
    }
    state_->worldMeshTool->onPointerMoved(event->position().x(), event->position().y());
    if (!state_->worldMeshTool->isInteracting())
        state_->renderer->PointerMoved(event->position().x(), event->position().y());
    event->accept();
}

void RecaverViewport::showObjectsUnderCursor(const QPoint& globalPosition) {
    if (isSimulating() || hasPlacementDraft() || isEditingMesh() ||
        state_->worldMeshTool->mode() != ruby::WorldMeshToolMode::None ||
        !context() || !context()->isValid()) return;
    const QPoint pos = mapFromGlobal(globalPosition);
    makeCurrent();
    const auto ratio = devicePixelRatioF();
    const auto rows = state_->renderer->PickObjectsUnderCursor(pos.x(), pos.y(), defaultFramebufferObject(),
        qRound(width() * ratio), qRound(height() * ratio), width(), height());
    doneCurrent();
    if (rows.empty()) {
        QToolTip::showText(globalPosition, tr("No selectable objects under the cursor."), this);
        return;
    }

    auto* menu = new QMenu(this);
    menu->addSection(tr("Select Under Cursor"));
    for (int row : rows) {
        const auto handle = state_->session->ObjectAt(row);
        const auto* object = state_->session->FindObject(handle);
        if (!object) continue;
        const auto has = [&](long interfaceId) { return object->ComponentWithInterface(interfaceId) != nullptr; };
        QString type = tr("Marker");
        if (has(Caver::EntityComponent::Interface())) type = tr("Character");
        else if (has(Caver::WorldMeshComponent::Interface())) type = tr("World Mesh");
        else if (has(Caver::GroundMeshComponent::Interface())) type = tr("Ground Mesh");
        else if (has(Caver::WaterMeshComponent::Interface())) type = tr("Water");
        else if (has(Caver::ModelComponent::Interface())) type = tr("Model");
        else if (has(Caver::SpriteComponent::Interface())) type = tr("Sprite");
        auto name = objectName(row).replace('&', QStringLiteral("&&"));
        if (name.isEmpty()) name = tr("Unnamed object");
        auto* action = menu->addAction(tr("%1   ·   %2 #%3").arg(name, type).arg(row + 1));
        connect(action, &QAction::hovered, this, [this, row, handle] {
            state_->renderer->SetPickPreview(state_->session->FindObject(handle) ? row : -1);
            update();
        });
        connect(action, &QAction::triggered, this, [this, row, handle] {
            if (state_->session->FindObject(handle)) selectObject(row);
        });
    }
    connect(menu, &QMenu::aboutToHide, this, [this, menu] {
        state_->renderer->SetPickPreview(-1);
        update();
        menu->deleteLater();
    });
    menu->popup(globalPosition);
}

bool RecaverViewport::previewGameCamera() const {
    return state_->session->IsGameCameraPreview();
}

bool RecaverViewport::isControllingPreviewHero() const { return state_->session->IsPreviewHeroControlled(); }
bool RecaverViewport::hasPreviewHero() const { return state_->session->PreviewHero() != nullptr; }

void RecaverViewport::togglePreviewHeroControl() {
    const bool start = !isControllingPreviewHero();
    if (start && (!isPlaying() || !hasPreviewHero())) return;
    resetInput();
    if (!state_->session->SetPreviewHeroControlled(start)) return;
    setFocus(Qt::ShortcutFocusReason);
    emit stateChanged();
    update();
}

void RecaverViewport::exitPreviewGameCamera() {
    if (!previewGameCamera()) return;
    // Keep held Hiro controls when detaching the camera with Escape.
    state_->session->SetGameCameraPreview(false);
    emit stateChanged();
    update();
}

bool RecaverViewport::spawnCameraAt(const QPointF& position) const {
    return !isSimulating() && !previewGameCamera() && !hasPlacementDraft() && !isEditingMesh() &&
           state_->renderer->HitSpawnCameraMarker(position.x(), position.y(), width(), height());
}

void RecaverViewport::showPreviewControls(const QPoint& globalPosition) {
    auto* menu = new QMenu(this);
    const auto add = [&](const QString& label, auto handler) {
        auto* action = menu->addAction(label);
        connect(action, &QAction::triggered, this, handler);
        return action;
    };
    Caver::Camera camera;
    Caver::Editor::ObjectHandle source;
    const bool hasSpawn = state_->session->GetSpawnCamera(camera, &source);
    add(previewGameCamera() ? tr("Exit Game Camera (Esc)") : tr("View Through Game Camera"), [this] {
        if (previewGameCamera()) {
            exitPreviewGameCamera();
            return;
        }
        if (state_->session->SetGameCameraPreview(true)) {
            emit stateChanged();
            update();
        }
    })->setEnabled(hasSpawn || isSimulating() || previewGameCamera());
    if (hasSpawn && !isSimulating()) {
        auto* spawn = add(tr("Select Source Spawn Point"), [this, source] {
            if (!state_->session->FindObject(source)) return;
            state_->session->SetGameCameraPreview(false);
            selectObject(static_cast<int>(source.index));
            emit stateChanged();
            update();
        });
        spawn->setToolTip(tr("The game camera follows the spawn. Move this object to change both positions."));
        menu->setToolTipsVisible(true);
    }
    if (isSimulating()) {
        menu->addSeparator();
        const bool hasHero = state_->session->PreviewHero();
        add(isControllingPreviewHero() ? tr("Exit Hiro Controls (H)") : tr("Control Hiro (H)"),
            [this] { togglePreviewHeroControl(); })->setEnabled(hasHero && (isPlaying() || isControllingPreviewHero()));
        add(hasHero ? tr("Despawn Preview Hero") : tr("Spawn Preview Hero"), [this, hasHero] {
            makeCurrent();
            {
                const CurrentEngineContext scoped(state_->renderer->Context());
                state_->session->SetPreviewHeroSpawned(!hasHero);
            }
            doneCurrent();
            resetInput();
            emit stateChanged();
            update();
        });
    }
    connect(menu, &QMenu::aboutToHide, menu, &QObject::deleteLater);
    menu->popup(globalPosition);
}

void RecaverViewport::updatePreviewHeroInput() {
    const auto axis = [this](int positive, int negative) {
        return static_cast<float>(state_->previewHeroKeys.contains(positive)) -
               static_cast<float>(state_->previewHeroKeys.contains(negative));
    };
    state_->session->SetPreviewMove(axis(Qt::Key_D, Qt::Key_A), axis(Qt::Key_W, Qt::Key_S));
}

void RecaverViewport::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && spawnCameraAt(event->position())) {
        state_->cameraMarkerPress = event->position();
        event->accept();
        return;
    }
    if (previewGameCamera() && !isSimulating() && event->button() == Qt::LeftButton) {
        event->accept();
        return;
    }
    if (const auto button = mouseButton(event->button())) {
        setFocus(Qt::MouseFocusReason);
        if (*button == ViewportButton::Select && event->modifiers().testFlag(Qt::AltModifier) &&
            !isSimulating() && !hasPlacementDraft() && !isEditingMesh() &&
            state_->worldMeshTool->mode() == ruby::WorldMeshToolMode::None) {
            state_->overlapPress = event->position();
            event->accept();
            return;
        }
        state_->worldMeshTool->onPointerMoved(event->position().x(), event->position().y());
        if (!isSimulating() && !hasPlacementDraft() && state_->worldMeshTool->onPointerButton(
                state_->session.get(), selectedObjectIndex(), *button, true, width(), height())) {
            event->accept();
            update();
            return;
        }
        state_->renderer->PointerMoved(event->position().x(), event->position().y());
        state_->renderer->PointerButton(*button, true, event->modifiers().testAnyFlags(
            Qt::ControlModifier | Qt::ShiftModifier), event->modifiers().testFlag(Qt::AltModifier));
        if (*button == ViewportButton::Look && !isSimulating() && !hasPlacementDraft())
            state_->contextPress = event->position();
        event->accept();
        return;
    }
    QOpenGLWidget::mousePressEvent(event);
}

void RecaverViewport::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && state_->cameraMarkerPress) {
        state_->cameraMarkerPress.reset();
        if (spawnCameraAt(event->position()))
            showPreviewControls(event->globalPosition().toPoint());
        event->accept();
        return;
    }
    if (previewGameCamera() && !isSimulating() && event->button() == Qt::LeftButton) {
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton && state_->overlapPress) {
        const auto press = std::exchange(state_->overlapPress, {});
        if ((event->position() - *press).manhattanLength() <= QApplication::startDragDistance())
            showObjectsUnderCursor(event->globalPosition().toPoint());
        event->accept();
        return;
    }
    if (const auto button = mouseButton(event->button())) {
        state_->worldMeshTool->onPointerMoved(event->position().x(), event->position().y());
        if (!isSimulating() && !hasPlacementDraft() && state_->worldMeshTool->onPointerButton(
                state_->session.get(), selectedObjectIndex(), *button, false, width(), height())) {
            event->accept();
            update();
            return;
        }
        state_->renderer->PointerMoved(event->position().x(), event->position().y());
        state_->renderer->PointerButton(*button, false);
        if (*button == ViewportButton::Look) {
            const auto press = std::exchange(state_->contextPress, {});
            const auto pos = event->position();
            if (press && context() && context()->isValid() &&
                (pos - *press).manhattanLength() <= QApplication::startDragDistance()) {
                makeCurrent();
                const auto scale = devicePixelRatioF();
                const int row = state_->renderer->PickObject(pos.x(), pos.y(), defaultFramebufferObject(),
                    qRound(width() * scale), qRound(height() * scale), width(), height());
                doneCurrent();
                state_->contextRow = row;
                const auto generation = ++state_->objectMenuGeneration;
                const auto global = event->globalPosition().toPoint();
                const auto handle = row >= 0 ? state_->session->ObjectAt(static_cast<std::size_t>(row))
                                             : Caver::Editor::ObjectHandle{};
                QTimer::singleShot(QApplication::doubleClickInterval(), this, [this, row, global, generation, handle] {
                    if (generation != state_->objectMenuGeneration) return;
                    state_->contextRow = -1;
                    if (row >= 0 && state_->session->FindObject(handle)) emit objectMenuRequested(row, global);
                });
            }
        }
        event->accept();
        return;
    }
    QOpenGLWidget::mouseReleaseEvent(event);
}

void RecaverViewport::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::RightButton && state_->contextRow >= 0 && !isSimulating()) {
        ++state_->objectMenuGeneration;
        state_->contextPress.reset();
        const int row = std::exchange(state_->contextRow, -1);
        emit objectModelEditRequested(row, event->globalPosition().toPoint());
        event->accept();
        return;
    }
    QOpenGLWidget::mouseDoubleClickEvent(event);
}

void RecaverViewport::wheelEvent(QWheelEvent* event) {
    const float steps = event->angleDelta().y() / 120.0f;
    state_->renderer->PointerMoved(event->position().x(), event->position().y());
    state_->renderer->Wheel(steps);
    event->accept();
}

void RecaverViewport::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape && state_->renderer->MeshObject() >= 0) {
        state_->renderer->EndMeshEdit();
        event->accept();
        update();
        return;
    }
    if (event->isAutoRepeat()) return;
    if (event->key() == Qt::Key_Escape && previewGameCamera()) {
        exitPreviewGameCamera();
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_H && hasPreviewHero() && (isPlaying() || isControllingPreviewHero()) &&
        !event->modifiers().testAnyFlags(Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) {
        togglePreviewHeroControl();
        event->accept();
        return;
    }
    if (isControllingPreviewHero() && (event->key() == Qt::Key_W || event->key() == Qt::Key_A ||
        event->key() == Qt::Key_S || event->key() == Qt::Key_D)) {
        state_->previewHeroKeys.insert(event->key());
        updatePreviewHeroInput();
        event->accept();
        return;
    }
    if (!isSimulating() && event->key() == Qt::Key_Escape) {
        selectObject(-1);
        event->accept();
        return;
    }
    if (const auto key = cameraKey(event->key())) {
        state_->renderer->Key(*key, true);
        event->accept();
        return;
    }
    if (const auto button = gameButton(event->key());
        isControllingPreviewHero() && button != Caver::GameControlButtonNone) {
        state_->session->SetGameControl(button, true);
        event->accept();
        return;
    }
    QOpenGLWidget::keyPressEvent(event);
}

void RecaverViewport::keyReleaseEvent(QKeyEvent* event) {
    if (event->isAutoRepeat()) return;
    if (state_->previewHeroKeys.remove(event->key())) {
        updatePreviewHeroInput();
        event->accept();
        return;
    }
    if (const auto key = cameraKey(event->key())) {
        state_->renderer->Key(*key, false);
        event->accept();
        return;
    }
    if (const auto button = gameButton(event->key());
        isControllingPreviewHero() && button != Caver::GameControlButtonNone) {
        state_->session->SetGameControl(button, false);
        event->accept();
        return;
    }
    QOpenGLWidget::keyReleaseEvent(event);
}
