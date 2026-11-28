#include "recaver_viewport.h"
#include "studio_theme.h"
#include "ruby/theme/ruby_theme.h"
#include "ruby/editor/native_scene_tools.h"

#include "caver/component/ModelComponent.h"
#include "caver/component/WorldMeshComponent.h"
#include "caver/editor/EditorSession.h"
#include "caver/editor/EditorViewport.h"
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
#include <QDragEnterEvent>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHash>
#include <QKeyEvent>
#include <QMimeData>
#include <QOpenGLContext>
#include <QPainter>
#include <QQuaternion>
#include <QtMath>
#include <QSet>
#include <QSurfaceFormat>
#include <QTimer>
#include <QtConcurrentRun>
#include <cmath>
#include <optional>
#include <utility>

namespace {

using Caver::Editor::ViewportButton;
using Caver::Editor::ViewportKey;

constexpr auto TemplateMime = "application/x-ruby-template";
constexpr auto ModelMime = "application/x-ruby-model";

QStringList modelDropPaths(const QMimeData& mime) {
    QStringList paths;
    for (const auto& url : mime.urls()) {
        if (!url.isLocalFile()) continue;
        const QFileInfo file(url.toLocalFile());
        const auto suffix = file.suffix().toLower();
        if (file.isFile() && (suffix == "glb" || suffix == "pod"))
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
    QByteArray meshPreview;
    std::uint64_t meshEditId = 0;
    std::uint64_t meshBakeEditId = 0;
    bool meshBakeRunning = false;
    bool meshPreviewDirty = false;
    bool pendingOpen = false;
    std::optional<QPointF> contextPress;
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
    state_->worldMeshTool->setOnMeshMutated([this] { notifySceneMutated(); });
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

    // A caller outside paintGL must make the widget's share group current.
    const bool switchContext = QOpenGLContext::currentContext() != context();
    if (switchContext) makeCurrent();
    bool opened;
    {
        const CurrentEngineContext scoped(state_->renderer->Context());
        state_->session->SetResourcesDirectory(resources.toStdString());
        opened = encoded
            ? state_->session->OpenSceneBytes(encoded->constData(), static_cast<std::size_t>(encoded->size()))
            : state_->session->OpenScene(QFile::encodeName(path).toStdString());
        if (!opened) state_->session->SetResourcesDirectory(state_->resources.toStdString());
    }
    if (switchContext) doneCurrent();
    if (!opened) return fail(tr("Could not open scene %1").arg(path));
    state_->path = path;
    state_->resources = resources;
    state_->error.clear();
    state_->renderer->SceneOpened();
    state_->worldMeshTool->onSceneOpened(state_->session.get());
    reportSelection();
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
            state_->session->SetGroundMeshPreview(state_->session->ObjectAt(meshIndex),
                state_->meshPreview.constData(), static_cast<std::size_t>(state_->meshPreview.size()));
        }
        state_->meshPreview.clear();
    }
    const auto changes = state_->renderer->Render(defaultFramebufferObject(),
        qRound(width() * ratio), qRound(height() * ratio), width(), height(), seconds);
    state_->worldMeshTool->onFrameUpdate(state_->session.get(), seconds, width(), height());
    state_->worldMeshTool->renderGL(state_->session.get(), selectedObjectIndex(),
                                    qRound(width() * ratio), qRound(height() * ratio), width(), height());
    if (state_->renderer->MeshObject() >= 0) {
        state_->meshPreviewDirty |= changes.meshPreviewChanged;
        // Only queue the latest contour after the current bake completes.
        // Render each completed valid result while the next one is baking.
        if (state_->meshPreviewDirty && !state_->meshBakeRunning) {
            state_->meshPreviewDirty = false;
            state_->meshBakeRunning = true;
            state_->meshBakeEditId = state_->meshEditId;
            state_->meshBake.setFuture(QtConcurrent::run(
                ruby::native_scene::previewTerrain, state_->meshSource,
                terrainVertices(*state_->renderer), state_->renderer->MeshGenerator()));
        }
    } else {
        state_->meshPreviewDirty = false;
        state_->meshSource.clear();
    }
    if (changes.transformedObject >= 0) reportTransformEdit(changes.transformedObject);
    reportSelection();
    if (changes.simulationChanged) emit stateChanged();
    if (changes.lightingChanged) emit gameLightingChanged(gameLighting());
    if (changes.meshEditRequested)
        QMetaObject::invokeMethod(this, &RecaverViewport::beginMeshEdit, Qt::QueuedConnection);
    if (changes.meshApplyRequested)
        QMetaObject::invokeMethod(this, &RecaverViewport::applyMeshEdit, Qt::QueuedConnection);
}

bool RecaverViewport::hasScene() const { return state_->session->GetScene() != nullptr; }
QString RecaverViewport::errorString() const { return state_->error; }
bool RecaverViewport::isPlaying() const { return state_->session->IsPlaying(); }
bool RecaverViewport::isSimulating() const { return state_->session->IsSimulating(); }
bool RecaverViewport::gameLighting() const { return state_->renderer->GameLighting(); }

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

std::optional<ruby::InspectedSceneObject> RecaverViewport::inspectObject(int index) const {
    if (index < 0 || index >= objectCount()) return std::nullopt;
    const auto* object = state_->session->FindObject(state_->session->ObjectAt(index));
    if (!object) return std::nullopt;

    Caver::Proto::SceneObject authored;
    const auto bytes = ruby::native_scene::serializedObject(sceneBytes(), index);
    if (bytes.isNull() || !authored.ParseFromArray(bytes.constData(), bytes.size()))
        return std::nullopt;

    ruby::InspectedSceneObject inspection;
    inspection.templateName = QString::fromStdString(authored.template_name());
    inspection.templateResolved = bool(object->m_template);
    inspection.locked = object->IsInLockedGroup();
    inspection.modelCollision = hasModelCollision(*state_->session->GetScene(), *object);
    inspection.canAddModelCollision = !inspection.modelCollision && !inspection.locked &&
        !isSimulating() && canAddModelCollision(*object);
    inspection.hidden = authored.hidden();
    if (authored.has_local_aabb())
        inspection.bounds = QByteArray::fromStdString(authored.local_aabb().SerializeAsString());
    if (authored.has_on_load())
        inspection.onLoad = QByteArray::fromStdString(authored.on_load().SerializeAsString());

    const Caver::Proto::SceneObject* templateSource = nullptr;
    if (const auto& objectTemplate = object->m_template) {
        // The template can outlive its source library. Walk libraries owned by
        // the current scene before looking up the original protobuf.
        const auto* root = state_->session->GetScene()->m_objectLibrary.get();
        QList<const Caver::ObjectLibrary*> pending{root};
        QSet<const Caver::ObjectLibrary*> visited;
        while (!pending.isEmpty()) {
            const auto* library = pending.takeLast();
            if (!library || visited.contains(library)) continue;
            visited.insert(library);
            if (library == objectTemplate->m_library) {
                const auto entry = library->m_templates.find(authored.template_name());
                if (entry != library->m_templates.end() &&
                    entry->second.objectTemplate == objectTemplate && entry->second.protoTemplate) {
                    templateSource = &entry->second.protoTemplate->object();
                }
                break;
            }
            for (const auto& imported : library->m_importedLibraries) pending.append(imported.get());
        }
    }

    QHash<int, const Caver::Proto::Component*> byId;
    if (templateSource) {
        for (int i = 0; i < templateSource->component_size(); ++i) {
            const auto& component = templateSource->component(i);
            if (component.identifier() != 0) byId.insert(component.identifier(), &component);
        }
    }
    const auto describe = [](const Caver::Proto::Component& component, ruby::ComponentOrigin origin) {
        return ruby::InspectedComponent{
            QString::fromStdString(component.class_name()),
            QString::fromStdString(component.label()),
            component.has_identifier() ? std::optional<int>(component.identifier()) : std::nullopt,
            QByteArray::fromStdString(component.SerializeAsString()), origin
        };
    };
    const auto packets = ruby::native_scene::serializedComponents(bytes);
    for (int i = 0; i < authored.component_size(); ++i) {
        const auto& component = authored.component(i);
        const bool overridden = byId.contains(component.identifier());
        auto description = describe(component, overridden ? ruby::ComponentOrigin::Override
                                                          : ruby::ComponentOrigin::Local);
        // The generated lite protobuf drops unknown extensions on decode.
        if (i < packets.size()) description.source = packets[i];
        inspection.components.append(std::move(description));
    }

    std::vector<boost::intrusive_ptr<Caver::Component>> inherited;
    object->GetTemplateComponents(&inherited);
    for (const auto& component : inherited) {
        if (const auto* source = byId.value(component->m_identifier)) {
            inspection.components.append(describe(*source, ruby::ComponentOrigin::Inherited));
        } else {
            inspection.components.append({QString::fromStdString(component->className()), {},
                                          component->m_identifier, {}, ruby::ComponentOrigin::Inherited});
        }
    }
    return inspection;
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
    auto outline = ruby::native_scene::terrainOutline(sceneBytes(), index);
    std::vector<Caver::Editor::MeshVertex> points;
    points.reserve(outline.vertices.size());
    for (const auto& point : outline.vertices)
        points.push_back({{static_cast<float>(point.position.x()), static_cast<float>(point.position.y())},
                          point.frontDepth, point.backDepth});
    if (state_->renderer->BeginMeshEdit(index, std::move(points), outline.generator)) {
        ++state_->meshEditId;
        state_->meshSource = std::move(outline.source);
        state_->meshPreview.clear();
        state_->meshPreviewDirty = false;
    } else {
        emit errorOccurred(tr("Select an unlocked object with an authored terrain outline."));
    }
    update();
}

void RecaverViewport::applyMeshEdit() {
    const int index = state_->renderer->MeshObject();
    if (index < 0) return;
    QString error;
    const auto bytes = ruby::native_scene::regenerateTerrain(
        sceneBytes(), index, terrainVertices(*state_->renderer), state_->renderer->MeshGenerator(), error);
    if (bytes.isNull() || !applySceneEdit(bytes, index))
        emit errorOccurred(error.isEmpty() ? tr("Could not apply the terrain edit.") : error);
}

bool RecaverViewport::undo() { return replayTransform(false); }
bool RecaverViewport::redo() { return replayTransform(true); }

void RecaverViewport::frameScene() {
    state_->renderer->Key(ViewportKey::Frame, true);
    state_->renderer->Key(ViewportKey::Frame, false);
    state_->worldMeshTool->onFrameScene(state_->session.get(), selectedObjectIndex());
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

void RecaverViewport::notifySceneMutated() {
    emit sceneModified();
    emit stateChanged();
    update();
}

bool RecaverViewport::appendWorldMeshObject(const QString& templateName,
                                            const boost::shared_ptr<Caver::WorldMeshAsset>& asset,
                                            const QString& name, bool linked) {
    if (!hasScene() || isSimulating()) return false;
    const int index = objectCount();
    QSet<QString> names;
    for (int row = 0; row < index; ++row)
        names.insert(objectName(row));
    QString unique = name.isEmpty() ? QStringLiteral("world_mesh") : name;
    for (int suffix = 2; names.contains(unique); ++suffix)
        unique = (name.isEmpty() ? QStringLiteral("world_mesh") : name) + QString::number(suffix);

    const QVector3D pos = placementPoint();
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
        if (!templateName.isEmpty())
            tempComp.SetTemplateName(templateName.toStdString());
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
    if (selection != state_->lastSelection || indices != state_->lastSelectionSet) {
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

void RecaverViewport::resetInput() {
    state_->renderer->FocusLost();
    state_->worldMeshTool->onFocusLost();
    for (auto button : {Caver::GameControlButton1, Caver::GameControlButton2, Caver::GameControlButton3})
        state_->session->SetGameControl(button, false);
}

void RecaverViewport::showEvent(QShowEvent* event) {
    QOpenGLWidget::showEvent(event);
    state_->elapsed.start();
    state_->timer.start();
}

void RecaverViewport::hideEvent(QHideEvent* event) {
    state_->timer.stop();
    resetInput();
    QOpenGLWidget::hideEvent(event);
}

void RecaverViewport::focusOutEvent(QFocusEvent* event) {
    state_->contextPress.reset();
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
    state_->worldMeshTool->onPointerMoved(event->position().x(), event->position().y());
    if (!state_->worldMeshTool->isInteracting())
        state_->renderer->PointerMoved(event->position().x(), event->position().y());
    event->accept();
}

void RecaverViewport::mousePressEvent(QMouseEvent* event) {
    if (const auto button = mouseButton(event->button())) {
        setFocus(Qt::MouseFocusReason);
        state_->worldMeshTool->onPointerMoved(event->position().x(), event->position().y());
        if (!isSimulating() && state_->worldMeshTool->onPointerButton(
                state_->session.get(), selectedObjectIndex(), *button, true, width(), height())) {
            event->accept();
            update();
            return;
        }
        state_->renderer->PointerMoved(event->position().x(), event->position().y());
        state_->renderer->PointerButton(*button, true, event->modifiers().testAnyFlags(
            Qt::ControlModifier | Qt::ShiftModifier));
        if (*button == ViewportButton::Look && !isSimulating() && !hasPlacementDraft())
            state_->contextPress = event->position();
        event->accept();
        return;
    }
    QOpenGLWidget::mousePressEvent(event);
}

void RecaverViewport::mouseReleaseEvent(QMouseEvent* event) {
    if (const auto button = mouseButton(event->button())) {
        state_->worldMeshTool->onPointerMoved(event->position().x(), event->position().y());
        if (!isSimulating() && state_->worldMeshTool->onPointerButton(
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
                if (row >= 0)
                    emit objectMenuRequested(row, event->globalPosition().toPoint());
            }
        }
        event->accept();
        return;
    }
    QOpenGLWidget::mouseReleaseEvent(event);
}

void RecaverViewport::wheelEvent(QWheelEvent* event) {
    const float steps = event->angleDelta().y() / 120.0f;
    state_->worldMeshTool->onWheel(steps);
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
    if (!isSimulating() && event->key() == Qt::Key_Escape) {
        selectObject(-1);
        event->accept();
        return;
    }
    if (const auto key = cameraKey(event->key())) {
        state_->worldMeshTool->onKey(*key, true);
        state_->renderer->Key(*key, true);
        event->accept();
        return;
    }
    if (const auto button = gameButton(event->key()); button != Caver::GameControlButtonNone) {
        state_->session->SetGameControl(button, true);
        event->accept();
        return;
    }
    QOpenGLWidget::keyPressEvent(event);
}

void RecaverViewport::keyReleaseEvent(QKeyEvent* event) {
    if (event->isAutoRepeat()) return;
    if (const auto key = cameraKey(event->key())) {
        state_->worldMeshTool->onKey(*key, false);
        state_->renderer->Key(*key, false);
        event->accept();
        return;
    }
    if (const auto button = gameButton(event->key()); button != Caver::GameControlButtonNone) {
        state_->session->SetGameControl(button, false);
        event->accept();
        return;
    }
    QOpenGLWidget::keyReleaseEvent(event);
}
