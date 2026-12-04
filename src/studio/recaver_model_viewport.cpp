#include "recaver_model_viewport.h"
#include "studio_theme.h"
#include "ruby/theme/ruby_theme.h"

#include "caver/editor/ModelViewport.h"
#include "caver/model/GLBLoader.h"
#include "caver/render/RenderingContext.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QEvent>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QOpenGLContext>
#include <QPainter>
#include <QSurfaceFormat>
#include <QTimer>
#include <QSet>
#include <QWheelEvent>
#include <QtConcurrentRun>

#include <algorithm>
#include <exception>
#include <optional>
#include <utility>

namespace {

using Caver::Editor::SketchElement;
using Caver::Editor::ViewportButton;
using Caver::Editor::ViewportKey;

Caver::Color engineColor(const char* value) {
    const QColor color(QString::fromLatin1(value));
    return {static_cast<unsigned char>(color.red()),
            static_cast<unsigned char>(color.green()),
            static_cast<unsigned char>(color.blue()),
            static_cast<unsigned char>(color.alpha())};
}

std::optional<ViewportButton> mouseButton(Qt::MouseButton button) {
    switch (button) {
    case Qt::LeftButton:   return ViewportButton::Select;
    case Qt::RightButton:  return ViewportButton::Look;
    case Qt::MiddleButton: return ViewportButton::Pan;
    default:               return std::nullopt;
    }
}

std::optional<ViewportKey> cameraKey(int key) {
    switch (key) {
    case Qt::Key_W:     return ViewportKey::Forward;
    case Qt::Key_S:     return ViewportKey::Backward;
    case Qt::Key_A:     return ViewportKey::Left;
    case Qt::Key_D:     return ViewportKey::Right;
    case Qt::Key_Q:     return ViewportKey::Down;
    case Qt::Key_E:     return ViewportKey::Up;
    case Qt::Key_Shift: return ViewportKey::Fast;
    case Qt::Key_F:     return ViewportKey::Frame;
    default:            return std::nullopt;
    }
}

} // namespace

struct RecaverModelViewport::State {
    bool meshLodPreview = false;
    std::unique_ptr<Caver::Editor::ModelViewport> viewport =
        std::make_unique<Caver::Editor::ModelViewport>();
    QTimer timer;
    QElapsedTimer elapsed;
    QSet<int> movementKeys;

    struct OpenRequest {
        QString path;
        QString resources;
        quint64 generation;
    };
    QFutureWatcher<boost::shared_ptr<Caver::GLBLoader>> glbWatcher;
    std::optional<OpenRequest> queuedGLB;
    std::optional<OpenRequest> currentGLB;
    std::optional<OpenRequest> preparedRequest;
    boost::shared_ptr<Caver::GLBLoader> preparedGLB;
    quint64 loadGeneration = 0;
    bool loading = false;

    PendingKind pendingKind = PendingKind::None;
    QString pendingPath;
    QString pendingResources;
    QByteArray sketchBytes;
    int sketchPart = -1;
    int sketchElement = -1;
    SketchElement sketchMode = SketchElement::Object;
    QVector3D sketchPivot;
    QQuaternion sketchOrientation;
    int sketchOp = 0;
    bool sketchLocal = false;
    bool sketchSnap = false;
    bool sketchDragging = false;

    QString error;
    QColor canvasColor;
    QColor textColor;
};

RecaverModelViewport::RecaverModelViewport(QWidget* parent)
    : QOpenGLWidget(parent), state_(std::make_unique<State>()) {
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setVersion(3, 3);
    format.setDepthBufferSize(24);
    format.setStencilBufferSize(8);
    setFormat(format);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    state_->timer.setInterval(16);
    applyStudioTheme();
    connect(&state_->timer, &QTimer::timeout, this, [this] {
        if (isPlaying() || !state_->movementKeys.isEmpty() ||
            (state_->viewport && state_->viewport->HasPendingMeshLoads())) update();
    });
    connect(&state_->glbWatcher, &QFutureWatcherBase::finished, this, [this] {
        auto request = std::exchange(state_->currentGLB, std::nullopt);
        if (!request) return;
        if (request->generation == state_->loadGeneration) {
            state_->preparedRequest = std::move(request);
            try {
                state_->preparedGLB = state_->glbWatcher.result();
            } catch (const std::exception&) {
                state_->preparedGLB.reset();
            }
            installPreparedGLB();
        }
        // Do not keep the finished import and its buffers alive in the watcher.
        state_->glbWatcher.setFuture({});
        startNextGLB();
    });
}

RecaverModelViewport::~RecaverModelViewport() {
    if (context()) disconnect(context(), nullptr, this, nullptr);
    cleanupGL(false);
}

void RecaverModelViewport::applyStudioTheme() {
    const auto applied = qApp->property(ruby::theme::kAppliedThemeProperty);
    const auto& palette = ruby::theme::get_palette(static_cast<ruby::theme::ThemeId>(applied.toInt()));
    const Caver::Editor::ViewportPalette colors{
        engineColor(palette.bg_darkest), engineColor(palette.bg_medium), engineColor(palette.bg_light),
        engineColor(palette.bg_highlight), engineColor(palette.border), engineColor(palette.text_primary),
        engineColor(palette.text_secondary), engineColor(palette.accent), engineColor(palette.info)
    };
    state_->canvasColor = QColor(colors.background.r, colors.background.g, colors.background.b);
    state_->textColor = QColor(colors.text.r, colors.text.g, colors.text.b);
    if (state_->viewport)
        state_->viewport->SetPalette(colors);
}

void RecaverModelViewport::changeEvent(QEvent* event) {
    if (event->type() == QEvent::StyleChange) {
        applyStudioTheme();
        update();
    }
    QOpenGLWidget::changeEvent(event);
}

void RecaverModelViewport::initializeGL() {
    connect(context(), &QOpenGLContext::aboutToBeDestroyed, this, [this] { cleanupGL(true); }, Qt::DirectConnection);
    if (!state_->viewport->Initialize([](const char* name) -> Caver::GL3ProcAddress {
            auto* current = QOpenGLContext::currentContext();
            return current ? current->getProcAddress(name) : nullptr;
        })) {
        state_->error = tr("Could not initialize the ReCaver OpenGL 3.3 model viewport.");
        emit errorOccurred(state_->error);
        return;
    }
    state_->elapsed.start();
    if (!installPreparedGLB()) loadPending();
}

void RecaverModelViewport::cleanupGL(bool recreate) {
    if (!state_->viewport || !state_->viewport->Context()) return;
    const PendingKind kind = hasModel() ? PendingKind::Model : (hasTexture() ? PendingKind::Texture : PendingKind::None);
    const QString path = currentPath();
    const QString res = state_->pendingResources;

    const bool grid = showGrid();
    const bool wire = wireframe();
    const bool skel = showSkeleton();
    const bool bounds = showBounds();
    const bool cube = showViewCube();
    const bool lighting = gameLighting();

    makeCurrent();
    state_->viewport->Release();
    state_->viewport.reset();
    doneCurrent();

    if (recreate) {
        state_->viewport = std::make_unique<Caver::Editor::ModelViewport>();
        state_->viewport->SetShowGrid(grid);
        state_->viewport->SetWireframe(wire);
        state_->viewport->SetShowSkeleton(skel);
        state_->viewport->SetShowBounds(bounds);
        state_->viewport->SetShowViewCube(cube);
        state_->viewport->SetGameLighting(lighting);
        state_->viewport->SetMeshLodPreview(state_->meshLodPreview);
        applyStudioTheme();
        if (!state_->loading && kind != PendingKind::None && !path.isEmpty()) {
            state_->pendingKind = kind;
            state_->pendingPath = path;
            state_->pendingResources = res;
        }
    }
}

bool RecaverModelViewport::loadPending() {
    if (state_->pendingKind == PendingKind::None) return false;
    const PendingKind kind = std::exchange(state_->pendingKind, PendingKind::None);
    const QString path = std::exchange(state_->pendingPath, {});
    const QString res = state_->pendingResources;
    if (kind == PendingKind::Model) {
        if (!state_->sketchBytes.isEmpty()) return previewSketch(path, res, state_->sketchBytes);
        return openModel(path, res);
    }
    if (kind == PendingKind::Texture)
        return openTexture(path, res);
    return false;
}

bool RecaverModelViewport::openModel(const QString& modelPath, const QString& resourcesDirectory) {
    cancelPendingModelLoad();
    state_->error.clear();
    state_->sketchBytes.clear();
    state_->sketchPart = state_->sketchElement = -1;
    state_->sketchDragging = false;
    state_->pendingResources = resourcesDirectory;
    if (modelPath.endsWith(QStringLiteral(".glb"), Qt::CaseInsensitive) && QFileInfo(modelPath).isFile()) {
        state_->queuedGLB = State::OpenRequest{modelPath, resourcesDirectory, state_->loadGeneration};
        state_->loading = true;
        startNextGLB();
        update();
        return true;
    }
    if (!context() || !context()->isValid() || !state_->viewport->Context()) {
        state_->pendingKind = PendingKind::Model;
        state_->pendingPath = modelPath;
        return true;
    }

    makeCurrent();
    const bool ok = state_->viewport->LoadModel(
        modelPath.toStdString(),
        resourcesDirectory.toStdString());
    doneCurrent();

    if (!ok) {
        state_->error = QString::fromStdString(state_->viewport->ErrorString());
        emit errorOccurred(state_->error);
        update();
        return false;
    }

    const auto& stats = state_->viewport->Stats();
    emit modelLoaded(QFileInfo(modelPath).fileName(), stats.meshCount, stats.vertexCount);
    update();
    return true;
}

void RecaverModelViewport::cancelPendingModelLoad() {
    ++state_->loadGeneration;
    state_->queuedGLB.reset();
    state_->preparedRequest.reset();
    state_->preparedGLB.reset();
    state_->pendingKind = PendingKind::None;
    state_->pendingPath.clear();
    state_->loading = false;
}

bool RecaverModelViewport::modelLoading() const { return state_->loading; }

void RecaverModelViewport::startNextGLB() {
    if (state_->currentGLB || !state_->queuedGLB) return;
    state_->currentGLB = std::exchange(state_->queuedGLB, std::nullopt);
    const QString path = state_->currentGLB->path;
    state_->glbWatcher.setFuture(QtConcurrent::run([path]() -> boost::shared_ptr<Caver::GLBLoader> {
        boost::shared_ptr<Caver::GLBLoader> loader(new Caver::GLBLoader);
        if (!loader->ReadLocalModelFromFile(path.toStdString())) return {};
        return loader;
    }));
}

bool RecaverModelViewport::installPreparedGLB() {
    if (!state_->preparedRequest || !context() || !context()->isValid() ||
        !state_->viewport || !state_->viewport->Context()) return false;
    const auto request = std::exchange(state_->preparedRequest, std::nullopt);
    auto prepared = std::move(state_->preparedGLB);
    state_->loading = false;
    const bool ownedContext = QOpenGLContext::currentContext() != context();
    if (ownedContext) makeCurrent();
    const bool loaded = prepared && state_->viewport->LoadPreparedGLB(
        request->path.toStdString(), request->resources.toStdString(), prepared);
    if (!prepared) state_->viewport->Clear();
    if (ownedContext) doneCurrent();
    if (!loaded) {
        state_->error = prepared ? QString::fromStdString(state_->viewport->ErrorString())
                                 : tr("Could not read GLB: %1").arg(QFileInfo(request->path).fileName());
        emit errorOccurred(state_->error);
    } else {
        const auto& stats = state_->viewport->Stats();
        emit modelLoaded(QFileInfo(request->path).fileName(), stats.meshCount, stats.vertexCount);
    }
    update();
    return true;
}

bool RecaverModelViewport::previewSketch(const QString& path, const QString& resources,
                                         const QByteArray& bytes) {
    cancelPendingModelLoad();
    state_->sketchBytes = bytes;
    if (!context() || !context()->isValid() || !state_->viewport->Context()) {
        state_->pendingKind = PendingKind::Model;
        state_->pendingPath = path;
        state_->pendingResources = resources;
        return true;
    }
    makeCurrent();
    const bool preserveView = currentPath() == path;
    const bool ok = state_->viewport->LoadModel(path.toStdString(), resources.toStdString(),
        bytes.constData(), static_cast<std::size_t>(bytes.size()), preserveView);
    state_->viewport->SetPlaying(false);
    state_->viewport->SetSketchTools(state_->sketchOp, state_->sketchLocal, state_->sketchSnap);
    setSketchSelection(state_->sketchPart, state_->sketchMode, state_->sketchElement,
                       state_->sketchPivot, state_->sketchOrientation);
    doneCurrent();
    if (!ok) emit errorOccurred(QString::fromStdString(state_->viewport->ErrorString()));
    update();
    return ok;
}

void RecaverModelViewport::setSketchSelection(int part, SketchElement mode, int element,
                                              const QVector3D& pivot, const QQuaternion& orientation) {
    auto& s = *state_;
    s.sketchPart = part;
    s.sketchMode = mode;
    s.sketchElement = element;
    s.sketchPivot = pivot;
    s.sketchOrientation = orientation;
    s.viewport->SetSketchSelection(part, mode, element, {pivot.x(), pivot.y(), pivot.z()},
        {orientation.x(), orientation.y(), orientation.z(), orientation.scalar()});
    update();
}

void RecaverModelViewport::setSketchTools(int operation, bool local, bool snap) {
    state_->sketchOp = operation;
    state_->sketchLocal = local;
    state_->sketchSnap = snap;
    state_->sketchDragging = false;
    state_->viewport->SetSketchTools(operation, local, snap);
    update();
}

void RecaverModelViewport::setSketchMode(SketchElement mode) {
    state_->sketchMode = mode;
}

void RecaverModelViewport::frameSketchSelection() {
    state_->viewport->FrameSketchSelection();
    update();
}

bool RecaverModelViewport::openTexture(const QString& imagePath, const QString& resourcesDirectory) {
    cancelPendingModelLoad();
    state_->error.clear();
    state_->sketchBytes.clear();
    state_->sketchPart = state_->sketchElement = -1;
    state_->sketchDragging = false;
    state_->pendingResources = resourcesDirectory;
    if (!context() || !context()->isValid() || !state_->viewport->Context()) {
        state_->pendingKind = PendingKind::Texture;
        state_->pendingPath = imagePath;
        return true;
    }

    makeCurrent();
    const bool ok = state_->viewport->LoadTexture(
        imagePath.toStdString(),
        resourcesDirectory.toStdString());
    doneCurrent();

    if (!ok) {
        state_->error = QString::fromStdString(state_->viewport->ErrorString());
        emit errorOccurred(state_->error);
        update();
        return false;
    }
    update();
    return true;
}

void RecaverModelViewport::clear() {
    cancelPendingModelLoad();
    state_->error.clear();
    if (state_->viewport && state_->viewport->Context() && context() && context()->isValid()) {
        makeCurrent();
        state_->viewport->Clear();
        doneCurrent();
    } else if (state_->viewport) {
        state_->viewport->Clear();
    }
    update();
}

bool RecaverModelViewport::hasModel() const { return state_->viewport && state_->viewport->Stats().hasModel; }
bool RecaverModelViewport::hasGLB() const { return state_->viewport && state_->viewport->Stats().isGLB; }
bool RecaverModelViewport::hasTexture() const { return state_->viewport && state_->viewport->Stats().hasTexture; }
QString RecaverModelViewport::currentPath() const {
    return state_->viewport ? QString::fromStdString(state_->viewport->CurrentPath()) : QString();
}
QString RecaverModelViewport::errorString() const { return state_->error; }

int RecaverModelViewport::meshCount() const { return state_->viewport ? state_->viewport->Stats().meshCount : 0; }
int RecaverModelViewport::vertexCount() const { return state_->viewport ? state_->viewport->Stats().vertexCount : 0; }
int RecaverModelViewport::triangleCount() const { return state_->viewport ? state_->viewport->Stats().triangleCount : 0; }
int RecaverModelViewport::boneCount() const { return state_->viewport ? state_->viewport->Stats().boneCount : 0; }

QVector3D RecaverModelViewport::boundsMin() const {
    if (!state_->viewport) return {};
    const auto& b = state_->viewport->Stats().boundsMin;
    return {b.x, b.y, b.z};
}

QVector3D RecaverModelViewport::boundsMax() const {
    if (!state_->viewport) return {};
    const auto& b = state_->viewport->Stats().boundsMax;
    return {b.x, b.y, b.z};
}

QStringList RecaverModelViewport::animationClips() const {
    QStringList list;
    if (!state_->viewport) return list;
    const int count = state_->viewport->AnimationClipCount();
    list.reserve(count);
    for (int i = 0; i < count; ++i)
        list.append(QString::fromStdString(state_->viewport->AnimationClipName(i)));
    return list;
}

int RecaverModelViewport::activeAnimationClip() const {
    return state_->viewport ? state_->viewport->ActiveAnimationClip() : -1;
}

void RecaverModelViewport::setAnimationClip(int index) {
    if (!state_->viewport) return;
    state_->viewport->SetActiveAnimationClip(index);
    update();
}

int RecaverModelViewport::frameCount() const {
    return state_->viewport ? state_->viewport->FrameCount() : 0;
}

float RecaverModelViewport::currentFrame() const {
    return state_->viewport ? state_->viewport->CurrentFrame() : 0.0f;
}

void RecaverModelViewport::setFrame(float frame) {
    if (!state_->viewport) return;
    state_->viewport->SetFrame(frame);
    update();
}

bool RecaverModelViewport::isPlaying() const {
    return state_->viewport && state_->viewport->IsPlaying();
}

void RecaverModelViewport::setPlaying(bool playing) {
    if (!state_->viewport) return;
    state_->viewport->SetPlaying(playing);
    update();
}

void RecaverModelViewport::resetCamera() {
    if (!state_->viewport) return;
    state_->viewport->ResetCamera();
    update();
}

void RecaverModelViewport::setWireframe(bool enabled) {
    if (!state_->viewport) return;
    state_->viewport->SetWireframe(enabled);
    update();
}
bool RecaverModelViewport::wireframe() const { return state_->viewport && state_->viewport->Wireframe(); }

void RecaverModelViewport::setShowGrid(bool show) {
    if (!state_->viewport) return;
    state_->viewport->SetShowGrid(show);
    update();
}
bool RecaverModelViewport::showGrid() const { return state_->viewport && state_->viewport->ShowGrid(); }

void RecaverModelViewport::setShowSkeleton(bool show) {
    if (!state_->viewport) return;
    state_->viewport->SetShowSkeleton(show);
    update();
}
bool RecaverModelViewport::showSkeleton() const { return state_->viewport && state_->viewport->ShowSkeleton(); }

void RecaverModelViewport::setShowBounds(bool show) {
    if (!state_->viewport) return;
    state_->viewport->SetShowBounds(show);
    update();
}
bool RecaverModelViewport::showBounds() const { return state_->viewport && state_->viewport->ShowBounds(); }

void RecaverModelViewport::setShowViewCube(bool show) {
    if (!state_->viewport) return;
    state_->viewport->SetShowViewCube(show);
    update();
}
bool RecaverModelViewport::showViewCube() const { return state_->viewport && state_->viewport->ShowViewCube(); }

void RecaverModelViewport::setMeshLodPreview(bool enabled) {
    state_->meshLodPreview = enabled;
    state_->viewport->SetMeshLodPreview(enabled);
    update();
}

void RecaverModelViewport::setGameLighting(bool enabled) {
    if (!state_->viewport) return;
    state_->viewport->SetGameLighting(enabled);
    update();
}
bool RecaverModelViewport::gameLighting() const { return state_->viewport && state_->viewport->GameLighting(); }

void RecaverModelViewport::paintGL() {
    if (state_->loading || !state_->viewport || !state_->viewport->Context() || (!hasModel() && !hasTexture())) {
        QPainter painter(this);
        painter.fillRect(rect(), state_->canvasColor);
        painter.setPen(state_->textColor);
        painter.drawText(rect().adjusted(16, 0, -16, 0), Qt::AlignCenter | Qt::TextWordWrap,
                         state_->loading ? tr("Loading model…")
                                         : (state_->error.isEmpty() ? tr("Select a 3D model or texture to preview.")
                                                                    : state_->error));
        return;
    }
    const float seconds = state_->elapsed.restart() / 1000.0f;
    const qreal ratio = devicePixelRatioF();
    state_->viewport->Render(defaultFramebufferObject(),
                             qRound(width() * ratio), qRound(height() * ratio),
                             width(), height(), seconds);
    if (state_->viewport->HasPendingMeshLoads()) {
        QPainter painter(this);
        painter.setPen(state_->textColor);
        painter.drawText(rect().adjusted(12, 12, -12, -12), Qt::AlignTop | Qt::AlignLeft,
                         tr("Streaming visible geometry…"));
    }
}

void RecaverModelViewport::showEvent(QShowEvent* event) {
    QOpenGLWidget::showEvent(event);
    state_->elapsed.start();
    state_->timer.start();
}

void RecaverModelViewport::hideEvent(QHideEvent* event) {
    state_->timer.stop();
    state_->movementKeys.clear();
    state_->sketchDragging = false;
    if (state_->viewport) state_->viewport->FocusLost();
    QOpenGLWidget::hideEvent(event);
}

void RecaverModelViewport::focusOutEvent(QFocusEvent* event) {
    state_->movementKeys.clear();
    state_->sketchDragging = false;
    if (state_->viewport) state_->viewport->FocusLost();
    QOpenGLWidget::focusOutEvent(event);
}

void RecaverModelViewport::leaveEvent(QEvent* event) {
    if (state_->viewport) state_->viewport->PointerLeft();
    update();
    QOpenGLWidget::leaveEvent(event);
}

void RecaverModelViewport::mouseMoveEvent(QMouseEvent* event) {
    if (state_->sketchDragging) {
        state_->viewport->UpdateSketchDrag(event->position().x(), event->position().y(),
            width(), height(), event->modifiers().testFlag(Qt::ShiftModifier));
        update();
        event->accept();
        return;
    }
    if (state_->viewport)
        state_->viewport->PointerMoved(static_cast<float>(event->position().x()),
                                       static_cast<float>(event->position().y()));
    update();
    event->accept();
}

void RecaverModelViewport::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && !state_->sketchBytes.isEmpty() &&
        context() && context()->isValid() && state_->viewport->Context()) {
        setFocus(Qt::MouseFocusReason);
        const auto point = event->position();
        const bool overlap = event->modifiers().testFlag(Qt::AltModifier);
        if (!overlap && state_->viewport->BeginSketchDrag(point.x(), point.y(), width(), height())) {
            state_->sketchDragging = true;
        } else {
            int part = -1, element = -1;
            const auto mode = state_->sketchMode;
            if (!overlap && mode == SketchElement::Face &&
                state_->viewport->PickWorldMeshFace(point.x(), point.y(), width(), height(), part, element)) {
                emit worldMeshFacePicked(part, element);
            } else if (!overlap && mode == SketchElement::Vertex &&
                       state_->viewport->PickWorldMeshVertex(point.x(), point.y(), width(), height(), part, element)) {
                emit worldMeshVertexPicked(part, element);
            } else {
                makeCurrent();
                const auto dpi = devicePixelRatioF();
                const auto hits = state_->viewport->PickSketch(defaultFramebufferObject(),
                    qRound(width() * dpi), qRound(height() * dpi), width(), height(),
                    point.x(), point.y(), overlap);
                doneCurrent();
                if (overlap && !hits.empty()) {
                    emit sketchOverlapRequested(QList<int>(hits.begin(), hits.end()), event->globalPosition().toPoint());
                } else if (!hits.empty() && mode == SketchElement::Object) {
                    emit sketchObjectPicked(hits.front());
                } else {
                    emit sketchObjectPicked(-1);
                }
            }
        }
        update();
        event->accept();
        return;
    }
    if (const auto button = mouseButton(event->button())) {
        setFocus(Qt::MouseFocusReason);
        if (state_->viewport) {
            state_->viewport->PointerMoved(static_cast<float>(event->position().x()),
                                           static_cast<float>(event->position().y()));
            state_->viewport->PointerButton(*button, true);
        }
        update();
        event->accept();
        return;
    }
    QOpenGLWidget::mousePressEvent(event);
}

void RecaverModelViewport::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && state_->sketchDragging) {
        state_->sketchDragging = false;
        Caver::Matrix4 transform;
        if (state_->viewport->EndSketchDrag(&transform)) emit sketchTransformCommitted(transform);
        update();
        event->accept();
        return;
    }
    if (const auto button = mouseButton(event->button())) {
        if (state_->viewport) {
            state_->viewport->PointerMoved(static_cast<float>(event->position().x()),
                                           static_cast<float>(event->position().y()));
            state_->viewport->PointerButton(*button, false);
        }
        update();
        event->accept();
        return;
    }
    QOpenGLWidget::mouseReleaseEvent(event);
}

void RecaverModelViewport::wheelEvent(QWheelEvent* event) {
    const float steps = event->angleDelta().y() / 120.0f;
    if (state_->viewport) state_->viewport->Wheel(steps);
    update();
    event->accept();
}

void RecaverModelViewport::keyPressEvent(QKeyEvent* event) {
    if (event->isAutoRepeat()) return;
    if (!state_->sketchBytes.isEmpty()) {
        if (event->key() == Qt::Key_Escape && state_->sketchDragging) {
            state_->sketchDragging = false;
            state_->viewport->EndSketchDrag(nullptr);
            update();
            return;
        }
        if (event->key() == Qt::Key_F) {
            frameSketchSelection();
            return;
        }
        if (event->modifiers() == Qt::NoModifier &&
            (event->key() == Qt::Key_1 || event->key() == Qt::Key_2 || event->key() == Qt::Key_3)) {
            emit sketchToolRequested(event->key() - Qt::Key_1);
            return;
        }
    }
    if (const auto key = cameraKey(event->key())) {
        if (*key != ViewportKey::Frame) state_->movementKeys.insert(event->key());
        if (state_->viewport) state_->viewport->Key(*key, true);
        update();
        event->accept();
        return;
    }
    QOpenGLWidget::keyPressEvent(event);
}

void RecaverModelViewport::keyReleaseEvent(QKeyEvent* event) {
    if (event->isAutoRepeat()) return;
    if (const auto key = cameraKey(event->key())) {
        state_->movementKeys.remove(event->key());
        if (state_->viewport) state_->viewport->Key(*key, false);
        event->accept();
        return;
    }
    QOpenGLWidget::keyReleaseEvent(event);
}
