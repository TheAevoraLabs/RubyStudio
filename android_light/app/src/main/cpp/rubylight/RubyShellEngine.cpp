#ifndef BOOST_NO_AUTO_PTR
#define BOOST_NO_AUTO_PTR
#endif

#include "RubyShellEngine.h"
#include "JsonUtil.h"
#include "SceneOperations.h"

#include "caver/core/Matrix4.h"
#include "caver/editor/EditorSession.h"
#include "caver/editor/EditorViewportTouch.h"
#include "caver/gui/GameOverlayView.h"
#include "caver/render/RenderingContext.h"
#ifdef CAVER_VULKAN
#include "caver/render/vulkan/VulkanBackend.h"
#endif
#include "caver/scene/Scene.h"

#include <EGL/egl.h>
#include <GLES/gl.h>
#include <android/log.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>

namespace rubylight {
namespace {

constexpr const char* kLogTag = "RubyLight";

bool readFileBytes(const std::string& path, std::string& out) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) return false;
    const auto sz = in.tellg();
    if (sz <= 0) {
        out.clear();
        return false;
    }
    out.resize(static_cast<std::size_t>(sz));
    in.seekg(0, std::ios::beg);
    return static_cast<bool>(in.read(&out[0], sz));
}

bool writeFileBytes(const std::string& path, const std::string& bytes) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);
}

void logToAndroid(int level, const std::string& msg) {
    const int prio = level == 2 ? ANDROID_LOG_ERROR
                   : level == 1 ? ANDROID_LOG_WARN
                                : ANDROID_LOG_INFO;
    __android_log_print(prio, kLogTag, "%s", msg.c_str());
}

} // namespace

RubyShellEngine::RubyShellEngine() = default;

RubyShellEngine::~RubyShellEngine() {
    Shutdown();
}

void RubyShellEngine::Log(int level, const std::string& message) {
    logToAndroid(level, message);
    std::lock_guard<std::mutex> lock(logMutex_);
    logs_.push_back({level, nextLogSeq_++, message});
    while (logs_.size() > kMaxLogs) logs_.pop_front();
}

void RubyShellEngine::Start() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (running_) return;
    running_ = true;
    Log(0, "RubyShellEngine starting dedicated ReCaver render thread");
    renderThread_ = std::thread(&RubyShellEngine::RenderLoop, this);
}

void RubyShellEngine::Shutdown() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!running_) return;
        running_ = false;
        cv_.notify_all();
    }
    if (renderThread_.joinable()) {
        renderThread_.join();
    }
    std::lock_guard<std::mutex> lock(mutex_);
    if (pendingWindow_) {
        ANativeWindow_release(pendingWindow_);
        pendingWindow_ = nullptr;
    }
    if (activeWindow_) {
        ANativeWindow_release(activeWindow_);
        activeWindow_ = nullptr;
    }
    Log(0, "RubyShellEngine stopped");
}

void RubyShellEngine::Enqueue(std::function<void()> fn) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        commands_.push_back(std::move(fn));
        frameRequested_ = true;
    }
    cv_.notify_all();
}

void RubyShellEngine::EnqueueUrgent(std::function<void()> fn) {
    Enqueue(std::move(fn));
}

void RubyShellEngine::RequestFrame() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        frameRequested_ = true;
    }
    cv_.notify_all();
}

void RubyShellEngine::SetSurface(ANativeWindow* window, int width, int height, float density) {
    if (window) ANativeWindow_acquire(window);
    std::lock_guard<std::mutex> lock(mutex_);
    if (pendingWindow_) ANativeWindow_release(pendingWindow_);
    pendingWindow_ = window;
    pendingWidth_ = std::max(1, width);
    pendingHeight_ = std::max(1, height);
    density_ = (std::isfinite(density) && density > 0.0f) ? density : 1.0f;
    windowChanged_ = true;
    frameRequested_ = true;
    cv_.notify_all();
}

void RubyShellEngine::ResizeSurface(int width, int height, float density) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        pendingWidth_ = std::max(1, width);
        pendingHeight_ = std::max(1, height);
        density_ = (std::isfinite(density) && density > 0.0f) ? density : 1.0f;
        frameRequested_ = true;
    }
    cv_.notify_all();
}

void RubyShellEngine::ClearSurface() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (pendingWindow_) {
        ANativeWindow_release(pendingWindow_);
        pendingWindow_ = nullptr;
    }
    windowChanged_ = true;
    cv_.notify_all();
}

void RubyShellEngine::SetPaused(bool paused) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        paused_ = paused;
        if (!paused) frameRequested_ = true;
    }
    cv_.notify_all();
}

void RubyShellEngine::SetResourcesDirectory(const std::string& dir) {
    Enqueue([this, dir] {
        resourcesDir_ = dir;
        if (session_) {
            session_->SetResourcesDirectory(dir);
            Log(0, "Resources dir set: " + dir);
        }
    });
}

void RubyShellEngine::OpenScene(const std::string& path) {
    Enqueue([this, path] {
        std::string bytes;
        if (!readFileBytes(path, bytes)) {
            Log(2, "Failed to read scene file: " + path);
            std::lock_guard<std::mutex> lock(snapshotMutex_);
            cachedStatusMessage_ = "Failed to read scene: " + path;
            stateRev_++;
            return;
        }
        currentScenePath_ = path;
        docUndo_.clear();
        docRedo_.clear();

        if (!viewport_ || backend_ == BackendKind::None) {
            pendingDocument_ = bytes;
            hasPendingDocument_ = true;
            std::lock_guard<std::mutex> lock(snapshotMutex_);
            cachedSceneBytes_ = bytes;
            cachedObjectsJson_ = SceneOps::ListObjectsJson(bytes);
            cachedSceneMetaJson_ = SceneOps::SceneMetaJson(bytes);
            cachedScenePath_ = path;
            cachedStatusMessage_ = "Scene staged (waiting for viewport)";
            sceneRev_++;
            stateRev_++;
            return;
        }

        const bool ok = viewport_->LoadDocument(bytes.data(), bytes.size(), resourcesDir_, false);
        if (ok) {
            if (auto* scene = session_->GetScene()) scene->SetEditorDrawAll(true);
            viewport_->FrameScene();
            viewport_->ClearDirty();
            Log(0, "Opened scene: " + path + " (" + std::to_string(bytes.size()) + " bytes)");
            RefreshCachedSceneState(false);
            std::lock_guard<std::mutex> lock(snapshotMutex_);
            cachedScenePath_ = path;
            cachedStatusMessage_ = "Opened scene";
            stateRev_++;
        } else {
            Log(2, "ReCaver rejected scene: " + path);
            std::lock_guard<std::mutex> lock(snapshotMutex_);
            cachedStatusMessage_ = "ReCaver failed to open scene";
            stateRev_++;
        }
    });
}

void RubyShellEngine::CreateBlankScene(const std::string& savePath, int sceneType) {
    Enqueue([this, savePath, sceneType] {
        std::string bytes, err;
        if (!SceneOps::CreateBlankScene(sceneType, bytes, &err)) {
            Log(2, "CreateBlankScene failed: " + err);
            return;
        }
        if (!savePath.empty() && !writeFileBytes(savePath, bytes)) {
            Log(2, "Failed to write new scene: " + savePath);
        }
        currentScenePath_ = savePath;
        docUndo_.clear();
        docRedo_.clear();
        if (!viewport_ || backend_ == BackendKind::None) {
            pendingDocument_ = bytes;
            hasPendingDocument_ = true;
            std::lock_guard<std::mutex> lock(snapshotMutex_);
            cachedSceneBytes_ = bytes;
            cachedObjectsJson_ = SceneOps::ListObjectsJson(bytes);
            cachedSceneMetaJson_ = SceneOps::SceneMetaJson(bytes);
            cachedScenePath_ = savePath;
            cachedStatusMessage_ = "Created blank scene";
            sceneRev_++;
            stateRev_++;
            return;
        }
        if (viewport_->LoadDocument(bytes.data(), bytes.size(), resourcesDir_, false)) {
            if (auto* scene = session_->GetScene()) scene->SetEditorDrawAll(true);
            viewport_->FrameScene();
            viewport_->ClearDirty();
            Log(0, "Created & loaded blank scene: " + savePath);
            RefreshCachedSceneState(false);
            std::lock_guard<std::mutex> lock(snapshotMutex_);
            cachedScenePath_ = savePath;
            cachedStatusMessage_ = "Created blank scene";
            stateRev_++;
        }
    });
}

void RubyShellEngine::SaveScene(const std::string& path) {
    Enqueue([this, path] {
        if (!viewport_) return;
        const std::string target = path.empty() ? currentScenePath_ : path;
        if (target.empty()) {
            Log(1, "SaveScene skipped: no scene path set");
            return;
        }
        std::string bytes;
        if (!viewport_->SceneBytes(&bytes) || bytes.empty()) {
            std::lock_guard<std::mutex> lock(snapshotMutex_);
            bytes = cachedSceneBytes_;
        }
        if (bytes.empty()) {
            Log(2, "SaveScene failed: no active scene bytes");
            return;
        }
        if (writeFileBytes(target, bytes)) {
            currentScenePath_ = target;
            viewport_->ClearDirty();
            Log(0, "Saved scene: " + target + " (" + std::to_string(bytes.size()) + " bytes)");
            RefreshCachedSceneState(false);
            std::lock_guard<std::mutex> lock(snapshotMutex_);
            cachedScenePath_ = target;
            cachedStatusMessage_ = "Saved";
            stateRev_++;
        } else {
            Log(2, "Failed to write scene file: " + target);
            std::lock_guard<std::mutex> lock(snapshotMutex_);
            cachedStatusMessage_ = "Save failed";
            stateRev_++;
        }
    });
}

void RubyShellEngine::CloseScene() {
    Enqueue([this] {
        if (session_) {
            if (session_->IsSimulating()) viewport_->Stop();
            session_->CloseScene();
        }
        currentScenePath_.clear();
        pendingDocument_.clear();
        hasPendingDocument_ = false;
        docUndo_.clear();
        docRedo_.clear();
        std::lock_guard<std::mutex> lock(snapshotMutex_);
        cachedSceneBytes_.clear();
        cachedObjectsJson_ = "[]";
        cachedSceneMetaJson_ = "{}";
        cachedScenePath_.clear();
        cachedSelection_ = -1;
        cachedDirty_ = false;
        cachedObjCount_ = 0;
        sceneRev_++;
        stateRev_++;
    });
}

// ----- Touch & Camera -----

void RubyShellEngine::TouchBegin(int id, float x, float y) {
    EnqueueUrgent([this, id, x, y] { if (viewport_) viewport_->TouchBegin(id, x, y); });
}
void RubyShellEngine::TouchMove(int id, float x, float y) {
    EnqueueUrgent([this, id, x, y] { if (viewport_) viewport_->TouchMove(id, x, y); });
}
void RubyShellEngine::TouchEnd(int id) {
    EnqueueUrgent([this, id] { if (viewport_) viewport_->TouchEnd(id); });
}
void RubyShellEngine::CancelTouches() {
    EnqueueUrgent([this] { if (viewport_) viewport_->CancelTouches(); });
}
void RubyShellEngine::SetGizmoMode(int mode) {
    Enqueue([this, mode] {
        if (!viewport_) return;
        const int clamped = std::max(0, std::min(2, mode));
        viewport_->SetGizmoMode(static_cast<Caver::Editor::GizmoMode>(clamped));
        std::lock_guard<std::mutex> lock(snapshotMutex_);
        cachedGizmoMode_ = clamped;
        stateRev_++;
    });
}
void RubyShellEngine::PanCamera(float x, float y) {
    EnqueueUrgent([this, x, y] { if (viewport_) viewport_->PanCamera(x, y); });
}
void RubyShellEngine::OrbitCamera(float dYawDeg, float dPitchDeg) {
    EnqueueUrgent([this, dYawDeg, dPitchDeg] { if (viewport_) viewport_->OrbitCamera(dYawDeg, dPitchDeg); });
}
void RubyShellEngine::DollyCamera(float forward) {
    EnqueueUrgent([this, forward] { if (viewport_) viewport_->DollyCamera(forward); });
}
void RubyShellEngine::FrameScene() {
    Enqueue([this] { if (viewport_) viewport_->FrameScene(); });
}
void RubyShellEngine::ResetCamera() {
    Enqueue([this] { if (viewport_) viewport_->ResetCamera(); });
}
void RubyShellEngine::SetGameView(bool enabled) {
    Enqueue([this, enabled] {
        if (!viewport_) return;
        viewport_->SetGameView(enabled);
        std::lock_guard<std::mutex> lock(snapshotMutex_);
        cachedGameView_ = enabled;
        stateRev_++;
    });
}

// ----- Selection & Transform -----

void RubyShellEngine::SelectObject(int index) {
    Enqueue([this, index] {
        if (!viewport_) return;
        viewport_->SetSelection(index);
        RefreshCachedSceneState(false);
    });
}
void RubyShellEngine::Deselect() {
    Enqueue([this] {
        if (!viewport_) return;
        viewport_->Deselect();
        RefreshCachedSceneState(false);
    });
}
void RubyShellEngine::FocusObject(int index) {
    Enqueue([this, index] {
        if (!viewport_) return;
        viewport_->SetSelection(index);
        viewport_->FocusObject(index);
        RefreshCachedSceneState(false);
    });
}
void RubyShellEngine::SetObjectTransform(int index, float x, float y, float z, float rotDeg, float scale) {
    Enqueue([this, index, x, y, z, rotDeg, scale] {
        if (!viewport_) return;
        Caver::Editor::ObjectTransform tr;
        if (!viewport_->GetObjectTransform(index, &tr)) return;
        viewport_->SetSelection(index);
        viewport_->BeginTransformEdit();
        tr.position.x = x;
        tr.position.y = y;
        tr.position.z = z;
        tr.rotation = rotDeg * 3.14159265359f / 180.0f;
        tr.scale = std::max(0.01f, scale);
        viewport_->SetObjectTransform(index, tr);
        viewport_->EndTransformEdit();
        viewport_->MarkDirty();
        RefreshCachedSceneState(true);
    });
}
void RubyShellEngine::NudgeSelected(float dx, float dy, float dz) {
    Enqueue([this, dx, dy, dz] {
        if (!viewport_) return;
        viewport_->BeginTransformEdit();
        viewport_->NudgeSelected(dx, dy, dz);
        viewport_->EndTransformEdit();
        viewport_->MarkDirty();
        RefreshCachedSceneState(true);
    });
}
void RubyShellEngine::SetObjectHidden(int index, bool hidden) {
    Enqueue([this, index, hidden] {
        if (!viewport_) return;
        viewport_->SetObjectHidden(index, hidden);
        viewport_->MarkDirty();
        RefreshCachedSceneState(true);
    });
}

// ----- Structural Editing -----

void RubyShellEngine::PushUndoDocument(const std::string& beforeBytes, const std::string& afterBytes, int selectIndex) {
    docUndo_.push_back({beforeBytes, afterBytes, selectIndex});
    if (docUndo_.size() > kMaxDocUndo) docUndo_.erase(docUndo_.begin());
    docRedo_.clear();
}

bool RubyShellEngine::ApplyDocumentMutation(const std::string& newBytes, int selectIndex, const char* actionLabel) {
    if (!viewport_) return false;
    std::string beforeBytes;
    if (!viewport_->SceneBytes(&beforeBytes)) {
        std::lock_guard<std::mutex> lock(snapshotMutex_);
        beforeBytes = cachedSceneBytes_;
    }
    if (!viewport_->ReloadSceneBytes(newBytes.data(), newBytes.size())) {
        Log(2, std::string(actionLabel) + ": ReCaver failed to reload updated scene bytes");
        return false;
    }
    if (auto* scene = session_->GetScene()) scene->SetEditorDrawAll(true);
    if (selectIndex >= 0 && static_cast<std::size_t>(selectIndex) < viewport_->ObjectCount()) {
        viewport_->SetSelection(selectIndex);
    }
    viewport_->MarkDirty();
    PushUndoDocument(beforeBytes, newBytes, selectIndex);
    RefreshCachedSceneState(true);
    Log(0, actionLabel);
    return true;
}

void RubyShellEngine::CreatePrimitive(const std::string& kind, const std::string& name) {
    Enqueue([this, kind, name] {
        if (!viewport_) return;
        std::string cur, next, err;
        if (!viewport_->SceneBytes(&cur)) return;
        const auto cam = viewport_->GetCameraState();
        int idx = -1;
        if (!SceneOps::CreatePrimitive(cur, kind, name, cam.pivot.x, cam.pivot.y, cam.pivot.z, next, &idx, &err)) {
            Log(2, "CreatePrimitive failed: " + err);
            return;
        }
        ApplyDocumentMutation(next, idx, ("Created " + kind).c_str());
    });
}

void RubyShellEngine::PlaceTemplate(const std::string& libraryName, const std::string& templateName,
                                    const std::string& objectName) {
    Enqueue([this, libraryName, templateName, objectName] {
        if (!viewport_) return;
        std::string cur, withLib, next, err;
        if (!viewport_->SceneBytes(&cur)) return;
        if (!libraryName.empty()) {
            if (!SceneOps::EnsureImportedLibrary(cur, libraryName, withLib, &err)) {
                Log(1, "Could not add imported library '" + libraryName + "': " + err);
                withLib = cur;
            }
        } else {
            withLib = cur;
        }
        const auto cam = viewport_->GetCameraState();
        int idx = -1;
        if (!SceneOps::PlaceTemplate(withLib, templateName, objectName, cam.pivot.x, cam.pivot.y, cam.pivot.z, next, &idx, &err)) {
            Log(2, "PlaceTemplate failed: " + err);
            return;
        }
        ApplyDocumentMutation(next, idx, ("Placed template " + templateName).c_str());
    });
}

void RubyShellEngine::PlaceModel(const std::string& modelName, const std::string& objectName) {
    Enqueue([this, modelName, objectName] {
        if (!viewport_) return;
        std::string cur, next, err;
        if (!viewport_->SceneBytes(&cur)) return;
        const auto cam = viewport_->GetCameraState();
        int idx = -1;
        if (!SceneOps::PlaceModel(cur, modelName, objectName, cam.pivot.x, cam.pivot.y, cam.pivot.z, next, &idx, &err)) {
            Log(2, "PlaceModel failed: " + err);
            return;
        }
        ApplyDocumentMutation(next, idx, ("Placed model " + modelName).c_str());
    });
}

void RubyShellEngine::DuplicateObject(int index) {
    Enqueue([this, index] {
        if (!viewport_) return;
        std::string cur, next, err;
        if (!viewport_->SceneBytes(&cur)) return;
        int idx = -1;
        if (!SceneOps::DuplicateObject(cur, index, next, &idx, &err)) {
            Log(2, "DuplicateObject failed: " + err);
            return;
        }
        ApplyDocumentMutation(next, idx, "Duplicated object");
    });
}

void RubyShellEngine::DeleteObject(int index) {
    Enqueue([this, index] {
        if (!viewport_) return;
        std::string cur, next, err;
        if (!viewport_->SceneBytes(&cur)) return;
        if (!SceneOps::DeleteObject(cur, index, next, &err)) {
            Log(2, "DeleteObject failed: " + err);
            return;
        }
        ApplyDocumentMutation(next, -1, "Deleted object");
    });
}

void RubyShellEngine::RenameObject(int index, const std::string& newName) {
    Enqueue([this, index, newName] {
        if (!viewport_) return;
        std::string cur, next, err;
        if (!viewport_->SceneBytes(&cur)) return;
        if (!SceneOps::RenameObject(cur, index, newName, next, &err)) {
            Log(2, "RenameObject failed: " + err);
            return;
        }
        ApplyDocumentMutation(next, index, ("Renamed to " + newName).c_str());
    });
}

void RubyShellEngine::AddComponent(int objIndex, const std::string& className) {
    Enqueue([this, objIndex, className] {
        if (!viewport_) return;
        std::string cur, next, err;
        if (!viewport_->SceneBytes(&cur)) return;
        if (!SceneOps::AddComponent(cur, objIndex, className, next, &err)) {
            Log(2, "AddComponent failed: " + err);
            return;
        }
        ApplyDocumentMutation(next, objIndex, ("Added component " + className).c_str());
    });
}

void RubyShellEngine::RemoveComponent(int objIndex, int compIndex) {
    Enqueue([this, objIndex, compIndex] {
        if (!viewport_) return;
        std::string cur, next, err;
        if (!viewport_->SceneBytes(&cur)) return;
        if (!SceneOps::RemoveComponent(cur, objIndex, compIndex, next, &err)) {
            Log(2, "RemoveComponent failed: " + err);
            return;
        }
        ApplyDocumentMutation(next, objIndex, "Removed component");
    });
}

void RubyShellEngine::SetComponentField(int objIndex, int compIndex, const std::vector<int>& path,
                                        bool hasValue, const std::string& value, bool plainText) {
    Enqueue([this, objIndex, compIndex, path, hasValue, value, plainText] {
        if (!viewport_) return;
        std::string cur, next, err;
        if (!viewport_->SceneBytes(&cur)) return;
        const std::string* ptr = hasValue ? &value : nullptr;
        if (!SceneOps::SetComponentField(cur, objIndex, compIndex, path, ptr, plainText, next, &err)) {
            Log(2, "SetComponentField failed: " + err);
            std::lock_guard<std::mutex> lock(snapshotMutex_);
            cachedStatusMessage_ = "Field edit failed: " + err;
            stateRev_++;
            return;
        }
        ApplyDocumentMutation(next, objIndex, "Updated component field");
    });
}

void RubyShellEngine::SetComponentLuaHook(int objIndex, int compIndex, const std::vector<int>& path,
                                          const std::string& source, bool clear) {
    Enqueue([this, objIndex, compIndex, path, source, clear] {
        if (!viewport_) return;
        std::string cur, next, err;
        if (!viewport_->SceneBytes(&cur)) return;
        if (!SceneOps::SetComponentLuaHook(cur, objIndex, compIndex, path, source, clear, next, &err)) {
            Log(2, "Lua hook update failed: " + err);
            std::lock_guard<std::mutex> lock(snapshotMutex_);
            cachedStatusMessage_ = "Lua error: " + err;
            stateRev_++;
            return;
        }
        ApplyDocumentMutation(next, objIndex, clear ? "Cleared Lua hook" : "Updated Lua hook");
    });
}

void RubyShellEngine::SetSceneType(int sceneType) {
    Enqueue([this, sceneType] {
        if (!viewport_) return;
        std::string cur, next, err;
        if (!viewport_->SceneBytes(&cur)) return;
        if (!SceneOps::SetSceneType(cur, sceneType, next, &err)) {
            Log(2, "SetSceneType failed: " + err);
            return;
        }
        ApplyDocumentMutation(next, viewport_->Selection(), "Changed scene type");
    });
}

void RubyShellEngine::Undo() {
    Enqueue([this] {
        if (!viewport_) return;
        if (!docUndo_.empty()) {
            const auto entry = docUndo_.back();
            docUndo_.pop_back();
            if (viewport_->ReloadSceneBytes(entry.before.data(), entry.before.size())) {
                if (auto* scene = session_->GetScene()) scene->SetEditorDrawAll(true);
                if (entry.selectIndex >= 0 && static_cast<std::size_t>(entry.selectIndex) < viewport_->ObjectCount()) {
                    viewport_->SetSelection(entry.selectIndex);
                }
                docRedo_.push_back(entry);
                viewport_->MarkDirty();
                RefreshCachedSceneState(true);
                Log(0, "Undo (document)");
                return;
            }
        }
        if (viewport_->CanUndo()) {
            viewport_->Undo();
            RefreshCachedSceneState(true);
            Log(0, "Undo (transform)");
        }
    });
}

void RubyShellEngine::Redo() {
    Enqueue([this] {
        if (!viewport_) return;
        if (!docRedo_.empty()) {
            const auto entry = docRedo_.back();
            docRedo_.pop_back();
            if (viewport_->ReloadSceneBytes(entry.after.data(), entry.after.size())) {
                if (auto* scene = session_->GetScene()) scene->SetEditorDrawAll(true);
                if (entry.selectIndex >= 0 && static_cast<std::size_t>(entry.selectIndex) < viewport_->ObjectCount()) {
                    viewport_->SetSelection(entry.selectIndex);
                }
                docUndo_.push_back(entry);
                viewport_->MarkDirty();
                RefreshCachedSceneState(true);
                Log(0, "Redo (document)");
                return;
            }
        }
        if (viewport_->CanRedo()) {
            viewport_->Redo();
            RefreshCachedSceneState(true);
            Log(0, "Redo (transform)");
        }
    });
}

// ----- Playtest -----

void RubyShellEngine::Play() {
    Enqueue([this] {
        if (!viewport_) return;
        if (viewport_->Play()) {
            Log(0, "Simulation started");
            RefreshCachedSceneState(false);
        } else {
            Log(1, "Simulation could not start (is a scene loaded?)");
        }
    });
}
void RubyShellEngine::PauseSimulation() {
    Enqueue([this] {
        if (!viewport_) return;
        viewport_->Pause();
        Log(0, "Simulation paused");
        RefreshCachedSceneState(false);
    });
}
void RubyShellEngine::StopSimulation() {
    Enqueue([this] {
        if (!viewport_) return;
        viewport_->Stop();
        Log(0, "Simulation stopped");
        RefreshCachedSceneState(false);
    });
}
void RubyShellEngine::SetGameControl(int button, bool pressed) {
    EnqueueUrgent([this, button, pressed] {
        if (viewport_) viewport_->SetGameControl(button, pressed);
    });
}
void RubyShellEngine::EvalLua(const std::string& source) {
    Enqueue([this, source] {
        if (!session_) return;
        std::string output;
        if (session_->EvaluateSimulationLua(source, output)) {
            Log(0, output.empty() ? "Lua OK" : ("Lua: " + output));
        } else {
            Log(2, output.empty() ? "Lua evaluation failed" : ("Lua ERR: " + output));
        }
    });
}

// ----- FileRift helpers -----

std::string RubyShellEngine::ExportRiftSource() {
    std::string bytes;
    {
        std::lock_guard<std::mutex> lock(snapshotMutex_);
        bytes = cachedSceneBytes_;
    }
    std::string out, err;
    if (!SceneOps::ExportSceneRift(bytes, out, &err)) {
        Log(2, "ExportRiftSource failed: " + err);
        return "";
    }
    return out;
}

bool RubyShellEngine::ImportRiftSource(const std::string& source, std::string& outError) {
    std::string bytes;
    if (!SceneOps::ImportSceneRift(source, bytes, &outError)) {
        return false;
    }
    Enqueue([this, bytes] {
        ApplyDocumentMutation(bytes, -1, "Applied FileRift source edits");
    });
    return true;
}

bool RubyShellEngine::CheckRiftSource(const std::string& source, std::string& outError) {
    return SceneOps::CheckSceneRift(source, &outError);
}

std::string RubyShellEngine::ListComponentClassesJson() {
    return SceneOps::ListComponentClassesJson();
}

std::string RubyShellEngine::ListSclTemplatesFromFileJson(const std::string& path) {
    std::string bytes;
    if (!readFileBytes(path, bytes)) return "[]";
    return SceneOps::ListSclTemplatesJson(bytes);
}

// ----- Graphics Lifecycle -----

bool RubyShellEngine::InitGraphicsForWindow(ANativeWindow* window, int width, int height) {
    if (!window) return false;
    surfaceWidth_ = std::max(1, width);
    surfaceHeight_ = std::max(1, height);

#ifdef CAVER_VULKAN
    // Primary path: ReCaver Vulkan Pro Vanilla directly onto ANativeWindow.
    if (backend_ == BackendKind::Vulkan && viewport_ && viewport_->Context()) {
        auto* ctx = viewport_->Context();
        auto* prev = Caver::RenderingContext::CurrentContext();
        Caver::RenderingContext::SetCurrentContext(ctx);
        if (VulkanBackendSetNativeWindow(ctx, window)) {
            VulkanBackendResize(ctx, static_cast<unsigned int>(surfaceWidth_),
                                static_cast<unsigned int>(surfaceHeight_));
            viewport_->Resize(surfaceWidth_, surfaceHeight_);
            viewport_->SetDevicePixelRatio(density_);
            Caver::RenderingContext::SetCurrentContext(prev);
            Log(0, "Vulkan surface re-attached (" + std::to_string(surfaceWidth_) + "x" + std::to_string(surfaceHeight_) + ")");
            std::lock_guard<std::mutex> lock(snapshotMutex_);
            cachedSurfaceW_ = surfaceWidth_;
            cachedSurfaceH_ = surfaceHeight_;
            stateRev_++;
            return true;
        }
        Caver::RenderingContext::SetCurrentContext(prev);
        Log(1, "Vulkan surface re-attach failed; reinitializing backend");
        ShutdownGraphics();
    }

    if (!session_) {
        session_.reset(new Caver::Editor::EditorSession());
        if (!resourcesDir_.empty()) session_->SetResourcesDirectory(resourcesDir_);
    }
    if (!viewport_) {
        viewport_.reset(new Caver::Editor::EditorViewportTouch(*session_));
    }

    auto* vkCtx = viewport_->InitializeVulkan();
    if (vkCtx) {
        auto* prev = Caver::RenderingContext::CurrentContext();
        Caver::RenderingContext::SetCurrentContext(vkCtx);
        if (VulkanBackendInit(vkCtx, window)) {
            VulkanBackendLogDeviceInfo(vkCtx);
            VulkanBackendResize(vkCtx, static_cast<unsigned int>(surfaceWidth_),
                                static_cast<unsigned int>(surfaceHeight_));
            viewport_->Resize(surfaceWidth_, surfaceHeight_);
            viewport_->SetDevicePixelRatio(density_);
            backend_ = BackendKind::Vulkan;
            backendInfo_ = "Vulkan Pro Vanilla";
            Caver::RenderingContext::SetCurrentContext(prev);
            Log(0, "Initialized Vulkan Pro Vanilla (" + std::to_string(surfaceWidth_) + "x" + std::to_string(surfaceHeight_) + ")");
            std::lock_guard<std::mutex> lock(snapshotMutex_);
            cachedBackendName_ = backendInfo_;
            cachedSurfaceW_ = surfaceWidth_;
            cachedSurfaceH_ = surfaceHeight_;
            stateRev_++;
            return true;
        }
        VulkanBackendShutdown(vkCtx);
        Caver::RenderingContext::SetCurrentContext(prev);
        Log(1, "VulkanBackendInit failed on this device — falling back to GLES 1.1");
    }
    // Reset viewport before EGL fallback so no stale Vulkan RenderingContext lingers.
    viewport_.reset(new Caver::Editor::EditorViewportTouch(*session_));
#endif

    return InitGles1Fallback(window, surfaceWidth_, surfaceHeight_);
}

bool RubyShellEngine::InitGles1Fallback(ANativeWindow* window, int width, int height) {
    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY || !eglInitialize(display, nullptr, nullptr)) {
        Log(2, "EGL fallback failed: eglInitialize");
        return false;
    }
    const EGLint attribs[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
        EGL_DEPTH_SIZE, 16,
        EGL_NONE
    };
    EGLConfig cfg = nullptr;
    EGLint numCfg = 0;
    if (!eglChooseConfig(display, attribs, &cfg, 1, &numCfg) || numCfg < 1) {
        Log(2, "EGL fallback failed: no GLES 1.1 config");
        eglTerminate(display);
        return false;
    }
    EGLSurface surface = eglCreateWindowSurface(display, cfg, window, nullptr);
    if (surface == EGL_NO_SURFACE) {
        Log(2, "EGL fallback failed: eglCreateWindowSurface");
        eglTerminate(display);
        return false;
    }
    const EGLint ctxAttribs[] = { EGL_CONTEXT_CLIENT_VERSION, 1, EGL_NONE };
    EGLContext ctx = eglCreateContext(display, cfg, EGL_NO_CONTEXT, ctxAttribs);
    if (ctx == EGL_NO_CONTEXT || !eglMakeCurrent(display, surface, surface, ctx)) {
        Log(2, "EGL fallback failed: eglCreateContext / eglMakeCurrent");
        eglDestroySurface(display, surface);
        eglTerminate(display);
        return false;
    }
    eglDisplay_ = display;
    eglSurface_ = surface;
    eglContext_ = ctx;
    glesContext_ = new Caver::RenderingContext(Caver::RenderingAPIGLES1);
    backend_ = BackendKind::Gles1;
    backendInfo_ = "OpenGL ES 1.1 (Fallback)";
    viewport_->Resize(width, height);
    viewport_->SetDevicePixelRatio(density_);
    Log(0, "Initialized direct EGL GLES 1.1 fallback (" + std::to_string(width) + "x" + std::to_string(height) + ")");
    std::lock_guard<std::mutex> lock(snapshotMutex_);
    cachedBackendName_ = backendInfo_;
    cachedSurfaceW_ = width;
    cachedSurfaceH_ = height;
    stateRev_++;
    return true;
}

void RubyShellEngine::ShutdownGles1Fallback() {
    auto* display = static_cast<EGLDisplay>(eglDisplay_);
    auto* surface = static_cast<EGLSurface>(eglSurface_);
    auto* ctx = static_cast<EGLContext>(eglContext_);
    if (display && display != EGL_NO_DISPLAY) {
        if (ctx && ctx != EGL_NO_CONTEXT && surface && surface != EGL_NO_SURFACE) {
            eglMakeCurrent(display, surface, surface, ctx);
            if (session_ && session_->GetScene()) {
                hasPendingDocument_ = session_->SaveSceneBytes(&pendingDocument_);
                session_->CloseScene();
            }
        }
        delete glesContext_;
        glesContext_ = nullptr;
        eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (ctx && ctx != EGL_NO_CONTEXT) eglDestroyContext(display, ctx);
        if (surface && surface != EGL_NO_SURFACE) eglDestroySurface(display, surface);
        eglTerminate(display);
    }
    eglDisplay_ = nullptr;
    eglSurface_ = nullptr;
    eglContext_ = nullptr;
}

void RubyShellEngine::SuspendGraphics() {
    if (backend_ == BackendKind::Vulkan && viewport_ && viewport_->Context()) {
#ifdef CAVER_VULKAN
        auto* ctx = viewport_->Context();
        auto* prev = Caver::RenderingContext::CurrentContext();
        Caver::RenderingContext::SetCurrentContext(ctx);
        VulkanBackendWaitIdle(ctx);
        VulkanBackendSuspendSurface(ctx);
        Caver::RenderingContext::SetCurrentContext(prev);
        Log(0, "Vulkan surface suspended (scene preserved in memory)");
#endif
    } else if (backend_ == BackendKind::Gles1) {
        ShutdownGles1Fallback();
        backend_ = BackendKind::None;
    }
}

void RubyShellEngine::ShutdownGraphics() {
    if (backend_ == BackendKind::Vulkan) {
        if (viewport_) viewport_->Release();
        backend_ = BackendKind::None;
    } else if (backend_ == BackendKind::Gles1) {
        ShutdownGles1Fallback();
        backend_ = BackendKind::None;
    }
}

void RubyShellEngine::RenderOneFrame(float dt) {
    if (!viewport_ || !session_) return;

    // Load staged scene document once graphics context is live.
    if (hasPendingDocument_ && !pendingDocument_.empty()) {
        const std::string doc = pendingDocument_;
        pendingDocument_.clear();
        hasPendingDocument_ = false;
        if (viewport_->LoadDocument(doc.data(), doc.size(), resourcesDir_, false)) {
            if (auto* scene = session_->GetScene()) scene->SetEditorDrawAll(true);
            viewport_->FrameScene();
            RefreshCachedSceneState(false);
            Log(0, "Restored staged scene into active viewport");
        }
    }

    if (backend_ == BackendKind::Vulkan) {
#ifdef CAVER_VULKAN
        viewport_->RenderVulkan(dt);
#endif
    } else if (backend_ == BackendKind::Gles1 && glesContext_) {
        auto* display = static_cast<EGLDisplay>(eglDisplay_);
        auto* surface = static_cast<EGLSurface>(eglSurface_);
        auto* ctx = static_cast<EGLContext>(eglContext_);
        if (!eglMakeCurrent(display, surface, surface, ctx)) return;
        auto* prev = Caver::RenderingContext::CurrentContext();
        Caver::RenderingContext::SetCurrentContext(glesContext_);
        glViewport(0, 0, surfaceWidth_, surfaceHeight_);
        glClearColor(0.067f, 0.078f, 0.114f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        Caver::Rectangle vp{0.0f, 0.0f, static_cast<float>(surfaceWidth_), static_cast<float>(surfaceHeight_)};
        glesContext_->SetViewport(vp);
        session_->Update(dt);
        session_->Draw(*glesContext_, Caver::Matrix4::identityMatrix);
        Caver::RenderingContext::SetCurrentContext(prev);
        eglSwapBuffers(display, surface);
    }

    // Consume viewport tap feedback for Compose inspector sync.
    Caver::Editor::EditorViewportTouch::Tap tap;
    if (viewport_->TakeTap(&tap)) {
        if (tap.doubleTap && tap.index >= 0) viewport_->FocusObject(tap.index);
        RefreshCachedSceneState(false);
    }
}

void RubyShellEngine::RefreshCachedSceneState(bool markDirty) {
    if (!viewport_ || !session_) return;
    std::string bytes;
    const bool hasBytes = viewport_->SceneBytes(&bytes);
    const int sel = viewport_->Selection();
    Caver::Editor::ObjectTransform tr;
    const bool hasSel = sel >= 0 && viewport_->GetObjectTransform(sel, &tr);
    const std::string selName = hasSel ? viewport_->ObjectName(sel) : "";
    const std::string selTpl = hasSel ? viewport_->ObjectTemplatePath(sel) : "";
    const bool selHidden = hasSel ? viewport_->IsObjectHidden(sel) : false;

    std::lock_guard<std::mutex> lock(snapshotMutex_);
    if (hasBytes && (markDirty || bytes != cachedSceneBytes_)) {
        cachedSceneBytes_ = bytes;
        cachedObjectsJson_ = SceneOps::ListObjectsJson(bytes);
        cachedSceneMetaJson_ = SceneOps::SceneMetaJson(bytes);
        sceneRev_++;
    }
    cachedSelection_ = sel;
    cachedSelName_ = selName;
    cachedSelTemplate_ = selTpl;
    cachedSelHidden_ = selHidden;
    if (hasSel) {
        cachedSelX_ = tr.position.x;
        cachedSelY_ = tr.position.y;
        cachedSelZ_ = tr.position.z;
        cachedSelRot_ = tr.rotation * 180.0f / 3.14159265359f;
        cachedSelScale_ = tr.scale;
    }
    cachedObjCount_ = static_cast<int>(viewport_->ObjectCount());
    cachedGizmoMode_ = static_cast<int>(viewport_->GetGizmoMode());
    cachedDirty_ = viewport_->IsDirty();
    cachedSimulating_ = viewport_->IsSimulating();
    cachedPlaying_ = viewport_->IsPlaying();
    cachedGameView_ = viewport_->IsGameView();
    cachedCanUndo_ = !docUndo_.empty() || viewport_->CanUndo();
    cachedCanRedo_ = !docRedo_.empty() || viewport_->CanRedo();
    stateRev_++;
}

void RubyShellEngine::RenderLoop() {
    using clock = std::chrono::steady_clock;
    auto lastTime = clock::now();

    while (true) {
        ANativeWindow* newWindow = nullptr;
        bool winChanged = false;
        int w = 1, h = 1;
        bool paused = false;
        bool shouldRender = false;
        std::deque<std::function<void()>> batch;

        {
            std::unique_lock<std::mutex> lock(mutex_);
            const bool needContinuous = viewport_ &&
                (viewport_->NeedsContinuousRendering() || viewport_->IsPlaying());
            if (!running_) break;
            if (commands_.empty() && !windowChanged_ && (!frameRequested_ && (paused_ || !activeWindow_ || !needContinuous))) {
                cv_.wait_for(lock, std::chrono::milliseconds(paused_ ? 500 : 250), [&] {
                    return !running_ || !commands_.empty() || windowChanged_ || frameRequested_;
                });
            }
            if (!running_) break;
            batch.swap(commands_);
            winChanged = windowChanged_;
            if (winChanged) {
                newWindow = pendingWindow_;
                if (newWindow) ANativeWindow_acquire(newWindow);
                windowChanged_ = false;
            }
            w = pendingWidth_;
            h = pendingHeight_;
            paused = paused_;
            shouldRender = frameRequested_;
            frameRequested_ = false;
        }

        // Apply surface transition first.
        if (winChanged) {
            if (activeWindow_) {
                SuspendGraphics();
                ANativeWindow_release(activeWindow_);
                activeWindow_ = nullptr;
            }
            if (newWindow) {
                activeWindow_ = newWindow;
                InitGraphicsForWindow(activeWindow_, w, h);
                shouldRender = true;
            }
        } else if (activeWindow_ && (w != surfaceWidth_ || h != surfaceHeight_)) {
            surfaceWidth_ = w;
            surfaceHeight_ = h;
#ifdef CAVER_VULKAN
            if (backend_ == BackendKind::Vulkan && viewport_ && viewport_->Context()) {
                VulkanBackendResize(viewport_->Context(), static_cast<unsigned int>(w), static_cast<unsigned int>(h));
            }
#endif
            if (viewport_) {
                viewport_->Resize(w, h);
                viewport_->SetDevicePixelRatio(density_);
            }
            {
                std::lock_guard<std::mutex> lock(snapshotMutex_);
                cachedSurfaceW_ = w;
                cachedSurfaceH_ = h;
                stateRev_++;
            }
            shouldRender = true;
        }

        // Execute queued UI/editor commands off the UI thread.
        for (auto& cmd : batch) {
            if (cmd) cmd();
        }

        const bool continuous = viewport_ &&
            (viewport_->NeedsContinuousRendering() || viewport_->IsPlaying());
        if (!paused && activeWindow_ && backend_ != BackendKind::None && (shouldRender || continuous)) {
            const auto now = clock::now();
            float dt = std::chrono::duration<float>(now - lastTime).count();
            lastTime = now;
            dt = std::max(1.0f / 240.0f, std::min(0.1f, dt));

            const auto t0 = clock::now();
            RenderOneFrame(dt);
            const float frameMs = std::chrono::duration<float, std::milli>(clock::now() - t0).count();

            fpsFrames_++;
            fpsAccumSec_ += dt;
            if (fpsAccumSec_ >= 0.5) {
                const float fps = static_cast<float>(fpsFrames_ / fpsAccumSec_);
                fpsFrames_ = 0;
                fpsAccumSec_ = 0.0;
                std::lock_guard<std::mutex> lock(snapshotMutex_);
                cachedFps_ = fps;
                cachedFrameMs_ = frameMs;
                stateRev_++;
            }
        } else {
            lastTime = clock::now();
        }
    }

    ShutdownGraphics();
    viewport_.reset();
    session_.reset();
}

// ----- Snapshot Readers (UI thread safe, zero engine lock contention) -----

std::string RubyShellEngine::GetStateSnapshotJson() {
    std::lock_guard<std::mutex> lock(snapshotMutex_);
    return "{\"stateRev\":" + std::to_string(stateRev_.load())
        + ",\"sceneRev\":" + std::to_string(sceneRev_.load())
        + ",\"backend\":" + jsonString(cachedBackendName_)
        + ",\"scenePath\":" + jsonString(cachedScenePath_)
        + ",\"status\":" + jsonString(cachedStatusMessage_)
        + ",\"objectCount\":" + std::to_string(cachedObjCount_)
        + ",\"selection\":" + std::to_string(cachedSelection_)
        + ",\"selName\":" + jsonString(cachedSelName_)
        + ",\"selTemplate\":" + jsonString(cachedSelTemplate_)
        + ",\"selHidden\":" + jsonBool(cachedSelHidden_)
        + ",\"selX\":" + jsonFloat(cachedSelX_)
        + ",\"selY\":" + jsonFloat(cachedSelY_)
        + ",\"selZ\":" + jsonFloat(cachedSelZ_)
        + ",\"selRot\":" + jsonFloat(cachedSelRot_)
        + ",\"selScale\":" + jsonFloat(cachedSelScale_)
        + ",\"gizmoMode\":" + std::to_string(cachedGizmoMode_)
        + ",\"dirty\":" + jsonBool(cachedDirty_)
        + ",\"simulating\":" + jsonBool(cachedSimulating_)
        + ",\"playing\":" + jsonBool(cachedPlaying_)
        + ",\"gameView\":" + jsonBool(cachedGameView_)
        + ",\"canUndo\":" + jsonBool(cachedCanUndo_)
        + ",\"canRedo\":" + jsonBool(cachedCanRedo_)
        + ",\"fps\":" + jsonFloat(cachedFps_)
        + ",\"frameMs\":" + jsonFloat(cachedFrameMs_)
        + ",\"surfaceW\":" + std::to_string(cachedSurfaceW_)
        + ",\"surfaceH\":" + std::to_string(cachedSurfaceH_)
        + "}";
}

std::string RubyShellEngine::GetObjectsJson() {
    std::lock_guard<std::mutex> lock(snapshotMutex_);
    return cachedObjectsJson_;
}

std::string RubyShellEngine::GetComponentsJson(int objIndex) {
    std::string bytes;
    {
        std::lock_guard<std::mutex> lock(snapshotMutex_);
        bytes = cachedSceneBytes_;
    }
    return SceneOps::ListComponentsJson(bytes, objIndex);
}

std::string RubyShellEngine::GetSceneMetaJson() {
    std::lock_guard<std::mutex> lock(snapshotMutex_);
    return cachedSceneMetaJson_;
}

std::string RubyShellEngine::GetLogsJson(std::uint64_t sinceSeq) {
    std::lock_guard<std::mutex> lock(logMutex_);
    std::string out = "[";
    bool first = true;
    for (const auto& e : logs_) {
        if (e.seq <= sinceSeq) continue;
        if (!first) out += ',';
        first = false;
        out += "{\"seq\":" + std::to_string(e.seq)
            + ",\"level\":" + std::to_string(e.level)
            + ",\"msg\":" + jsonString(e.message) + "}";
    }
    out += ']';
    return out;
}

void RubyShellEngine::ClearLogs() {
    std::lock_guard<std::mutex> lock(logMutex_);
    logs_.clear();
}

} // namespace rubylight
