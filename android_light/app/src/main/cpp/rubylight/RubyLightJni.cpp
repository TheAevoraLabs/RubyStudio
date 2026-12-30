#include "RubyShellEngine.h"

#include <android/native_window_jni.h>
#include <jni.h>

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

std::mutex g_registryMutex;
std::unordered_map<jlong, std::unique_ptr<rubylight::RubyShellEngine>> g_engines;
jlong g_nextHandle = 1;

rubylight::RubyShellEngine* getEngine(jlong handle) {
    std::lock_guard<std::mutex> lock(g_registryMutex);
    auto it = g_engines.find(handle);
    return it == g_engines.end() ? nullptr : it->second.get();
}

std::string toStdString(JNIEnv* env, jstring s) {
    if (!s) return {};
    const char* chars = env->GetStringUTFChars(s, nullptr);
    if (!chars) return {};
    std::string out(chars);
    env->ReleaseStringUTFChars(s, chars);
    return out;
}

std::vector<int> toIntVector(JNIEnv* env, jintArray arr) {
    std::vector<int> out;
    if (!arr) return out;
    const jsize n = env->GetArrayLength(arr);
    if (n <= 0) return out;
    out.resize(static_cast<std::size_t>(n));
    env->GetIntArrayRegion(arr, 0, n, reinterpret_cast<jint*>(out.data()));
    return out;
}

jstring toJString(JNIEnv* env, const std::string& s) {
    return env->NewStringUTF(s.c_str());
}

} // namespace

extern "C" {

JNIEXPORT jlong JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeCreate(JNIEnv*, jobject) {
    auto engine = std::make_unique<rubylight::RubyShellEngine>();
    engine->Start();
    std::lock_guard<std::mutex> lock(g_registryMutex);
    const jlong h = g_nextHandle++;
    g_engines.emplace(h, std::move(engine));
    return h;
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeDestroy(JNIEnv*, jobject, jlong handle) {
    std::unique_ptr<rubylight::RubyShellEngine> victim;
    {
        std::lock_guard<std::mutex> lock(g_registryMutex);
        auto it = g_engines.find(handle);
        if (it == g_engines.end()) return;
        victim = std::move(it->second);
        g_engines.erase(it);
    }
    if (victim) victim->Shutdown();
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeSetSurface(
    JNIEnv* env, jobject, jlong h, jobject surface, jint width, jint height, jfloat density) {
    auto* e = getEngine(h);
    if (!e) return;
    if (!surface) {
        e->ClearSurface();
        return;
    }
    ANativeWindow* win = ANativeWindow_fromSurface(env, surface);
    if (win) {
        e->SetSurface(win, width, height, density);
        ANativeWindow_release(win); // SetSurface retains its own reference
    }
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeResizeSurface(
    JNIEnv*, jobject, jlong h, jint width, jint height, jfloat density) {
    if (auto* e = getEngine(h)) e->ResizeSurface(width, height, density);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeClearSurface(JNIEnv*, jobject, jlong h) {
    if (auto* e = getEngine(h)) e->ClearSurface();
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeSetPaused(JNIEnv*, jobject, jlong h, jboolean paused) {
    if (auto* e = getEngine(h)) e->SetPaused(paused == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeSetResourcesDir(JNIEnv* env, jobject, jlong h, jstring dir) {
    if (auto* e = getEngine(h)) e->SetResourcesDirectory(toStdString(env, dir));
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeOpenScene(JNIEnv* env, jobject, jlong h, jstring path) {
    if (auto* e = getEngine(h)) e->OpenScene(toStdString(env, path));
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeCreateBlankScene(
    JNIEnv* env, jobject, jlong h, jstring savePath, jint sceneType) {
    if (auto* e = getEngine(h)) e->CreateBlankScene(toStdString(env, savePath), sceneType);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeSaveScene(JNIEnv* env, jobject, jlong h, jstring path) {
    if (auto* e = getEngine(h)) e->SaveScene(toStdString(env, path));
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeCloseScene(JNIEnv*, jobject, jlong h) {
    if (auto* e = getEngine(h)) e->CloseScene();
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeTouchBegin(JNIEnv*, jobject, jlong h, jint id, jfloat x, jfloat y) {
    if (auto* e = getEngine(h)) e->TouchBegin(id, x, y);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeTouchMove(JNIEnv*, jobject, jlong h, jint id, jfloat x, jfloat y) {
    if (auto* e = getEngine(h)) e->TouchMove(id, x, y);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeTouchEnd(JNIEnv*, jobject, jlong h, jint id) {
    if (auto* e = getEngine(h)) e->TouchEnd(id);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeCancelTouches(JNIEnv*, jobject, jlong h) {
    if (auto* e = getEngine(h)) e->CancelTouches();
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeSetGizmoMode(JNIEnv*, jobject, jlong h, jint mode) {
    if (auto* e = getEngine(h)) e->SetGizmoMode(mode);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativePanCamera(JNIEnv*, jobject, jlong h, jfloat x, jfloat y) {
    if (auto* e = getEngine(h)) e->PanCamera(x, y);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeOrbitCamera(JNIEnv*, jobject, jlong h, jfloat yaw, jfloat pitch) {
    if (auto* e = getEngine(h)) e->OrbitCamera(yaw, pitch);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeDollyCamera(JNIEnv*, jobject, jlong h, jfloat fwd) {
    if (auto* e = getEngine(h)) e->DollyCamera(fwd);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeFrameScene(JNIEnv*, jobject, jlong h) {
    if (auto* e = getEngine(h)) e->FrameScene();
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeResetCamera(JNIEnv*, jobject, jlong h) {
    if (auto* e = getEngine(h)) e->ResetCamera();
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeSetGameView(JNIEnv*, jobject, jlong h, jboolean enabled) {
    if (auto* e = getEngine(h)) e->SetGameView(enabled == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeSelectObject(JNIEnv*, jobject, jlong h, jint index) {
    if (auto* e = getEngine(h)) e->SelectObject(index);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeDeselect(JNIEnv*, jobject, jlong h) {
    if (auto* e = getEngine(h)) e->Deselect();
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeFocusObject(JNIEnv*, jobject, jlong h, jint index) {
    if (auto* e = getEngine(h)) e->FocusObject(index);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeSetObjectTransform(
    JNIEnv*, jobject, jlong h, jint index, jfloat x, jfloat y, jfloat z, jfloat rotDeg, jfloat scale) {
    if (auto* e = getEngine(h)) e->SetObjectTransform(index, x, y, z, rotDeg, scale);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeNudgeSelected(
    JNIEnv*, jobject, jlong h, jfloat dx, jfloat dy, jfloat dz) {
    if (auto* e = getEngine(h)) e->NudgeSelected(dx, dy, dz);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeSetObjectHidden(
    JNIEnv*, jobject, jlong h, jint index, jboolean hidden) {
    if (auto* e = getEngine(h)) e->SetObjectHidden(index, hidden == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeCreatePrimitive(
    JNIEnv* env, jobject, jlong h, jstring kind, jstring name) {
    if (auto* e = getEngine(h)) e->CreatePrimitive(toStdString(env, kind), toStdString(env, name));
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativePlaceTemplate(
    JNIEnv* env, jobject, jlong h, jstring libName, jstring tplName, jstring objName) {
    if (auto* e = getEngine(h)) e->PlaceTemplate(toStdString(env, libName), toStdString(env, tplName), toStdString(env, objName));
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativePlaceModel(
    JNIEnv* env, jobject, jlong h, jstring modelName, jstring objName) {
    if (auto* e = getEngine(h)) e->PlaceModel(toStdString(env, modelName), toStdString(env, objName));
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeDuplicateObject(JNIEnv*, jobject, jlong h, jint index) {
    if (auto* e = getEngine(h)) e->DuplicateObject(index);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeDeleteObject(JNIEnv*, jobject, jlong h, jint index) {
    if (auto* e = getEngine(h)) e->DeleteObject(index);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeRenameObject(
    JNIEnv* env, jobject, jlong h, jint index, jstring newName) {
    if (auto* e = getEngine(h)) e->RenameObject(index, toStdString(env, newName));
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeAddComponent(
    JNIEnv* env, jobject, jlong h, jint objIndex, jstring className) {
    if (auto* e = getEngine(h)) e->AddComponent(objIndex, toStdString(env, className));
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeRemoveComponent(
    JNIEnv*, jobject, jlong h, jint objIndex, jint compIndex) {
    if (auto* e = getEngine(h)) e->RemoveComponent(objIndex, compIndex);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeSetComponentField(
    JNIEnv* env, jobject, jlong h, jint objIndex, jint compIndex, jintArray path,
    jboolean hasValue, jstring value, jboolean plainText) {
    if (auto* e = getEngine(h)) {
        e->SetComponentField(objIndex, compIndex, toIntVector(env, path),
                             hasValue == JNI_TRUE, toStdString(env, value), plainText == JNI_TRUE);
    }
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeSetComponentLuaHook(
    JNIEnv* env, jobject, jlong h, jint objIndex, jint compIndex, jintArray path,
    jstring source, jboolean clear) {
    if (auto* e = getEngine(h)) {
        e->SetComponentLuaHook(objIndex, compIndex, toIntVector(env, path),
                               toStdString(env, source), clear == JNI_TRUE);
    }
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeSetSceneType(JNIEnv*, jobject, jlong h, jint type) {
    if (auto* e = getEngine(h)) e->SetSceneType(type);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeUndo(JNIEnv*, jobject, jlong h) {
    if (auto* e = getEngine(h)) e->Undo();
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeRedo(JNIEnv*, jobject, jlong h) {
    if (auto* e = getEngine(h)) e->Redo();
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativePlay(JNIEnv*, jobject, jlong h) {
    if (auto* e = getEngine(h)) e->Play();
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativePauseSim(JNIEnv*, jobject, jlong h) {
    if (auto* e = getEngine(h)) e->PauseSimulation();
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeStopSim(JNIEnv*, jobject, jlong h) {
    if (auto* e = getEngine(h)) e->StopSimulation();
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeSetGameControl(
    JNIEnv*, jobject, jlong h, jint button, jboolean pressed) {
    if (auto* e = getEngine(h)) e->SetGameControl(button, pressed == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeEvalLua(JNIEnv* env, jobject, jlong h, jstring source) {
    if (auto* e = getEngine(h)) e->EvalLua(toStdString(env, source));
}

JNIEXPORT jstring JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeExportRift(JNIEnv* env, jobject, jlong h) {
    auto* e = getEngine(h);
    return toJString(env, e ? e->ExportRiftSource() : "");
}

JNIEXPORT jstring JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeImportRift(JNIEnv* env, jobject, jlong h, jstring src) {
    auto* e = getEngine(h);
    if (!e) return toJString(env, "Engine not initialized");
    std::string err;
    if (e->ImportRiftSource(toStdString(env, src), err)) return toJString(env, "");
    return toJString(env, err);
}

JNIEXPORT jstring JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeCheckRift(JNIEnv* env, jobject, jlong h, jstring src) {
    auto* e = getEngine(h);
    if (!e) return toJString(env, "Engine not initialized");
    std::string err;
    if (e->CheckRiftSource(toStdString(env, src), err)) return toJString(env, "");
    return toJString(env, err);
}

JNIEXPORT jstring JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeListComponentClasses(JNIEnv* env, jobject, jlong h) {
    auto* e = getEngine(h);
    return toJString(env, e ? e->ListComponentClassesJson() : "[]");
}

JNIEXPORT jstring JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeListSclTemplates(JNIEnv* env, jobject, jlong h, jstring path) {
    auto* e = getEngine(h);
    return toJString(env, e ? e->ListSclTemplatesFromFileJson(toStdString(env, path)) : "[]");
}

JNIEXPORT jstring JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeGetStateJson(JNIEnv* env, jobject, jlong h) {
    auto* e = getEngine(h);
    return toJString(env, e ? e->GetStateSnapshotJson() : "{}");
}

JNIEXPORT jstring JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeGetObjectsJson(JNIEnv* env, jobject, jlong h) {
    auto* e = getEngine(h);
    return toJString(env, e ? e->GetObjectsJson() : "[]");
}

JNIEXPORT jstring JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeGetComponentsJson(JNIEnv* env, jobject, jlong h, jint objIndex) {
    auto* e = getEngine(h);
    return toJString(env, e ? e->GetComponentsJson(objIndex) : "[]");
}

JNIEXPORT jstring JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeGetSceneMetaJson(JNIEnv* env, jobject, jlong h) {
    auto* e = getEngine(h);
    return toJString(env, e ? e->GetSceneMetaJson() : "{}");
}

JNIEXPORT jstring JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeGetLogsJson(JNIEnv* env, jobject, jlong h, jlong sinceSeq) {
    auto* e = getEngine(h);
    return toJString(env, e ? e->GetLogsJson(static_cast<std::uint64_t>(sinceSeq)) : "[]");
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeClearLogs(JNIEnv*, jobject, jlong h) {
    if (auto* e = getEngine(h)) e->ClearLogs();
}

JNIEXPORT void JNICALL
Java_in_aevora_rubylight_nativebridge_RubyNativeBridge_nativeRequestFrame(JNIEnv*, jobject, jlong h) {
    if (auto* e = getEngine(h)) e->RequestFrame();
}

} // extern "C"
