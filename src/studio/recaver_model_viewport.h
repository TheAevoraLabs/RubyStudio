#pragma once

#include <QOpenGLWidget>
#include <QString>
#include <QStringList>
#include <QVector3D>

#include <memory>

class RecaverModelViewport final : public QOpenGLWidget {
    Q_OBJECT

public:
    explicit RecaverModelViewport(QWidget* parent = nullptr);
    ~RecaverModelViewport() override;

    bool openModel(const QString& modelPath, const QString& resourcesDirectory = {});
    bool openTexture(const QString& imagePath, const QString& resourcesDirectory = {});
    void clear();

    bool hasModel() const;
    bool hasGLB() const;
    bool hasTexture() const;
    QString currentPath() const;
    QString errorString() const;

    int meshCount() const;
    int vertexCount() const;
    int triangleCount() const;
    int boneCount() const;
    QVector3D boundsMin() const;
    QVector3D boundsMax() const;

    QStringList animationClips() const;
    int activeAnimationClip() const;
    void setAnimationClip(int index);
    int frameCount() const;
    float currentFrame() const;
    void setFrame(float frame);
    bool isPlaying() const;
    void setPlaying(bool playing);

    void resetCamera();
    void setWireframe(bool enabled);
    bool wireframe() const;
    void setShowGrid(bool show);
    bool showGrid() const;
    void setShowSkeleton(bool show);
    bool showSkeleton() const;
    void setShowBounds(bool show);
    bool showBounds() const;
    void setShowViewCube(bool show);
    bool showViewCube() const;
    void setGameLighting(bool enabled);
    bool gameLighting() const;

signals:
    void modelLoaded(const QString& name, int meshCount, int vertCount);
    void errorOccurred(const QString& message);

protected:
    void changeEvent(QEvent* event) override;
    void initializeGL() override;
    void paintGL() override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private:
    enum class PendingKind { None, Model, Texture };

    void cleanupGL(bool recreate);
    void applyStudioTheme();
    bool loadPending();

    struct State;
    std::unique_ptr<State> state_;
};
