#include "recaver_model_viewport.h"
#include "studio_theme.h"
#include "ruby/theme/ruby_theme.h"

#include "caver/editor/ModelViewport.h"
#include "caver/render/RenderingContext.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QEvent>
#include <QFileInfo>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QOpenGLContext>
#include <QPainter>
#include <QSurfaceFormat>
#include <QTimer>
#include <QWheelEvent>

#include <algorithm>
#include <optional>
#include <utility>

namespace {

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
    std::unique_ptr<Caver::Editor::ModelViewport> viewport =
        std::make_unique<Caver::Editor::ModelViewport>();
    QTimer timer;
    QElapsedTimer elapsed;

    PendingKind pendingKind = PendingKind::None;
    QString pendingPath;
    QString pendingResources;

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
    connect(&state_->timer, &QTimer::timeout, this, qOverload<>(&RecaverModelViewport::update));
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
    loadPending();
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
        applyStudioTheme();
        if (kind != PendingKind::None && !path.isEmpty()) {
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
    if (kind == PendingKind::Model)
        return openModel(path, res);
    if (kind == PendingKind::Texture)
        return openTexture(path, res);
    return false;
}

bool RecaverModelViewport::openModel(const QString& modelPath, const QString& resourcesDirectory) {
    state_->error.clear();
    state_->pendingResources = resourcesDirectory;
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

bool RecaverModelViewport::openTexture(const QString& imagePath, const QString& resourcesDirectory) {
    state_->error.clear();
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
    state_->pendingKind = PendingKind::None;
    state_->pendingPath.clear();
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

void RecaverModelViewport::setGameLighting(bool enabled) {
    if (!state_->viewport) return;
    state_->viewport->SetGameLighting(enabled);
    update();
}
bool RecaverModelViewport::gameLighting() const { return state_->viewport && state_->viewport->GameLighting(); }

void RecaverModelViewport::paintGL() {
    if (!state_->viewport || !state_->viewport->Context() || (!hasModel() && !hasTexture())) {
        QPainter painter(this);
        painter.fillRect(rect(), state_->canvasColor);
        painter.setPen(state_->textColor);
        painter.drawText(rect().adjusted(16, 0, -16, 0), Qt::AlignCenter | Qt::TextWordWrap,
                         state_->error.isEmpty() ? tr("Select a 3D model or texture to preview.") : state_->error);
        return;
    }
    const float seconds = state_->elapsed.restart() / 1000.0f;
    const qreal ratio = devicePixelRatioF();
    state_->viewport->Render(defaultFramebufferObject(),
                             qRound(width() * ratio), qRound(height() * ratio),
                             width(), height(), seconds);
}

void RecaverModelViewport::showEvent(QShowEvent* event) {
    QOpenGLWidget::showEvent(event);
    state_->elapsed.start();
    state_->timer.start();
}

void RecaverModelViewport::hideEvent(QHideEvent* event) {
    state_->timer.stop();
    if (state_->viewport) state_->viewport->FocusLost();
    QOpenGLWidget::hideEvent(event);
}

void RecaverModelViewport::focusOutEvent(QFocusEvent* event) {
    if (state_->viewport) state_->viewport->FocusLost();
    QOpenGLWidget::focusOutEvent(event);
}

void RecaverModelViewport::leaveEvent(QEvent* event) {
    if (state_->viewport) state_->viewport->PointerLeft();
    QOpenGLWidget::leaveEvent(event);
}

void RecaverModelViewport::mouseMoveEvent(QMouseEvent* event) {
    if (state_->viewport)
        state_->viewport->PointerMoved(static_cast<float>(event->position().x()),
                                       static_cast<float>(event->position().y()));
    event->accept();
}

void RecaverModelViewport::mousePressEvent(QMouseEvent* event) {
    if (const auto button = mouseButton(event->button())) {
        setFocus(Qt::MouseFocusReason);
        if (state_->viewport) {
            state_->viewport->PointerMoved(static_cast<float>(event->position().x()),
                                           static_cast<float>(event->position().y()));
            state_->viewport->PointerButton(*button, true);
        }
        event->accept();
        return;
    }
    QOpenGLWidget::mousePressEvent(event);
}

void RecaverModelViewport::mouseReleaseEvent(QMouseEvent* event) {
    if (const auto button = mouseButton(event->button())) {
        if (state_->viewport) {
            state_->viewport->PointerMoved(static_cast<float>(event->position().x()),
                                           static_cast<float>(event->position().y()));
            state_->viewport->PointerButton(*button, false);
        }
        event->accept();
        return;
    }
    QOpenGLWidget::mouseReleaseEvent(event);
}

void RecaverModelViewport::wheelEvent(QWheelEvent* event) {
    const float steps = event->angleDelta().y() / 120.0f;
    if (state_->viewport) state_->viewport->Wheel(steps);
    event->accept();
}

void RecaverModelViewport::keyPressEvent(QKeyEvent* event) {
    if (event->isAutoRepeat()) return;
    if (const auto key = cameraKey(event->key())) {
        if (state_->viewport) state_->viewport->Key(*key, true);
        event->accept();
        return;
    }
    QOpenGLWidget::keyPressEvent(event);
}

void RecaverModelViewport::keyReleaseEvent(QKeyEvent* event) {
    if (event->isAutoRepeat()) return;
    if (const auto key = cameraKey(event->key())) {
        if (state_->viewport) state_->viewport->Key(*key, false);
        event->accept();
        return;
    }
    QOpenGLWidget::keyReleaseEvent(event);
}
