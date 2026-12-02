#include "world_mesh_viewport_tool.h"

#include "caver/component/WorldMeshComponent.h"
#include "caver/editor/EditorSession.h"
#include "caver/editor/ModelSketch.h"
#include "caver/editor/EditorViewport.h"
#include "caver/render/WorldMeshAsset.h"
#include "caver/scene/Scene.h"
#include "caver/scene/SceneObject.h"

#include <QMatrix4x4>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace ruby {
namespace {

constexpr float kPi = 3.14159265358979323846f;

const char* kVertSrc = R"GLSL(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aColor;
uniform mat4 uMVP;
out vec4 vColor;
void main() {
    gl_Position = uMVP * vec4(aPos, 1.0);
    vColor = aColor;
}
)GLSL";

const char* kFragSrc = R"GLSL(
#version 330 core
in vec4 vColor;
out vec4 FragColor;
void main() {
    FragColor = vColor;
}
)GLSL";

GLuint compileShader(QOpenGLFunctions_3_3_Core* gl, GLenum type, const char* src) {
    GLuint s = gl->glCreateShader(type);
    gl->glShaderSource(s, 1, &src, nullptr);
    gl->glCompileShader(s);
    return s;
}

Caver::Vector3 transformPoint(const Caver::Matrix4& m, const Caver::Vector3& p) {
    return {
        m.m[0] * p.x + m.m[4] * p.y + m.m[8]  * p.z + m.m[12],
        m.m[1] * p.x + m.m[5] * p.y + m.m[9]  * p.z + m.m[13],
        m.m[2] * p.x + m.m[6] * p.y + m.m[10] * p.z + m.m[14]
    };
}

Caver::Vector3 transformDir(const Caver::Matrix4& m, const Caver::Vector3& d) {
    return {
        m.m[0] * d.x + m.m[4] * d.y + m.m[8]  * d.z,
        m.m[1] * d.x + m.m[5] * d.y + m.m[9]  * d.z,
        m.m[2] * d.x + m.m[6] * d.y + m.m[10] * d.z
    };
}

float dotV(const Caver::Vector3& a, const Caver::Vector3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Caver::Vector3 crossV(const Caver::Vector3& a, const Caver::Vector3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

Caver::Vector3 normV(const Caver::Vector3& v) {
    float l = std::sqrt(dotV(v, v));
    if (l < 1e-6f) return {0.0f, 1.0f, 0.0f};
    return {v.x / l, v.y / l, v.z / l};
}

bool intersectRayTriangle(const Caver::Vector3& orig, const Caver::Vector3& dir,
                          const Caver::Vector3& v0, const Caver::Vector3& v1,
                          const Caver::Vector3& v2, float& outT) {
    const float eps = 1e-6f;
    Caver::Vector3 e1{v1.x - v0.x, v1.y - v0.y, v1.z - v0.z};
    Caver::Vector3 e2{v2.x - v0.x, v2.y - v0.y, v2.z - v0.z};
    Caver::Vector3 pvec = crossV(dir, e2);
    float det = dotV(e1, pvec);
    if (std::abs(det) < eps) return false;
    float invDet = 1.0f / det;
    Caver::Vector3 tvec{orig.x - v0.x, orig.y - v0.y, orig.z - v0.z};
    float u = dotV(tvec, pvec) * invDet;
    if (u < 0.0f || u > 1.0f) return false;
    Caver::Vector3 qvec = crossV(tvec, e1);
    float v = dotV(dir, qvec) * invDet;
    if (v < 0.0f || u + v > 1.0f) return false;
    float t = dotV(e2, qvec) * invDet;
    if (t <= eps) return false;
    outT = t;
    return true;
}

float pointSegmentDist2D(float px, float py, float ax, float ay, float bx, float by) {
    float dx = bx - ax, dy = by - ay;
    float len2 = dx * dx + dy * dy;
    if (len2 < 1e-6f) return std::hypot(px - ax, py - ay);
    float t = std::clamp(((px - ax) * dx + (py - ay) * dy) / len2, 0.0f, 1.0f);
    return std::hypot(px - (ax + t * dx), py - (ay + t * dy));
}

bool rayPlaneIntersect(const Caver::Vector3& ro, const Caver::Vector3& rd,
                       const Caver::Vector3& p0, const Caver::Vector3& n,
                       Caver::Vector3& outHit) {
    float denom = dotV(rd, n);
    if (std::abs(denom) < 1e-5f) return false;
    float t = dotV({p0.x - ro.x, p0.y - ro.y, p0.z - ro.z}, n) / denom;
    if (t < 0.0f) return false;
    outHit = {ro.x + rd.x * t, ro.y + rd.y * t, ro.z + rd.z * t};
    return true;
}

} // namespace

WorldMeshViewportTool::WorldMeshViewportTool() {
    m_camera.reset(new Caver::Camera());
    m_camera->SetPerspectiveProjection(kPi / 3.0f, 1.0f, 1.0f, 200000.0f);
    m_camera->m_rotation = {0, 0, 0, 1};
    m_camera->m_position = Caver::Vector3(0, 0, 400);
    m_camera->EvaluateViewMatrix();
}

WorldMeshViewportTool::~WorldMeshViewportTool() = default;

void WorldMeshViewportTool::initGL() {
    if (m_glReady) return;
    if (!initializeOpenGLFunctions()) return;

    GLuint vs = compileShader(this, GL_VERTEX_SHADER, kVertSrc);
    GLuint fs = compileShader(this, GL_FRAGMENT_SHADER, kFragSrc);
    m_program = glCreateProgram();
    glAttachShader(m_program, vs);
    glAttachShader(m_program, fs);
    glLinkProgram(m_program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    m_mvpLoc = glGetUniformLocation(m_program, "uMVP");

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(LineVertex), reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(LineVertex), reinterpret_cast<void*>(3 * sizeof(float)));
    glBindVertexArray(0);
    m_glReady = true;
}

void WorldMeshViewportTool::releaseGL() {
    if (!m_glReady) return;
    if (m_vbo) glDeleteBuffers(1, &m_vbo);
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
    if (m_program) glDeleteProgram(m_program);
    m_vbo = m_vao = m_program = 0;
    m_glReady = false;
}

void WorldMeshViewportTool::setView(const Caver::Camera& camera, float gridSnap) {
    *m_camera = camera;
    m_gridSnap = std::isfinite(gridSnap) && gridSnap > 0.0f ? gridSnap : 0.0f;
}

void WorldMeshViewportTool::resetSelection() {
    m_meshStrokeChanged = false;
    m_splineStrokeChanged = false;
    m_hasSelectedVertex = false;
    m_draggingGizmo = false;
    m_draggingBrush = false;
    m_draggingSpline = false;
    m_hasHoverHit = false;
}

void WorldMeshViewportTool::onPointerMoved(float x, float y) {
    m_pointerX = x;
    m_pointerY = y;
    m_pointerInside = true;
}

bool WorldMeshViewportTool::onPointerButton(Caver::Editor::EditorSession* session, int selectedObjectIndex,
                                            Caver::Editor::ViewportButton button, bool down,
                                            int width, int height) {
    if (button != Caver::Editor::ViewportButton::Select) return false;

    if (!down) {
        bool wasInteracting = isInteracting();
        m_draggingGizmo = false;
        m_draggingBrush = false;
        m_draggingSpline = false;
        commitGesture();
        return wasInteracting;
    }

    if (m_mode == WorldMeshToolMode::None || !session) return false;

    Caver::SceneObject* obj = nullptr;
    auto* comp = selectedWorldMesh(session, selectedObjectIndex, &obj);
    if (!comp || !obj) return false;
    auto asset = comp->Asset();
    if (!asset) return false;
    const Caver::Matrix4 worldMat = objectWorldMatrix(obj);

    if (m_mode == WorldMeshToolMode::SplineHandles) {
        int idx = pickSplineHandle(worldMat, m_pointerX, m_pointerY, width, height);
        if (idx >= 0) {
            m_selectedSplinePt = idx;
            m_draggingSpline = true;
            Caver::Vector3 worldPt = transformPoint(worldMat, m_splinePoints[static_cast<size_t>(idx)]);
            m_splineDragPlanePoint = worldPt;
            const auto& inv = m_camera->m_invViewMatrix;
            m_splineDragPlaneNormal = normV({inv.m[8], inv.m[9], inv.m[10]});
            return true;
        }
        return false;
    }

    if (!obj || obj->IsInLockedGroup() || comp->IsLinkedTemplate())
        return false;

    if (m_mode == WorldMeshToolMode::VertexSelect) {
        if (m_hasSelectedVertex && m_selSubmesh < asset->Submeshes().size()) {
            const auto& sub = asset->Submeshes()[m_selSubmesh];
            if (m_selVertex < sub.vertices.size()) {
                const auto& v = sub.vertices[m_selVertex];
                Caver::Vector3 worldV = transformPoint(worldMat, {v.pos[0], v.pos[1], v.pos[2]});
                int axis = pickGizmoAxis(worldV, m_pointerX, m_pointerY, width, height);
                if (axis >= 0) {
                    Caver::Vector3 ro, rd;
                    const auto& inv = m_camera->m_invViewMatrix;
                    const auto planeN = normV({inv.m[8], inv.m[9], inv.m[10]});
                    if (!computeRay(m_pointerX, m_pointerY, width, height, ro, rd) ||
                        !rayPlaneIntersect(ro, rd, worldV, planeN, m_dragStartWorld))
                        return false;
                    m_activeGizmoAxis = axis;
                    m_draggingGizmo = true;
                    m_dragStartVertexLocal = {v.pos[0], v.pos[1], v.pos[2]};
                    return true;
                }
            }
        }
        size_t sm = 0, vi = 0;
        if (pickVertexScreen(*asset, worldMat, m_pointerX, m_pointerY, width, height, sm, vi) >= 0) {
            m_hasSelectedVertex = true;
            m_selSubmesh = sm;
            m_selVertex = vi;
            return true;
        }
        return false;
    }

    Caver::Vector3 ro, rd;
    if (!computeRay(m_pointerX, m_pointerY, width, height, ro, rd)) return false;

    size_t subIdx = 0;
    uint32_t triIdx = 0;
    Caver::Vector3 localHit, localNorm;
    float dist = 0.0f;
    if (!raycastWorldMesh(*asset, worldMat, ro, rd, subIdx, triIdx, localHit, localNorm, dist)) {
        return false;
    }

    if (m_mode == WorldMeshToolMode::FaceExtrude) {
        if (comp->ExtrudeSubmeshFace(subIdx, triIdx, m_brush.extrudeDistance)) {
            if (m_onMeshMutated) m_onMeshMutated();
        }
        return true;
    }

    if (m_mode == WorldMeshToolMode::FaceBevel) {
        if (Caver::Editor::InsetWorldMeshFace(*asset, subIdx, triIdx, m_brush.bevelInset)) {
            comp->RebuildCollision();
            if (m_onMeshMutated) m_onMeshMutated();
        }
        return true;
    }

    if (m_mode == WorldMeshToolMode::TerrainBrush) {
        m_draggingBrush = true;
        applyBrushAt(comp, localHit, localNorm, m_brush.brushLower ? -1.0f : 1.0f);
        return true;
    }

    return false;
}

void WorldMeshViewportTool::onFocusLost() {
    m_pointerInside = false;
    m_draggingGizmo = m_draggingBrush = m_draggingSpline = false;
    commitGesture();
}

void WorldMeshViewportTool::setMode(WorldMeshToolMode mode) {
    m_mode = mode;
    m_draggingGizmo = m_draggingBrush = m_draggingSpline = false;
}

void WorldMeshViewportTool::commitGesture() {
    const bool meshChanged = m_meshStrokeChanged;
    const bool splineChanged = m_splineStrokeChanged;
    m_meshStrokeChanged = false;
    m_splineStrokeChanged = false;
    if (meshChanged && m_onMeshMutated) m_onMeshMutated();
    if (splineChanged && m_onSplineChanged) m_onSplineChanged(m_splinePoints);
}

void WorldMeshViewportTool::setSplineControlPoints(const std::vector<Caver::Vector3>& pts) {
    m_splinePoints = pts;
    if (m_selectedSplinePt >= static_cast<int>(m_splinePoints.size())) {
        m_selectedSplinePt = -1;
    }
}

Caver::WorldMeshComponent* WorldMeshViewportTool::selectedWorldMesh(
    Caver::Editor::EditorSession* session, int selectedObjectIndex,
    Caver::SceneObject** outObj) const {
    if (!session || selectedObjectIndex < 0 ||
        static_cast<size_t>(selectedObjectIndex) >= session->ObjectCount()) {
        return nullptr;
    }
    Caver::SceneObject* obj = session->FindObject(session->ObjectAt(static_cast<size_t>(selectedObjectIndex)));
    if (!obj) return nullptr;
    if (outObj) *outObj = obj;
    return static_cast<Caver::WorldMeshComponent*>(
        obj->ComponentWithInterface(Caver::WorldMeshComponent::Interface()));
}

Caver::Matrix4 invertMatrix4(const Caver::Matrix4& m) {
    QMatrix4x4 qm;
    std::memcpy(qm.data(), m.m, 16 * sizeof(float));
    QMatrix4x4 inv = qm.inverted();
    Caver::Matrix4 out;
    std::memcpy(out.m, inv.constData(), 16 * sizeof(float));
    return out;
}

Caver::Matrix4 WorldMeshViewportTool::objectWorldMatrix(const Caver::SceneObject* obj) const {
    if (!obj) return Caver::Matrix4::identityMatrix;
    return obj->WorldMatrix();
}

bool WorldMeshViewportTool::computeRay(float sx, float sy, int width, int height,
                                       Caver::Vector3& outOrigin, Caver::Vector3& outDir) const {
    if (width <= 0 || height <= 0) return false;
    const float ndcX = (2.0f * sx / static_cast<float>(width)) - 1.0f;
    const float ndcY = 1.0f - (2.0f * sy / static_cast<float>(height));
    const Caver::Ray3 ray = m_camera->RayFromScreenPoint({ndcX, ndcY});
    outOrigin = ray.m_origin;
    outDir = normV(ray.m_direction);
    return true;
}

bool WorldMeshViewportTool::projectToScreen(const Caver::Vector3& worldPos, int width, int height,
                                            float& outSx, float& outSy) const {
    const auto& vp = m_camera->m_viewProjMatrix;
    float cx = vp.m[0] * worldPos.x + vp.m[4] * worldPos.y + vp.m[8]  * worldPos.z + vp.m[12];
    float cy = vp.m[1] * worldPos.x + vp.m[5] * worldPos.y + vp.m[9]  * worldPos.z + vp.m[13];
    float cw = vp.m[3] * worldPos.x + vp.m[7] * worldPos.y + vp.m[11] * worldPos.z + vp.m[15];
    if (cw <= 1e-4f) return false;
    float nx = cx / cw;
    float ny = cy / cw;
    outSx = (nx * 0.5f + 0.5f) * static_cast<float>(width);
    outSy = (0.5f - ny * 0.5f) * static_cast<float>(height);
    return true;
}

bool WorldMeshViewportTool::raycastWorldMesh(const Caver::WorldMeshAsset& asset,
                                             const Caver::Matrix4& worldMat,
                                             const Caver::Vector3& rayOrigin,
                                             const Caver::Vector3& rayDir,
                                             size_t& outSubmesh, uint32_t& outTriIndex,
                                             Caver::Vector3& outLocalHit,
                                             Caver::Vector3& outLocalNormal,
                                             float& outDist) const {
    Caver::Matrix4 inv = invertMatrix4(worldMat);
    Caver::Vector3 localOrig = transformPoint(inv, rayOrigin);
    Caver::Vector3 localDir = normV(transformDir(inv, rayDir));

    float bestT = std::numeric_limits<float>::infinity();
    bool hit = false;
    const auto& submeshes = asset.Submeshes();
    for (size_t s = 0; s < submeshes.size(); ++s) {
        const auto& sub = submeshes[s];
        const size_t triCount = sub.indices.size() / 3;
        for (size_t t = 0; t < triCount; ++t) {
            uint32_t i0 = sub.indices[t * 3 + 0];
            uint32_t i1 = sub.indices[t * 3 + 1];
            uint32_t i2 = sub.indices[t * 3 + 2];
            if (i0 >= sub.vertices.size() || i1 >= sub.vertices.size() || i2 >= sub.vertices.size())
                continue;
            const auto& p0 = sub.vertices[i0].pos;
            const auto& p1 = sub.vertices[i1].pos;
            const auto& p2 = sub.vertices[i2].pos;
            Caver::Vector3 v0{p0[0], p0[1], p0[2]};
            Caver::Vector3 v1{p1[0], p1[1], p1[2]};
            Caver::Vector3 v2{p2[0], p2[1], p2[2]};
            float dist = 0.0f;
            if (intersectRayTriangle(localOrig, localDir, v0, v1, v2, dist) && dist < bestT) {
                bestT = dist;
                hit = true;
                outSubmesh = s;
                outTriIndex = static_cast<uint32_t>(t);
                outLocalHit = {
                    localOrig.x + localDir.x * dist,
                    localOrig.y + localDir.y * dist,
                    localOrig.z + localDir.z * dist
                };
                outLocalNormal = normV(crossV(
                    {v1.x - v0.x, v1.y - v0.y, v1.z - v0.z},
                    {v2.x - v0.x, v2.y - v0.y, v2.z - v0.z}));
                outDist = dist;
            }
        }
    }
    return hit;
}

int WorldMeshViewportTool::pickVertexScreen(const Caver::WorldMeshAsset& asset,
                                            const Caver::Matrix4& worldMat,
                                            float sx, float sy, int width, int height,
                                            size_t& outSubmesh, size_t& outVertex) const {
    float bestDist = 14.0f;
    int found = -1;
    const auto& submeshes = asset.Submeshes();
    for (size_t s = 0; s < submeshes.size(); ++s) {
        const auto& verts = submeshes[s].vertices;
        for (size_t v = 0; v < verts.size(); ++v) {
            Caver::Vector3 wp = transformPoint(worldMat, {verts[v].pos[0], verts[v].pos[1], verts[v].pos[2]});
            float vx = 0, vy = 0;
            if (!projectToScreen(wp, width, height, vx, vy)) continue;
            float d = std::hypot(sx - vx, sy - vy);
            if (d < bestDist) {
                bestDist = d;
                outSubmesh = s;
                outVertex = v;
                found = static_cast<int>(v);
            }
        }
    }
    return found;
}

int WorldMeshViewportTool::pickGizmoAxis(const Caver::Vector3& worldOrigin,
                                         float sx, float sy, int width, int height) const {
    float ox = 0, oy = 0;
    if (!projectToScreen(worldOrigin, width, height, ox, oy)) return -1;
    const float len = 35.0f;
    const Caver::Vector3 axes[3] = {
        {worldOrigin.x + len, worldOrigin.y, worldOrigin.z},
        {worldOrigin.x, worldOrigin.y + len, worldOrigin.z},
        {worldOrigin.x, worldOrigin.y, worldOrigin.z + len}
    };
    float best = 12.0f;
    int bestAxis = -1;
    for (int i = 0; i < 3; ++i) {
        float ex = 0, ey = 0;
        if (!projectToScreen(axes[i], width, height, ex, ey)) continue;
        float d = pointSegmentDist2D(sx, sy, ox, oy, ex, ey);
        if (d < best) {
            best = d;
            bestAxis = i;
        }
    }
    return bestAxis;
}

int WorldMeshViewportTool::pickSplineHandle(const Caver::Matrix4& worldMat,
                                            float sx, float sy, int width, int height) const {
    float best = 16.0f;
    int bestIdx = -1;
    for (size_t i = 0; i < m_splinePoints.size(); ++i) {
        Caver::Vector3 wp = transformPoint(worldMat, m_splinePoints[i]);
        float px = 0, py = 0;
        if (!projectToScreen(wp, width, height, px, py)) continue;
        float d = std::hypot(sx - px, sy - py);
        if (d < best) {
            best = d;
            bestIdx = static_cast<int>(i);
        }
    }
    return bestIdx;
}

void WorldMeshViewportTool::applyBrushAt(Caver::WorldMeshComponent* comp,
                                         const Caver::Vector3& localHit,
                                         const Caver::Vector3& localNormal,
                                         float sign) {
    if (!comp || !comp->Asset()) return;
    auto asset = comp->Asset();
    const float r = std::max(1.0f, m_brush.radius);
    const float r2 = r * r;
    const float strength = m_brush.strength * sign * 0.25f;
    bool mutated = false;
    for (auto& submesh : asset->Submeshes()) {
        for (auto& vertex : submesh.vertices) {
            const float dx = vertex.pos[0] - localHit.x;
            const float dy = vertex.pos[1] - localHit.y;
            const float dz = vertex.pos[2] - localHit.z;
            const float d2 = dx * dx + dy * dy + dz * dz;
            if (d2 >= r2) continue;
            const float falloff = 1.0f - std::sqrt(d2) / r;
            const float change = strength * falloff * falloff * (3.0f - 2.0f * falloff);
            if (change == 0.0f) continue;
            vertex.pos[0] += localNormal.x * change;
            vertex.pos[1] += localNormal.y * change;
            vertex.pos[2] += localNormal.z * change;
            mutated = true;
        }
    }
    if (mutated) comp->RebuildCollision();
    m_meshStrokeChanged |= mutated;
}

void WorldMeshViewportTool::drawLines(const std::vector<LineVertex>& lines, const float mvp[16], float lineWidth) {
    if (!m_glReady || lines.empty()) return;
    glUseProgram(m_program);
    glUniformMatrix4fv(m_mvpLoc, 1, GL_FALSE, mvp);
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(lines.size() * sizeof(LineVertex)),
                 lines.data(), GL_DYNAMIC_DRAW);
    glLineWidth(lineWidth);
    glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(lines.size()));
    glBindVertexArray(0);
    glUseProgram(0);
}

void WorldMeshViewportTool::drawPoints(const std::vector<LineVertex>& pts, const float mvp[16], float pointSize) {
    if (!m_glReady || pts.empty()) return;
    glUseProgram(m_program);
    glUniformMatrix4fv(m_mvpLoc, 1, GL_FALSE, mvp);
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(pts.size() * sizeof(LineVertex)),
                 pts.data(), GL_DYNAMIC_DRAW);
    glPointSize(pointSize);
    glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(pts.size()));
    glBindVertexArray(0);
    glUseProgram(0);
}

void WorldMeshViewportTool::renderGL(Caver::Editor::EditorSession* session, int selectedObjectIndex,
                                     int drawableWidth, int drawableHeight,
                                     int logicalWidth, int logicalHeight) {
    if (!m_glReady) initGL();
    if (!m_glReady || !session) return;

    Caver::SceneObject* obj = nullptr;
    auto* comp = selectedWorldMesh(session, selectedObjectIndex, &obj);

    // Handle active dragging in render/frame step using current pointer
    if (comp && obj && comp->Asset()) {
        const Caver::Matrix4 worldMat = objectWorldMatrix(obj);
        if (m_draggingGizmo && m_hasSelectedVertex && m_activeGizmoAxis >= 0) {
            Caver::Vector3 ro, rd;
            if (computeRay(m_pointerX, m_pointerY, logicalWidth, logicalHeight, ro, rd)) {
                Caver::Vector3 planeN = normV({m_camera->m_invViewMatrix.m[8],
                                               m_camera->m_invViewMatrix.m[9],
                                               m_camera->m_invViewMatrix.m[10]});
                Caver::Vector3 hitWorld;
                if (rayPlaneIntersect(ro, rd, m_dragStartWorld, planeN, hitWorld)) {
                    Caver::Vector3 deltaWorld{
                        hitWorld.x - m_dragStartWorld.x,
                        hitWorld.y - m_dragStartWorld.y,
                        hitWorld.z - m_dragStartWorld.z
                    };
                    Caver::Vector3 axisDelta{0, 0, 0};
                    const auto start = transformPoint(worldMat, m_dragStartVertexLocal);
                    const auto delta = [this](float origin, float movement) {
                        if (m_gridSnap == 0.0f || std::abs(movement) <= 0.0001f)
                            return movement;
                        return std::round((origin + movement) / m_gridSnap) * m_gridSnap - origin;
                    };
                    if (m_activeGizmoAxis == 0) axisDelta.x = delta(start.x, deltaWorld.x);
                    else if (m_activeGizmoAxis == 1) axisDelta.y = delta(start.y, deltaWorld.y);
                    else axisDelta.z = delta(start.z, deltaWorld.z);
                    Caver::Matrix4 inv = invertMatrix4(worldMat);
                    Caver::Vector3 localDelta = transformDir(inv, axisDelta);
                    Caver::Vector3 newPos{
                        m_dragStartVertexLocal.x + localDelta.x,
                        m_dragStartVertexLocal.y + localDelta.y,
                        m_dragStartVertexLocal.z + localDelta.z
                    };
                    const auto& submeshes = comp->Asset()->Submeshes();
                    if (m_selSubmesh < submeshes.size() &&
                        m_selVertex < submeshes[m_selSubmesh].vertices.size()) {
                        const auto& current = submeshes[m_selSubmesh].vertices[m_selVertex].pos;
                        if (newPos.x != current[0] || newPos.y != current[1] || newPos.z != current[2])
                            m_meshStrokeChanged |= comp->SetVertexPosition(m_selSubmesh, m_selVertex, newPos);
                    }
                }
            }
        } else if (m_draggingSpline && m_selectedSplinePt >= 0 &&
                   m_selectedSplinePt < static_cast<int>(m_splinePoints.size())) {
            Caver::Vector3 ro, rd;
            if (computeRay(m_pointerX, m_pointerY, logicalWidth, logicalHeight, ro, rd)) {
                Caver::Vector3 hitWorld;
                if (rayPlaneIntersect(ro, rd, m_splineDragPlanePoint, m_splineDragPlaneNormal, hitWorld)) {
                    if (m_gridSnap > 0.0f) {
                        hitWorld.x = std::round(hitWorld.x / m_gridSnap) * m_gridSnap;
                        hitWorld.y = std::round(hitWorld.y / m_gridSnap) * m_gridSnap;
                        hitWorld.z = std::round(hitWorld.z / m_gridSnap) * m_gridSnap;
                    }
                    Caver::Matrix4 inv = invertMatrix4(worldMat);
                    auto& current = m_splinePoints[static_cast<size_t>(m_selectedSplinePt)];
                    const auto position = transformPoint(inv, hitWorld);
                    if (position.x != current.x || position.y != current.y || position.z != current.z) {
                        current = position;
                        m_splineStrokeChanged = true;
                    }
                }
            }
        } else if (m_mode == WorldMeshToolMode::TerrainBrush ||
                   m_mode == WorldMeshToolMode::FaceExtrude ||
                   m_mode == WorldMeshToolMode::FaceBevel) {
            Caver::Vector3 ro, rd;
            m_hasHoverHit = false;
            if (m_pointerInside && computeRay(m_pointerX, m_pointerY, logicalWidth, logicalHeight, ro, rd)) {
                float dist = 0.0f;
                m_hasHoverHit = raycastWorldMesh(*comp->Asset(), worldMat, ro, rd,
                                                 m_hoverSubmesh, m_hoverTri,
                                                 m_hoverLocalHit, m_hoverLocalNormal, dist);
                if (m_hasHoverHit && m_draggingBrush && m_mode == WorldMeshToolMode::TerrainBrush) {
                    applyBrushAt(comp, m_hoverLocalHit, m_hoverLocalNormal,
                                 m_brush.brushLower ? -1.0f : 1.0f);
                }
            }
        }
    }

    if (!m_showCollisionOverlay && m_mode == WorldMeshToolMode::None) return;

    glViewport(0, 0, drawableWidth, drawableHeight);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    const float* mvp = m_camera->m_viewProjMatrix.m;
    std::vector<LineVertex> lines;
    std::vector<LineVertex> pts;

    if (comp && comp->Asset()) {
        const auto asset = comp->Asset();
        const Caver::Matrix4 worldMat = objectWorldMatrix(obj);

        // 1. Collision wireframe overlay
        if (m_showCollisionOverlay) {
            for (const auto& sub : asset->Submeshes()) {
                for (const auto& tri : sub.collisionTriangles) {
                    Caver::Vector3 a = transformPoint(worldMat, tri.v0);
                    Caver::Vector3 b = transformPoint(worldMat, tri.v1);
                    Caver::Vector3 c = transformPoint(worldMat, tri.v2);
                    lines.push_back({a.x, a.y, a.z, 0.15f, 0.95f, 0.55f, 0.85f});
                    lines.push_back({b.x, b.y, b.z, 0.15f, 0.95f, 0.55f, 0.85f});
                    lines.push_back({b.x, b.y, b.z, 0.15f, 0.95f, 0.55f, 0.85f});
                    lines.push_back({c.x, c.y, c.z, 0.15f, 0.95f, 0.55f, 0.85f});
                    lines.push_back({c.x, c.y, c.z, 0.15f, 0.95f, 0.55f, 0.85f});
                    lines.push_back({a.x, a.y, a.z, 0.15f, 0.95f, 0.55f, 0.85f});
                }
            }
        }

        // 2. Vertex selection & 3D XYZ gizmo
        if (m_mode == WorldMeshToolMode::VertexSelect) {
            const auto& subs = asset->Submeshes();
            for (size_t s = 0; s < subs.size(); ++s) {
                for (size_t v = 0; v < subs[s].vertices.size(); ++v) {
                    const auto& vp = subs[s].vertices[v].pos;
                    Caver::Vector3 wp = transformPoint(worldMat, {vp[0], vp[1], vp[2]});
                    bool sel = m_hasSelectedVertex && s == m_selSubmesh && v == m_selVertex;
                    pts.push_back({wp.x, wp.y, wp.z,
                                   sel ? 1.0f : 0.35f,
                                   sel ? 0.85f : 0.70f,
                                   sel ? 0.15f : 1.0f, 1.0f});
                }
            }
            if (m_hasSelectedVertex && m_selSubmesh < subs.size() &&
                m_selVertex < subs[m_selSubmesh].vertices.size()) {
                const auto& vp = subs[m_selSubmesh].vertices[m_selVertex].pos;
                Caver::Vector3 wp = transformPoint(worldMat, {vp[0], vp[1], vp[2]});
                const float gl = 35.0f;
                lines.push_back({wp.x, wp.y, wp.z, 1, 0.2f, 0.2f, 1});
                lines.push_back({wp.x + gl, wp.y, wp.z, 1, 0.2f, 0.2f, 1});
                lines.push_back({wp.x, wp.y, wp.z, 0.2f, 1, 0.2f, 1});
                lines.push_back({wp.x, wp.y + gl, wp.z, 0.2f, 1, 0.2f, 1});
                lines.push_back({wp.x, wp.y, wp.z, 0.25f, 0.55f, 1, 1});
                lines.push_back({wp.x, wp.y, wp.z + gl, 0.25f, 0.55f, 1, 1});
            }
        }

        // 3. Hover face highlight for Extrude / Bevel
        if ((m_mode == WorldMeshToolMode::FaceExtrude || m_mode == WorldMeshToolMode::FaceBevel) &&
            m_hasHoverHit && m_hoverSubmesh < asset->Submeshes().size()) {
            const auto& sub = asset->Submeshes()[m_hoverSubmesh];
            if (static_cast<size_t>(m_hoverTri) * 3 + 2 < sub.indices.size()) {
                uint32_t i0 = sub.indices[m_hoverTri * 3 + 0];
                uint32_t i1 = sub.indices[m_hoverTri * 3 + 1];
                uint32_t i2 = sub.indices[m_hoverTri * 3 + 2];
                Caver::Vector3 a = transformPoint(worldMat, {sub.vertices[i0].pos[0], sub.vertices[i0].pos[1], sub.vertices[i0].pos[2]});
                Caver::Vector3 b = transformPoint(worldMat, {sub.vertices[i1].pos[0], sub.vertices[i1].pos[1], sub.vertices[i1].pos[2]});
                Caver::Vector3 c = transformPoint(worldMat, {sub.vertices[i2].pos[0], sub.vertices[i2].pos[1], sub.vertices[i2].pos[2]});
                lines.push_back({a.x, a.y, a.z, 1.0f, 0.65f, 0.1f, 1.0f});
                lines.push_back({b.x, b.y, b.z, 1.0f, 0.65f, 0.1f, 1.0f});
                lines.push_back({b.x, b.y, b.z, 1.0f, 0.65f, 0.1f, 1.0f});
                lines.push_back({c.x, c.y, c.z, 1.0f, 0.65f, 0.1f, 1.0f});
                lines.push_back({c.x, c.y, c.z, 1.0f, 0.65f, 0.1f, 1.0f});
                lines.push_back({a.x, a.y, a.z, 1.0f, 0.65f, 0.1f, 1.0f});
            }
        }

        // 4. Terrain Brush ring
        if (m_mode == WorldMeshToolMode::TerrainBrush && m_hasHoverHit) {
            Caver::Vector3 n = normV(m_hoverLocalNormal);
            Caver::Vector3 ref = std::abs(n.y) < 0.9f ? Caver::Vector3{0, 1, 0} : Caver::Vector3{1, 0, 0};
            Caver::Vector3 t1 = normV(crossV(n, ref));
            Caver::Vector3 t2 = crossV(n, t1);
            const int segs = 24;
            for (int i = 0; i < segs; ++i) {
                float a0 = (2.0f * kPi * i) / segs;
                float a1 = (2.0f * kPi * (i + 1)) / segs;
                Caver::Vector3 p0{
                    m_hoverLocalHit.x + (t1.x * std::cos(a0) + t2.x * std::sin(a0)) * m_brush.radius,
                    m_hoverLocalHit.y + (t1.y * std::cos(a0) + t2.y * std::sin(a0)) * m_brush.radius,
                    m_hoverLocalHit.z + (t1.z * std::cos(a0) + t2.z * std::sin(a0)) * m_brush.radius
                };
                Caver::Vector3 p1{
                    m_hoverLocalHit.x + (t1.x * std::cos(a1) + t2.x * std::sin(a1)) * m_brush.radius,
                    m_hoverLocalHit.y + (t1.y * std::cos(a1) + t2.y * std::sin(a1)) * m_brush.radius,
                    m_hoverLocalHit.z + (t1.z * std::cos(a1) + t2.z * std::sin(a1)) * m_brush.radius
                };
                Caver::Vector3 w0 = transformPoint(worldMat, p0);
                Caver::Vector3 w1 = transformPoint(worldMat, p1);
                lines.push_back({w0.x, w0.y, w0.z, 1.0f, 0.85f, 0.2f, 0.95f});
                lines.push_back({w1.x, w1.y, w1.z, 1.0f, 0.85f, 0.2f, 0.95f});
            }
        }

        // 5. Spline control-point handles
        if (m_mode == WorldMeshToolMode::SplineHandles && !m_splinePoints.empty()) {
            for (size_t i = 0; i < m_splinePoints.size(); ++i) {
                Caver::Vector3 wp = transformPoint(worldMat, m_splinePoints[i]);
                bool sel = static_cast<int>(i) == m_selectedSplinePt;
                pts.push_back({wp.x, wp.y, wp.z,
                               sel ? 1.0f : 0.95f,
                               sel ? 0.3f : 0.85f,
                               sel ? 0.3f : 0.2f, 1.0f});
                if (i + 1 < m_splinePoints.size()) {
                    Caver::Vector3 wp2 = transformPoint(worldMat, m_splinePoints[i + 1]);
                    lines.push_back({wp.x, wp.y, wp.z, 0.95f, 0.75f, 0.25f, 0.8f});
                    lines.push_back({wp2.x, wp2.y, wp2.z, 0.95f, 0.75f, 0.25f, 0.8f});
                }
            }
        }
    }

    drawLines(lines, mvp, 2.0f);
    drawPoints(pts, mvp, 8.0f);
    glEnable(GL_DEPTH_TEST);
}

} // namespace ruby
