#pragma once

#include "caver/core/Camera.h"
#include "caver/core/Matrix4.h"
#include "caver/core/Vector3.h"

#include <QOpenGLFunctions_3_3_Core>
#include <QVector3D>
#include <boost/shared_ptr.hpp>
#include <cstdint>
#include <functional>
#include <vector>

namespace Caver {
class SceneObject;
class WorldMeshAsset;
class WorldMeshComponent;
namespace Editor {
class EditorSession;
enum class ViewportButton;
enum class ViewportKey;
} // namespace Editor
} // namespace Caver

namespace ruby {

enum class WorldMeshToolMode {
    None = 0,
    VertexSelect,
    FaceExtrude,
    FaceBevel,
    TerrainBrush,
    SplineHandles
};

struct WorldMeshBrushSettings {
    float radius = 40.0f;
    float strength = 10.0f;
    float extrudeDistance = 15.0f;
    float bevelInset = 0.25f;
    bool brushLower = false;
};

class WorldMeshViewportTool : protected QOpenGLFunctions_3_3_Core {
public:
    WorldMeshViewportTool();
    ~WorldMeshViewportTool();

    void initGL();
    void releaseGL();

    void onSceneOpened(Caver::Editor::EditorSession* session);
    void onViewportResized(int width, int height);
    void onFrameUpdate(Caver::Editor::EditorSession* session, float seconds, int width, int height);

    void onPointerMoved(float x, float y);
    bool onPointerButton(Caver::Editor::EditorSession* session, int selectedObjectIndex,
                         Caver::Editor::ViewportButton button, bool down, int width, int height);
    void onWheel(float steps);
    void onKey(Caver::Editor::ViewportKey key, bool down);
    void onFocusLost();
    void onFrameScene(Caver::Editor::EditorSession* session, int selectedObjectIndex);

    void setMode(WorldMeshToolMode mode);
    WorldMeshToolMode mode() const { return m_mode; }

    void setShowCollisionOverlay(bool show) { m_showCollisionOverlay = show; }
    bool showCollisionOverlay() const { return m_showCollisionOverlay; }

    WorldMeshBrushSettings& brushSettings() { return m_brush; }
    const WorldMeshBrushSettings& brushSettings() const { return m_brush; }

    // Spline control points (in object-local space) for SplineHandles mode
    void setSplineControlPoints(const std::vector<Caver::Vector3>& pts);
    const std::vector<Caver::Vector3>& splineControlPoints() const { return m_splinePoints; }

    void setOnMeshMutated(std::function<void()> cb) { m_onMeshMutated = std::move(cb); }
    void setOnSplineChanged(std::function<void(const std::vector<Caver::Vector3>&)> cb) {
        m_onSplineChanged = std::move(cb);
    }

    bool isInteracting() const { return m_draggingGizmo || m_draggingBrush || m_draggingSpline; }

    void renderGL(Caver::Editor::EditorSession* session, int selectedObjectIndex,
                  int drawableWidth, int drawableHeight, int logicalWidth, int logicalHeight);

private:
    struct LineVertex {
        float x, y, z;
        float r, g, b, a;
    };

    Caver::WorldMeshComponent* selectedWorldMesh(Caver::Editor::EditorSession* session,
                                                 int selectedObjectIndex,
                                                 Caver::SceneObject** outObj = nullptr) const;
    Caver::Matrix4 objectWorldMatrix(const Caver::SceneObject* obj) const;
    bool computeRay(float sx, float sy, int width, int height,
                    Caver::Vector3& outOrigin, Caver::Vector3& outDir) const;
    bool projectToScreen(const Caver::Vector3& worldPos, int width, int height,
                         float& outSx, float& outSy) const;

    bool raycastWorldMesh(const Caver::WorldMeshAsset& asset, const Caver::Matrix4& worldMat,
                          const Caver::Vector3& rayOrigin, const Caver::Vector3& rayDir,
                          size_t& outSubmesh, uint32_t& outTriIndex, Caver::Vector3& outLocalHit,
                          Caver::Vector3& outLocalNormal, float& outDist) const;

    int pickVertexScreen(const Caver::WorldMeshAsset& asset, const Caver::Matrix4& worldMat,
                         float sx, float sy, int width, int height, size_t& outSubmesh,
                         size_t& outVertex) const;
    int pickGizmoAxis(const Caver::Vector3& worldOrigin, float sx, float sy, int width, int height) const;
    int pickSplineHandle(const Caver::Matrix4& worldMat, float sx, float sy, int width, int height) const;

    void applyBrushAt(Caver::WorldMeshComponent* comp, const Caver::Vector3& localHit,
                      const Caver::Vector3& localNormal, float sign);
    bool bevelSubmeshFace(Caver::WorldMeshAsset& asset, size_t submeshIndex, uint32_t triIndex, float inset);

    void drawLines(const std::vector<LineVertex>& lines, const float mvp[16], float lineWidth = 1.5f);
    void drawPoints(const std::vector<LineVertex>& pts, const float mvp[16], float pointSize = 7.0f);

    bool m_glReady = false;
    GLuint m_program = 0;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLint m_mvpLoc = -1;

    WorldMeshToolMode m_mode = WorldMeshToolMode::None;
    bool m_showCollisionOverlay = false;
    WorldMeshBrushSettings m_brush;

    // Mirrored camera matching Caver::Editor::EditorViewport
    boost::shared_ptr<Caver::Camera> m_camera;
    float m_yaw = 0.0f;
    float m_pitch = 0.0f;
    float m_lookX = 0.0f;
    float m_lookY = 0.0f;
    float m_panX = 0.0f;
    float m_panY = 0.0f;
    float m_wheel = 0.0f;
    float m_pointerX = 0.0f;
    float m_pointerY = 0.0f;
    bool m_pointerInside = false;
    bool m_lookDown = false;
    bool m_panDown = false;
    bool m_keys[8] = {};

    // Vertex selection & gizmo state
    bool m_hasSelectedVertex = false;
    size_t m_selSubmesh = 0;
    size_t m_selVertex = 0;
    int m_activeGizmoAxis = -1; // 0=X, 1=Y, 2=Z
    bool m_draggingGizmo = false;
    Caver::Vector3 m_dragStartWorld;
    Caver::Vector3 m_dragStartVertexLocal;

    // Brush state
    bool m_draggingBrush = false;
    bool m_hasHoverHit = false;
    Caver::Vector3 m_hoverLocalHit;
    Caver::Vector3 m_hoverLocalNormal;
    size_t m_hoverSubmesh = 0;
    uint32_t m_hoverTri = 0;

    // Spline handles state
    std::vector<Caver::Vector3> m_splinePoints;
    int m_selectedSplinePt = -1;
    bool m_draggingSpline = false;
    Caver::Vector3 m_splineDragPlaneNormal;
    Caver::Vector3 m_splineDragPlanePoint;

    std::function<void()> m_onMeshMutated;
    std::function<void(const std::vector<Caver::Vector3>&)> m_onSplineChanged;
};

} // namespace ruby
