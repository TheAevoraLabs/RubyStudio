#include "world_mesh_viewport_tool.h"

#include "caver/component/WorldMeshComponent.h"
#include "caver/editor/EditorSession.h"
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

void WorldMeshViewportTool::onSceneOpened(Caver::Editor::EditorSession* session) {
    m_hasSelectedVertex = false;
    m_draggingGizmo = false;
    m_draggingBrush = false;
    m_draggingSpline = false;
    m_hasHoverHit = false;
    m_yaw = 0.0f;
    m_pitch = 0.0f;
    m_lookX = m_lookY = m_panX = m_panY = m_wheel = 0.0f;
    if (session && session->GetScene() && session->GetScene()->m_camera) {
        *m_camera = *session->GetScene()->m_camera;
        m_camera->EvaluateViewMatrix();
    }
}

void WorldMeshViewportTool::onViewportResized(int width, int height) {
    if (width > 0 && height > 0) {
        m_camera->m_screenRect = {0, 0, static_cast<float>(width), static_cast<float>(height)};
        m_camera->SetAspectRatio(static_cast<float>(width) / height);
    }
}

void WorldMeshViewportTool::onFrameUpdate(Caver::Editor::EditorSession* /*session*/,
                                          float seconds, int width, int height) {
    if (width <= 0 || height <= 0) return;
    const float step = std::max(0.001f, std::min(seconds, 0.1f));
    m_yaw = std::remainder(m_yaw - m_lookX * 0.005f, 2.0f * kPi);
    m_pitch = std::max(-1.45f, std::min(1.45f, m_pitch - m_lookY * 0.005f));
    const float hy = m_yaw * 0.5f;
    const float hp = m_pitch * 0.5f;
    m_camera->m_rotation = {
        std::cos(hy) * std::sin(hp),
        std::sin(hy) * std::cos(hp),
        -std::sin(hy) * std::sin(hp),
        std::cos(hy) * std::cos(hp)
    };
    m_camera->m_screenRect = {0, 0, static_cast<float>(width), static_cast<float>(height)};
    m_camera->SetAspectRatio(static_cast<float>(width) / height);
    m_camera->EvaluateViewMatrix();

    auto pressed = [this](Caver::Editor::ViewportKey k) {
        return m_keys[static_cast<size_t>(k)] ? 1.0f : 0.0f;
    };
    const float rate = std::max(100.0f, std::abs(m_camera->m_position.z)) * 1.2f;
    const float move = rate * step * (pressed(Caver::Editor::ViewportKey::Fast) ? 3.0f : 1.0f);
    const float panScale = std::max(40.0f, std::abs(m_camera->m_position.z)) / height;
    const float rightAmt = (pressed(Caver::Editor::ViewportKey::Right) - pressed(Caver::Editor::ViewportKey::Left)) * move - m_panX * panScale;
    const float upAmt = (pressed(Caver::Editor::ViewportKey::Up) - pressed(Caver::Editor::ViewportKey::Down)) * move + m_panY * panScale;
    const float fwdAmt = (pressed(Caver::Editor::ViewportKey::Forward) - pressed(Caver::Editor::ViewportKey::Backward)) * move + m_wheel * std::max(20.0f, rate * 0.12f);

    // Move along camera basis (matching Caver::Matrix4 invViewMatrix)
    const auto& inv = m_camera->m_invViewMatrix;
    Caver::Vector3 right{inv.m[0], inv.m[1], inv.m[2]};
    Caver::Vector3 up{inv.m[4], inv.m[5], inv.m[6]};
    Caver::Vector3 back{inv.m[8], inv.m[9], inv.m[10]};
    m_camera->m_position.x += right.x * rightAmt + up.x * upAmt - back.x * fwdAmt;
    m_camera->m_position.y += right.y * rightAmt + up.y * upAmt - back.y * fwdAmt;
    m_camera->m_position.z += right.z * rightAmt + up.z * upAmt - back.z * fwdAmt;
    m_camera->EvaluateViewMatrix();
    m_lookX = m_lookY = m_panX = m_panY = m_wheel = 0.0f;
}

void WorldMeshViewportTool::onPointerMoved(float x, float y) {
    if (m_pointerInside) {
        const float dx = x - m_pointerX;
        const float dy = y - m_pointerY;
        if (m_lookDown) {
            m_lookX += dx;
            m_lookY += dy;
        }
        if (m_panDown) {
            m_panX += dx;
            m_panY += dy;
        }
    }
    m_pointerX = x;
    m_pointerY = y;
    m_pointerInside = true;
}

bool WorldMeshViewportTool::onPointerButton(Caver::Editor::EditorSession* session, int selectedObjectIndex,
                                            Caver::Editor::ViewportButton button, bool down,
                                            int width, int height) {
    if (button == Caver::Editor::ViewportButton::Look) {
        m_lookDown = down;
        return false;
    }
    if (button == Caver::Editor::ViewportButton::Pan) {
        m_panDown = down;
        return false;
    }
    if (button != Caver::Editor::ViewportButton::Select) return false;

    if (!down) {
        bool wasInteracting = isInteracting();
        m_draggingGizmo = false;
        m_draggingBrush = false;
        m_draggingSpline = false;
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

    if (m_mode == WorldMeshToolMode::VertexSelect) {
        if (m_hasSelectedVertex && m_selSubmesh < asset->Submeshes().size()) {
            const auto& sub = asset->Submeshes()[m_selSubmesh];
            if (m_selVertex < sub.vertices.size()) {
                const auto& v = sub.vertices[m_selVertex];
                Caver::Vector3 worldV = transformPoint(worldMat, {v.pos[0], v.pos[1], v.pos[2]});
                int axis = pickGizmoAxis(worldV, m_pointerX, m_pointerY, width, height);
                if (axis >= 0) {
                    m_activeGizmoAxis = axis;
                    m_draggingGizmo = true;
                    m_dragStartVertexLocal = {v.pos[0], v.pos[1], v.pos[2]};
                    Caver::Vector3 ro, rd;
                    if (computeRay(m_pointerX, m_pointerY, width, height, ro, rd)) {
                        Caver::Vector3 planeN = normV({m_camera->m_invViewMatrix.m[8],
                                                       m_camera->m_invViewMatrix.m[9],
                                                       m_camera->m_invViewMatrix.m[10]});
                        rayPlaneIntersect(ro, rd, worldV, planeN, m_dragStartWorld);
                    }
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
        if (bevelSubmeshFace(*asset, subIdx, triIdx, m_brush.bevelInset)) {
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

void WorldMeshViewportTool::onWheel(float steps) {
    m_wheel += steps;
}

void WorldMeshViewportTool::onKey(Caver::Editor::ViewportKey key, bool down) {
    m_keys[static_cast<size_t>(key)] = down;
}

void WorldMeshViewportTool::onFocusLost() {
    m_lookDown = m_panDown = false;
    std::fill(std::begin(m_keys), std::end(m_keys), false);
    m_draggingGizmo = m_draggingBrush = m_draggingSpline = false;
}

void WorldMeshViewportTool::onFrameScene(Caver::Editor::EditorSession* session, int selectedObjectIndex) {
    if (!session || selectedObjectIndex < 0) return;
    Caver::Editor::ObjectTransform xform;
    if (session->GetObjectTransform(session->ObjectAt(static_cast<size_t>(selectedObjectIndex)), &xform)) {
        m_camera->m_position = {xform.position.x, xform.position.y, xform.position.z + 320.0f};
        m_yaw = m_pitch = 0.0f;
        m_camera->m_rotation = {0, 0, 0, 1};
        m_camera->EvaluateViewMatrix();
    }
}

void WorldMeshViewportTool::setMode(WorldMeshToolMode mode) {
    m_mode = mode;
    m_draggingGizmo = m_draggingBrush = m_draggingSpline = false;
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
    const auto& submeshes = asset->Submeshes();
    for (size_t s = 0; s < submeshes.size(); ++s) {
        const auto& verts = submeshes[s].vertices;
        for (size_t v = 0; v < verts.size(); ++v) {
            float dx = verts[v].pos[0] - localHit.x;
            float dy = verts[v].pos[1] - localHit.y;
            float dz = verts[v].pos[2] - localHit.z;
            float d2 = dx * dx + dy * dy + dz * dz;
            if (d2 < r2) {
                float falloff = 1.0f - std::sqrt(d2) / r;
                falloff = falloff * falloff * (3.0f - 2.0f * falloff);
                Caver::Vector3 delta{
                    localNormal.x * strength * falloff,
                    localNormal.y * strength * falloff,
                    localNormal.z * strength * falloff
                };
                if (comp->TranslateVertex(s, v, delta)) {
                    mutated = true;
                }
            }
        }
    }
    if (mutated && m_onMeshMutated) m_onMeshMutated();
}

bool WorldMeshViewportTool::bevelSubmeshFace(Caver::WorldMeshAsset& asset,
                                             size_t submeshIndex, uint32_t triIndex, float inset) {
    if (submeshIndex >= asset.Submeshes().size()) return false;
    auto& sub = asset.Submeshes()[submeshIndex];
    if (static_cast<size_t>(triIndex) * 3 + 2 >= sub.indices.size()) return false;

    uint32_t i0 = sub.indices[triIndex * 3 + 0];
    uint32_t i1 = sub.indices[triIndex * 3 + 1];
    uint32_t i2 = sub.indices[triIndex * 3 + 2];
    if (i0 >= sub.vertices.size() || i1 >= sub.vertices.size() || i2 >= sub.vertices.size()) return false;

    Caver::WorldMeshVertex v0 = sub.vertices[i0];
    Caver::WorldMeshVertex v1 = sub.vertices[i1];
    Caver::WorldMeshVertex v2 = sub.vertices[i2];

    float cx = (v0.pos[0] + v1.pos[0] + v2.pos[0]) / 3.0f;
    float cy = (v0.pos[1] + v1.pos[1] + v2.pos[1]) / 3.0f;
    float cz = (v0.pos[2] + v1.pos[2] + v2.pos[2]) / 3.0f;
    float t = std::clamp(inset, 0.05f, 0.9f);

    auto makeInset = [&](const Caver::WorldMeshVertex& v) {
        Caver::WorldMeshVertex out = v;
        out.pos[0] = v.pos[0] + (cx - v.pos[0]) * t;
        out.pos[1] = v.pos[1] + (cy - v.pos[1]) * t;
        out.pos[2] = v.pos[2] + (cz - v.pos[2]) * t;
        return out;
    };

    uint32_t b0 = static_cast<uint32_t>(sub.vertices.size());
    sub.vertices.push_back(makeInset(v0));
    uint32_t b1 = static_cast<uint32_t>(sub.vertices.size());
    sub.vertices.push_back(makeInset(v1));
    uint32_t b2 = static_cast<uint32_t>(sub.vertices.size());
    sub.vertices.push_back(makeInset(v2));

    // Replace original center face with inset triangle
    sub.indices[triIndex * 3 + 0] = b0;
    sub.indices[triIndex * 3 + 1] = b1;
    sub.indices[triIndex * 3 + 2] = b2;

    // Add 3 bevel skirt quads (6 triangles)
    auto addQuad = [&](uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
        sub.indices.push_back(a); sub.indices.push_back(b); sub.indices.push_back(c);
        sub.indices.push_back(a); sub.indices.push_back(c); sub.indices.push_back(d);
    };
    addQuad(i0, i1, b1, b0);
    addQuad(i1, i2, b2, b1);
    addQuad(i2, i0, b0, b2);
    asset.RecalculateBounds();
    return true;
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
                    if (m_activeGizmoAxis == 0) axisDelta.x = deltaWorld.x;
                    else if (m_activeGizmoAxis == 1) axisDelta.y = deltaWorld.y;
                    else axisDelta.z = deltaWorld.z;
                    Caver::Matrix4 inv = invertMatrix4(worldMat);
                    Caver::Vector3 localDelta = transformDir(inv, axisDelta);
                    Caver::Vector3 newPos{
                        m_dragStartVertexLocal.x + localDelta.x,
                        m_dragStartVertexLocal.y + localDelta.y,
                        m_dragStartVertexLocal.z + localDelta.z
                    };
                    if (comp->SetVertexPosition(m_selSubmesh, m_selVertex, newPos)) {
                        if (m_onMeshMutated) m_onMeshMutated();
                    }
                }
            }
        } else if (m_draggingSpline && m_selectedSplinePt >= 0 &&
                   m_selectedSplinePt < static_cast<int>(m_splinePoints.size())) {
            Caver::Vector3 ro, rd;
            if (computeRay(m_pointerX, m_pointerY, logicalWidth, logicalHeight, ro, rd)) {
                Caver::Vector3 hitWorld;
                if (rayPlaneIntersect(ro, rd, m_splineDragPlanePoint, m_splineDragPlaneNormal, hitWorld)) {
                    Caver::Matrix4 inv = invertMatrix4(worldMat);
                    m_splinePoints[static_cast<size_t>(m_selectedSplinePt)] = transformPoint(inv, hitWorld);
                    if (m_onSplineChanged) m_onSplineChanged(m_splinePoints);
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
