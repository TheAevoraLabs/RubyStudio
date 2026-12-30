package `in`.aevora.rubylight.nativebridge

/**
 * Minimal, explicit JNI contract to Ruby Light's native C++ RubyShell + embedded ReCaver.
 * No raw engine pointers are exposed; Kotlin holds only an opaque session handle (`Long`).
 */
object RubyNativeBridge {
    init {
        System.loadLibrary("openal-soft")
        System.loadLibrary("rubylight")
    }

    external fun nativeCreate(): Long
    external fun nativeDestroy(handle: Long)

    // Surface & lifecycle
    external fun nativeSetSurface(handle: Long, surface: Any?, width: Int, height: Int, density: Float)
    external fun nativeResizeSurface(handle: Long, width: Int, height: Int, density: Float)
    external fun nativeClearSurface(handle: Long)
    external fun nativeSetPaused(handle: Long, paused: Boolean)
    external fun nativeSetResourcesDir(handle: Long, dir: String)

    // Scene I/O
    external fun nativeOpenScene(handle: Long, path: String)
    external fun nativeCreateBlankScene(handle: Long, savePath: String, sceneType: Int)
    external fun nativeSaveScene(handle: Long, path: String)
    external fun nativeCloseScene(handle: Long)

    // Touch & camera
    external fun nativeTouchBegin(handle: Long, id: Int, x: Float, y: Float)
    external fun nativeTouchMove(handle: Long, id: Int, x: Float, y: Float)
    external fun nativeTouchEnd(handle: Long, id: Int)
    external fun nativeCancelTouches(handle: Long)
    external fun nativeSetGizmoMode(handle: Long, mode: Int)
    external fun nativePanCamera(handle: Long, x: Float, y: Float)
    external fun nativeOrbitCamera(handle: Long, yawDeg: Float, pitchDeg: Float)
    external fun nativeDollyCamera(handle: Long, forward: Float)
    external fun nativeFrameScene(handle: Long)
    external fun nativeResetCamera(handle: Long)
    external fun nativeSetGameView(handle: Long, enabled: Boolean)

    // Selection & transform
    external fun nativeSelectObject(handle: Long, index: Int)
    external fun nativeDeselect(handle: Long)
    external fun nativeFocusObject(handle: Long, index: Int)
    external fun nativeSetObjectTransform(handle: Long, index: Int, x: Float, y: Float, z: Float, rotDeg: Float, scale: Float)
    external fun nativeNudgeSelected(handle: Long, dx: Float, dy: Float, dz: Float)
    external fun nativeSetObjectHidden(handle: Long, index: Int, hidden: Boolean)

    // Structural & schema-driven editing
    external fun nativeCreatePrimitive(handle: Long, kind: String, name: String)
    external fun nativePlaceTemplate(handle: Long, libraryName: String, templateName: String, objectName: String)
    external fun nativePlaceModel(handle: Long, modelName: String, objectName: String)
    external fun nativeDuplicateObject(handle: Long, index: Int)
    external fun nativeDeleteObject(handle: Long, index: Int)
    external fun nativeRenameObject(handle: Long, index: Int, newName: String)
    external fun nativeAddComponent(handle: Long, objIndex: Int, className: String)
    external fun nativeRemoveComponent(handle: Long, objIndex: Int, compIndex: Int)
    external fun nativeSetComponentField(
        handle: Long,
        objIndex: Int,
        compIndex: Int,
        path: IntArray,
        hasValue: Boolean,
        value: String,
        plainText: Boolean
    )
    external fun nativeSetComponentLuaHook(
        handle: Long,
        objIndex: Int,
        compIndex: Int,
        path: IntArray,
        source: String,
        clear: Boolean
    )
    external fun nativeSetSceneType(handle: Long, type: Int)
    external fun nativeUndo(handle: Long)
    external fun nativeRedo(handle: Long)

    // Playtest & console Lua
    external fun nativePlay(handle: Long)
    external fun nativePauseSim(handle: Long)
    external fun nativeStopSim(handle: Long)
    external fun nativeSetGameControl(handle: Long, button: Int, pressed: Boolean)
    external fun nativeEvalLua(handle: Long, source: String)

    // FileRift source & SCL introspection
    external fun nativeExportRift(handle: Long): String
    external fun nativeImportRift(handle: Long, source: String): String
    external fun nativeCheckRift(handle: Long, source: String): String
    external fun nativeListComponentClasses(handle: Long): String
    external fun nativeListSclTemplates(handle: Long, path: String): String

    // Revision-gated snapshot pulls
    external fun nativeGetStateJson(handle: Long): String
    external fun nativeGetObjectsJson(handle: Long): String
    external fun nativeGetComponentsJson(handle: Long, objIndex: Int): String
    external fun nativeGetSceneMetaJson(handle: Long): String
    external fun nativeGetLogsJson(handle: Long, sinceSeq: Long): String
    external fun nativeClearLogs(handle: Long)
    external fun nativeRequestFrame(handle: Long)
}
