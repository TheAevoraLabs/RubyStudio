#pragma once

#include <android/native_window.h>

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace Caver {
class RenderingContext;
namespace Editor {
class EditorSession;
class EditorViewportTouch;
}
}

namespace rubylight {

enum class BackendKind : int {
    None = 0,
    Vulkan = 1,
    Gles1 = 2,
};

struct LogEntry {
    int level = 0; // 0=INFO, 1=WARN, 2=ERR
    std::uint64_t seq = 0;
    std::string message;
};

// Native Android RubyShell engine host.
// Owns ReCaver's EditorSession, EditorViewportTouch, and a dedicated native render
// thread completely independent of Jetpack Compose recomposition and the Android UI thread.
class RubyShellEngine {
public:
    RubyShellEngine();
    ~RubyShellEngine();

    RubyShellEngine(const RubyShellEngine&) = delete;
    RubyShellEngine& operator=(const RubyShellEngine&) = delete;

    void Start();
    void Shutdown();

    // ----- Surface & Lifecycle -----
    void SetSurface(ANativeWindow* window, int width, int height, float density);
    void ResizeSurface(int width, int height, float density);
    void ClearSurface();
    void SetPaused(bool paused);
    void SetResourcesDirectory(const std::string& dir);

    // ----- Scene Operations (queued on render/engine thread) -----
    void OpenScene(const std::string& path);
    void CreateBlankScene(const std::string& savePath, int sceneType);
    void SaveScene(const std::string& path);
    void CloseScene();

    // ----- Touch & Camera -----
    void TouchBegin(int id, float x, float y);
    void TouchMove(int id, float x, float y);
    void TouchEnd(int id);
    void CancelTouches();
    void SetGizmoMode(int mode); // 0=Translate, 1=Rotate, 2=Scale
    void PanCamera(float x, float y);
    void OrbitCamera(float dYawDeg, float dPitchDeg);
    void DollyCamera(float forward);
    void FrameScene();
    void ResetCamera();
    void SetGameView(bool enabled);

    // ----- Selection & Transform -----
    void SelectObject(int index);
    void Deselect();
    void FocusObject(int index);
    void SetObjectTransform(int index, float x, float y, float z, float rotDeg, float scale);
    void NudgeSelected(float dx, float dy, float dz);
    void SetObjectHidden(int index, bool hidden);

    // ----- Structural Editing (proto + FileRift + reload + undo) -----
    void CreatePrimitive(const std::string& kind, const std::string& name);
    void PlaceTemplate(const std::string& libraryName, const std::string& templateName,
                       const std::string& objectName);
    void PlaceModel(const std::string& modelName, const std::string& objectName);
    void DuplicateObject(int index);
    void DeleteObject(int index);
    void RenameObject(int index, const std::string& newName);
    void AddComponent(int objIndex, const std::string& className);
    void RemoveComponent(int objIndex, int compIndex);
    void SetComponentField(int objIndex, int compIndex, const std::vector<int>& path,
                           bool hasValue, const std::string& value, bool plainText);
    void SetComponentLuaHook(int objIndex, int compIndex, const std::vector<int>& path,
                             const std::string& source, bool clear);
    void SetSceneType(int sceneType);
    void Undo();
    void Redo();

    // ----- Simulation / Playtest -----
    void Play();
    void PauseSimulation();
    void StopSimulation();
    void SetGameControl(int button, bool pressed);
    void EvalLua(const std::string& source);

    // ----- FileRift (synchronous thread-safe helper on cached bytes) -----
    std::string ExportRiftSource();
    bool ImportRiftSource(const std::string& source, std::string& outError);
    bool CheckRiftSource(const std::string& source, std::string& outError);
    std::string ListComponentClassesJson();
    std::string ListSclTemplatesFromFileJson(const std::string& path);

    // ----- Pull Snapshots (revision-gated, never streamed per frame) -----
    std::string GetStateSnapshotJson();
    std::string GetObjectsJson();
    std::string GetComponentsJson(int objIndex);
    std::string GetSceneMetaJson();
    std::string GetLogsJson(std::uint64_t sinceSeq);
    void ClearLogs();
    void RequestFrame();

    // Internal helper for logging from native subsystems
    void Log(int level, const std::string& message);

private:
    void RenderLoop();
    void DrainCommandsLocked(std::deque<std::function<void()>>& batch);
    void ExecuteCommandQueue();
    bool InitGraphicsForWindow(ANativeWindow* window, int width, int height);
    void SuspendGraphics();
    void ShutdownGraphics();
    bool InitGles1Fallback(ANativeWindow* window, int width, int height);
    void ShutdownGles1Fallback();
    void RenderOneFrame(float dt);
    void RefreshCachedSceneState(bool markDirty = false);
    void PushUndoDocument(const std::string& beforeBytes, const std::string& afterBytes, int selectIndex);
    bool ApplyDocumentMutation(const std::string& newBytes, int selectIndex, const char* actionLabel);
    void Enqueue(std::function<void()> fn);
    void EnqueueUrgent(std::function<void()> fn);

    std::thread renderThread_;
    std::mutex mutex_;
    std::condition_variable cv_;
    bool running_ = false;
    bool paused_ = false;
    bool frameRequested_ = true;

    std::deque<std::function<void()>> commands_;

    // Surface state (written by UI thread via SetSurface/ClearSurface, consumed on render thread)
    ANativeWindow* pendingWindow_ = nullptr;
    ANativeWindow* activeWindow_ = nullptr;
    bool windowChanged_ = false;
    int pendingWidth_ = 1;
    int pendingHeight_ = 1;
    int surfaceWidth_ = 1;
    int surfaceHeight_ = 1;
    float density_ = 1.0f;

    // Embedded ReCaver objects (owned exclusively by renderThread_)
    std::unique_ptr<Caver::Editor::EditorSession> session_;
    std::unique_ptr<Caver::Editor::EditorViewportTouch> viewport_;
    BackendKind backend_ = BackendKind::None;
    std::string backendInfo_ = "Uninitialized";
    std::string resourcesDir_;
    std::string currentScenePath_;
    std::string pendingDocument_;
    bool hasPendingDocument_ = false;

    // EGL direct fallback (when Vulkan is unavailable on device)
    void* eglDisplay_ = nullptr;
    void* eglSurface_ = nullptr;
    void* eglContext_ = nullptr;
    Caver::RenderingContext* glesContext_ = nullptr;

    // Document-level undo/redo stack for structural/proto/FileRift edits
    struct DocUndoEntry {
        std::string before;
        std::string after;
        int selectIndex = -1;
    };
    std::vector<DocUndoEntry> docUndo_;
    std::vector<DocUndoEntry> docRedo_;
    static constexpr std::size_t kMaxDocUndo = 48;

    // Thread-safe cached snapshots read by Kotlin UI thread
    mutable std::mutex snapshotMutex_;
    std::string cachedSceneBytes_;
    std::string cachedObjectsJson_ = "[]";
    std::string cachedSceneMetaJson_ = "{}";
    std::string cachedBackendName_ = "Pending";
    std::string cachedScenePath_;
    std::string cachedStatusMessage_;
    int cachedSelection_ = -1;
    int cachedGizmoMode_ = 0;
    bool cachedDirty_ = false;
    bool cachedSimulating_ = false;
    bool cachedPlaying_ = false;
    bool cachedGameView_ = false;
    bool cachedCanUndo_ = false;
    bool cachedCanRedo_ = false;
    float cachedFps_ = 0.0f;
    float cachedFrameMs_ = 0.0f;
    float cachedSelX_ = 0.0f, cachedSelY_ = 0.0f, cachedSelZ_ = 0.0f;
    float cachedSelRot_ = 0.0f, cachedSelScale_ = 1.0f;
    bool cachedSelHidden_ = false;
    std::string cachedSelName_;
    std::string cachedSelTemplate_;
    int cachedObjCount_ = 0;
    int cachedSurfaceW_ = 0, cachedSurfaceH_ = 0;
    std::atomic<std::uint64_t> stateRev_{1};
    std::atomic<std::uint64_t> sceneRev_{1};

    // Ring buffer console log
    mutable std::mutex logMutex_;
    std::deque<LogEntry> logs_;
    std::uint64_t nextLogSeq_ = 1;
    static constexpr std::size_t kMaxLogs = 500;

    // FPS tracking (render thread only)
    int fpsFrames_ = 0;
    double fpsAccumSec_ = 0.0;
};

} // namespace rubylight
