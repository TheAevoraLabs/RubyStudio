package `in`.aevora.rubylight.data

import android.content.Context
import android.graphics.Bitmap
import android.net.Uri
import android.view.Surface
import `in`.aevora.rubylight.model.*
import `in`.aevora.rubylight.nativebridge.RubyNativeBridge
import kotlinx.coroutines.*
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import java.io.File

/**
 * Android-native RubyShell coordinator.
 * Bridges Jetpack Compose UI with the embedded ReCaver engine via opaque handle + revision-gated snapshots.
 * Never performs parsing, asset scanning, or rendering on the Android UI thread.
 */
class RubyShellController(context: Context) {
    val repository = ProjectRepository(context.applicationContext)
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)

    private var nativeHandle: Long = 0L
    private var lastStateRev: Long = -1L
    private var lastSceneRev: Long = -1L
    private var lastSelectionForComponents: Int = -2
    private var lastSceneRevForComponents: Long = -1L
    private var lastLogSeq: Long = 0L
    private var pollJob: Job? = null
    private var autosaveJob: Job? = null
    private var isPaused: Boolean = false

    private val _activeProject = MutableStateFlow<ProjectInfo?>(null)
    val activeProject: StateFlow<ProjectInfo?> = _activeProject.asStateFlow()

    private val _recentProjects = MutableStateFlow<List<ProjectInfo>>(emptyList())
    val recentProjects: StateFlow<List<ProjectInfo>> = _recentProjects.asStateFlow()

    private val _snapshot = MutableStateFlow(EngineSnapshot())
    val snapshot: StateFlow<EngineSnapshot> = _snapshot.asStateFlow()

    private val _objects = MutableStateFlow<List<SceneObjectInfo>>(emptyList())
    val objects: StateFlow<List<SceneObjectInfo>> = _objects.asStateFlow()

    private val _components = MutableStateFlow<List<ComponentInfo>>(emptyList())
    val components: StateFlow<List<ComponentInfo>> = _components.asStateFlow()

    private val _sceneMeta = MutableStateFlow(SceneMetaInfo())
    val sceneMeta: StateFlow<SceneMetaInfo> = _sceneMeta.asStateFlow()

    private val _componentClasses = MutableStateFlow<List<String>>(emptyList())
    val componentClasses: StateFlow<List<String>> = _componentClasses.asStateFlow()

    private val _assets = MutableStateFlow<List<AssetEntry>>(emptyList())
    val assets: StateFlow<List<AssetEntry>> = _assets.asStateFlow()

    private val _logs = MutableStateFlow<List<LogEntry>>(emptyList())
    val logs: StateFlow<List<LogEntry>> = _logs.asStateFlow()

    private val _autosaveEnabled = MutableStateFlow(repository.getAutosaveEnabled())
    val autosaveEnabled: StateFlow<Boolean> = _autosaveEnabled.asStateFlow()

    private val _toastMessage = MutableStateFlow<String?>(null)
    val toastMessage: StateFlow<String?> = _toastMessage.asStateFlow()

    private val _sclTemplates = MutableStateFlow<Pair<String, List<String>>?>(null)
    val sclTemplates: StateFlow<Pair<String, List<String>>?> = _sclTemplates.asStateFlow()

    init {
        _recentProjects.value = repository.loadRecentProjects()
    }

    fun startEngine() {
        if (nativeHandle != 0L) return
        nativeHandle = RubyNativeBridge.nativeCreate()
        scope.launch(Dispatchers.IO) {
            val classes = ModelParsers.parseStringList(RubyNativeBridge.nativeListComponentClasses(nativeHandle))
            _componentClasses.value = classes
        }
        startPolling()
    }

    fun shutdownEngine() {
        pollJob?.cancel()
        autosaveJob?.cancel()
        val h = nativeHandle
        nativeHandle = 0L
        if (h != 0L) {
            RubyNativeBridge.nativeDestroy(h)
        }
        scope.cancel()
    }

    fun onPause() {
        isPaused = true
        if (nativeHandle != 0L) RubyNativeBridge.nativeSetPaused(nativeHandle, true)
    }

    fun onResume() {
        isPaused = false
        if (nativeHandle != 0L) {
            RubyNativeBridge.nativeSetPaused(nativeHandle, false)
            RubyNativeBridge.nativeRequestFrame(nativeHandle)
        }
    }

    private fun startPolling() {
        pollJob?.cancel()
        pollJob = scope.launch {
            while (isActive) {
                val h = nativeHandle
                if (h != 0L && !isPaused) {
                    val stateJson = withContext(Dispatchers.IO) { RubyNativeBridge.nativeGetStateJson(h) }
                    val snap = withContext(Dispatchers.Default) { ModelParsers.parseSnapshot(stateJson) }
                    if (snap.stateRev != lastStateRev) {
                        lastStateRev = snap.stateRev
                        _snapshot.value = snap
                        if (snap.dirty && _autosaveEnabled.value && snap.scenePath.isNotBlank() && !snap.simulating) {
                            scheduleAutosave(snap.scenePath)
                        }
                    }
                    if (snap.sceneRev != lastSceneRev) {
                        lastSceneRev = snap.sceneRev
                        val (objs, meta) = withContext(Dispatchers.IO) {
                            val oJson = RubyNativeBridge.nativeGetObjectsJson(h)
                            val mJson = RubyNativeBridge.nativeGetSceneMetaJson(h)
                            ModelParsers.parseObjects(oJson) to ModelParsers.parseSceneMeta(mJson)
                        }
                        _objects.value = objs
                        _sceneMeta.value = meta
                    }
                    if (snap.selection != lastSelectionForComponents || snap.sceneRev != lastSceneRevForComponents) {
                        lastSelectionForComponents = snap.selection
                        lastSceneRevForComponents = snap.sceneRev
                        _components.value = if (snap.selection >= 0) {
                            withContext(Dispatchers.IO) {
                                ModelParsers.parseComponents(RubyNativeBridge.nativeGetComponentsJson(h, snap.selection))
                            }
                        } else emptyList()
                    }
                    val newLogs = withContext(Dispatchers.IO) {
                        ModelParsers.parseLogs(RubyNativeBridge.nativeGetLogsJson(h, lastLogSeq))
                    }
                    if (newLogs.isNotEmpty()) {
                        lastLogSeq = newLogs.last().seq
                        _logs.value = (_logs.value + newLogs).takeLast(400)
                    }
                }
                delay(if (isPaused) 600L else 120L)
            }
        }
    }

    private fun scheduleAutosave(path: String) {
        autosaveJob?.cancel()
        autosaveJob = scope.launch {
            delay(4500L)
            val snap = _snapshot.value
            if (snap.dirty && snap.scenePath == path && !snap.simulating && nativeHandle != 0L) {
                RubyNativeBridge.nativeSaveScene(nativeHandle, path)
            }
        }
    }

    // ----- Project Operations -----

    fun createAndOpenProject(name: String, sceneType: Int, resourcesDir: String = "") {
        scope.launch {
            try {
                startEngine()
                val res = resourcesDir.ifBlank { repository.getDefaultResourcesDir() }
                val project = repository.createProject(name, res)
                openProject(project, createBlankType = sceneType)
            } catch (e: Exception) {
                showToast("Create project failed: ${e.message}")
            }
        }
    }

    fun openProject(project: ProjectInfo, createBlankType: Int? = null) {
        startEngine()
        _activeProject.value = project
        repository.recordRecentProject(project)
        _recentProjects.value = repository.loadRecentProjects()
        RubyNativeBridge.nativeSetResourcesDir(nativeHandle, project.resourcesPath)

        val targetScene = when {
            project.lastScene.isNotBlank() && File(project.lastScene).isFile -> project.lastScene
            else -> File(project.rootPath, "scenes/main.scene").absolutePath
        }
        if (createBlankType != null || !File(targetScene).isFile) {
            File(targetScene).parentFile?.mkdirs()
            RubyNativeBridge.nativeCreateBlankScene(nativeHandle, targetScene, createBlankType ?: 1)
        } else {
            RubyNativeBridge.nativeOpenScene(nativeHandle, targetScene)
        }
        refreshAssets(project)
    }

    fun closeProject() {
        autosaveJob?.cancel()
        if (nativeHandle != 0L) RubyNativeBridge.nativeCloseScene(nativeHandle)
        _activeProject.value = null
        _objects.value = emptyList()
        _components.value = emptyList()
        _assets.value = emptyList()
    }

    fun openLocalFolderAsProject(dir: File) {
        scope.launch {
            try {
                val p = repository.openLocalProject(dir)
                openProject(p)
                showToast("Opened ${p.name} (in place)")
            } catch (e: Exception) {
                showToast("Open folder failed: ${e.message}")
            }
        }
    }

    fun openLocalSceneFile(sceneFile: File) {
        scope.launch {
            try {
                val parent = sceneFile.parentFile ?: sceneFile
                val existing = _activeProject.value
                if (existing != null) {
                    openScene(sceneFile.absolutePath)
                    showToast("Opened ${sceneFile.name}")
                } else {
                    val projRoot = if (parent.name.equals("scenes", true) && parent.parentFile != null) {
                        parent.parentFile!!
                    } else parent
                    val p = repository.openLocalProject(projRoot).copy(lastScene = sceneFile.absolutePath)
                    repository.recordRecentProject(p)
                    openProject(p)
                    showToast("Opened ${sceneFile.name}")
                }
            } catch (e: Exception) {
                showToast("Open scene failed: ${e.message}")
            }
        }
    }

    fun linkLocalResourcesDir(dir: File) {
        if (!dir.isDirectory) {
            showToast("Not a folder: ${dir.name}")
            return
        }
        val path = dir.absolutePath
        repository.setDefaultResourcesDir(path)
        if (nativeHandle != 0L) RubyNativeBridge.nativeSetResourcesDir(nativeHandle, path)
        _activeProject.value?.let { proj ->
            val updated = proj.copy(resourcesPath = path)
            _activeProject.value = updated
            repository.recordRecentProject(updated)
            refreshAssets(updated)
        }
        showToast("Linked resources: ${dir.name} (in place)")
    }

    fun inspectSclFile(file: File) {
        if (_activeProject.value == null) {
            showToast("Open a scene or project first to place .scl templates")
            return
        }
        startEngine()
        val h = nativeHandle
        if (h == 0L) return
        scope.launch(Dispatchers.IO) {
            val list = ModelParsers.parseStringList(RubyNativeBridge.nativeListSclTemplates(h, file.absolutePath))
            _sclTemplates.value = file.name.removeSuffix(".scl") to list
        }
    }

    fun handleIncomingViewUri(uri: Uri) {
        scope.launch {
            try {
                if (uri.scheme == "file") {
                    val f = uri.path?.let { File(it) }
                    if (f != null && f.exists()) {
                        when (f.extension.lowercase()) {
                            "scene" -> openLocalSceneFile(f)
                            "rbp" -> f.parentFile?.let { openLocalFolderAsProject(it) }
                            "zip" -> importProjectZip(uri)
                            else -> if (f.isDirectory) openLocalFolderAsProject(f) else showToast("File: ${f.name}")
                        }
                        return@launch
                    }
                }
                importProjectZip(uri)
            } catch (e: Exception) {
                showToast("Cannot open file: ${e.message}")
            }
        }
    }

    fun importProjectFolder(uri: Uri) {
        scope.launch {
            try {
                val p = repository.importFolderFromSaf(uri)
                openProject(p)
                showToast("Imported ${p.name}")
            } catch (e: Exception) {
                showToast("Import failed: ${e.message}")
            }
        }
    }

    fun importResourcesFolder(uri: Uri) {
        scope.launch {
            try {
                val path = repository.importResourcesFromSaf(uri)
                if (nativeHandle != 0L) RubyNativeBridge.nativeSetResourcesDir(nativeHandle, path)
                _activeProject.value?.let { proj ->
                    val updated = proj.copy(resourcesPath = path)
                    _activeProject.value = updated
                    repository.recordRecentProject(updated)
                    refreshAssets(updated)
                }
                showToast("Resources linked")
            } catch (e: Exception) {
                showToast("Resources import failed: ${e.message}")
            }
        }
    }

    fun importProjectZip(uri: Uri) {
        scope.launch {
            try {
                val p = repository.importProjectZip(uri)
                openProject(p)
                showToast("Imported ZIP: ${p.name}")
            } catch (e: Exception) {
                showToast("ZIP import failed: ${e.message}")
            }
        }
    }

    fun exportActiveProjectZip(destUri: Uri) {
        val proj = _activeProject.value ?: return
        scope.launch {
            try {
                saveActiveScene()
                val n = repository.exportProjectZip(proj, destUri)
                showToast("Exported $n files")
            } catch (e: Exception) {
                showToast("Export failed: ${e.message}")
            }
        }
    }

    fun refreshAssets(project: ProjectInfo? = _activeProject.value) {
        val p = project ?: return
        scope.launch {
            _assets.value = repository.scanAssets(p)
        }
    }

    suspend fun loadThumbnail(path: String): Bitmap? = repository.loadThumbnail(path)

    // ----- Viewport Surface & Input -----

    fun setSurface(surface: Surface?, width: Int, height: Int, density: Float) {
        if (nativeHandle != 0L) RubyNativeBridge.nativeSetSurface(nativeHandle, surface, width, height, density)
    }

    fun resizeSurface(width: Int, height: Int, density: Float) {
        if (nativeHandle != 0L) RubyNativeBridge.nativeResizeSurface(nativeHandle, width, height, density)
    }

    fun clearSurface() {
        if (nativeHandle != 0L) RubyNativeBridge.nativeClearSurface(nativeHandle)
    }

    fun touchBegin(id: Int, x: Float, y: Float) {
        if (nativeHandle != 0L) RubyNativeBridge.nativeTouchBegin(nativeHandle, id, x, y)
    }

    fun touchMove(id: Int, x: Float, y: Float) {
        if (nativeHandle != 0L) RubyNativeBridge.nativeTouchMove(nativeHandle, id, x, y)
    }

    fun touchEnd(id: Int) {
        if (nativeHandle != 0L) RubyNativeBridge.nativeTouchEnd(nativeHandle, id)
    }

    fun cancelTouches() {
        if (nativeHandle != 0L) RubyNativeBridge.nativeCancelTouches(nativeHandle)
    }

    // ----- Editor Actions -----

    fun setGizmoMode(mode: GizmoMode) = withHandle { RubyNativeBridge.nativeSetGizmoMode(it, mode.id) }
    fun frameScene() = withHandle { RubyNativeBridge.nativeFrameScene(it) }
    fun resetCamera() = withHandle { RubyNativeBridge.nativeResetCamera(it) }
    fun setGameView(enabled: Boolean) = withHandle { RubyNativeBridge.nativeSetGameView(it, enabled) }
    fun selectObject(index: Int) = withHandle { RubyNativeBridge.nativeSelectObject(it, index) }
    fun focusObject(index: Int) = withHandle { RubyNativeBridge.nativeFocusObject(it, index) }
    fun deselect() = withHandle { RubyNativeBridge.nativeDeselect(it) }
    fun setObjectHidden(index: Int, hidden: Boolean) = withHandle { RubyNativeBridge.nativeSetObjectHidden(it, index, hidden) }
    fun setObjectTransform(index: Int, x: Float, y: Float, z: Float, rotDeg: Float, scale: Float) =
        withHandle { RubyNativeBridge.nativeSetObjectTransform(it, index, x, y, z, rotDeg, scale) }
    fun createPrimitive(kind: String, name: String = "") =
        withHandle { RubyNativeBridge.nativeCreatePrimitive(it, kind, name) }
    fun placeTemplate(libName: String, tplName: String) =
        withHandle { RubyNativeBridge.nativePlaceTemplate(it, libName, tplName, tplName) }
    fun placeModel(modelName: String) =
        withHandle { RubyNativeBridge.nativePlaceModel(it, modelName, modelName.substringBeforeLast('.')) }
    fun duplicateObject(index: Int) = withHandle { RubyNativeBridge.nativeDuplicateObject(it, index) }
    fun deleteObject(index: Int) = withHandle { RubyNativeBridge.nativeDeleteObject(it, index) }
    fun renameObject(index: Int, name: String) = withHandle { RubyNativeBridge.nativeRenameObject(it, index, name) }
    fun addComponent(objIndex: Int, className: String) =
        withHandle { RubyNativeBridge.nativeAddComponent(it, objIndex, className) }
    fun removeComponent(objIndex: Int, compIndex: Int) =
        withHandle { RubyNativeBridge.nativeRemoveComponent(it, objIndex, compIndex) }
    fun setComponentField(objIndex: Int, compIndex: Int, field: ComponentFieldInfo, value: String?) =
        withHandle {
            RubyNativeBridge.nativeSetComponentField(
                it, objIndex, compIndex, field.path, value != null, value ?: "", field.plainText
            )
        }
    fun setComponentLuaHook(objIndex: Int, compIndex: Int, hook: LuaHookInfo, source: String, clear: Boolean = false) =
        withHandle { RubyNativeBridge.nativeSetComponentLuaHook(it, objIndex, compIndex, hook.path, source, clear) }
    fun setSceneType(type: Int) = withHandle { RubyNativeBridge.nativeSetSceneType(it, type) }
    fun undo() = withHandle { RubyNativeBridge.nativeUndo(it) }
    fun redo() = withHandle { RubyNativeBridge.nativeRedo(it) }
    fun play() = withHandle { RubyNativeBridge.nativePlay(it) }
    fun pauseSim() = withHandle { RubyNativeBridge.nativePauseSim(it) }
    fun stopSim() = withHandle { RubyNativeBridge.nativeStopSim(it) }
    fun setGameControl(button: Int, pressed: Boolean) =
        withHandle { RubyNativeBridge.nativeSetGameControl(it, button, pressed) }
    fun evalLua(source: String) = withHandle { RubyNativeBridge.nativeEvalLua(it, source) }

    fun openScene(path: String) {
        withHandle { h ->
            RubyNativeBridge.nativeOpenScene(h, path)
            _activeProject.value?.let { proj ->
                val updated = proj.copy(lastScene = path)
                _activeProject.value = updated
                repository.recordRecentProject(updated)
            }
        }
    }

    fun createNewScene(name: String, sceneType: Int) {
        val proj = _activeProject.value ?: return
        val safe = name.trim().ifEmpty { "scene_${System.currentTimeMillis()}" }
            .replace(Regex("[^a-zA-Z0-9_\\-]"), "_")
        val fileName = if (safe.endsWith(".scene")) safe else "$safe.scene"
        val dest = File(proj.rootPath, "scenes/$fileName").apply { parentFile?.mkdirs() }
        withHandle {
            RubyNativeBridge.nativeCreateBlankScene(it, dest.absolutePath, sceneType)
            refreshAssets(proj)
        }
    }

    fun saveActiveScene() {
        val path = _snapshot.value.scenePath.ifBlank { _activeProject.value?.lastScene ?: "" }
        if (path.isNotBlank()) withHandle { RubyNativeBridge.nativeSaveScene(it, path) }
    }

    fun setAutosaveEnabled(enabled: Boolean) {
        _autosaveEnabled.value = enabled
        repository.setAutosaveEnabled(enabled)
    }

    fun inspectSclTemplates(asset: AssetEntry) {
        val h = nativeHandle
        if (h == 0L) return
        scope.launch(Dispatchers.IO) {
            val list = ModelParsers.parseStringList(RubyNativeBridge.nativeListSclTemplates(h, asset.absolutePath))
            _sclTemplates.value = asset.name.removeSuffix(".scl") to list
        }
    }

    fun dismissSclTemplates() {
        _sclTemplates.value = null
    }

    suspend fun exportRiftSource(): String = withContext(Dispatchers.IO) {
        val h = nativeHandle
        if (h == 0L) "" else RubyNativeBridge.nativeExportRift(h)
    }

    suspend fun importRiftSource(source: String): String = withContext(Dispatchers.IO) {
        val h = nativeHandle
        if (h == 0L) "Engine unavailable" else RubyNativeBridge.nativeImportRift(h, source)
    }

    suspend fun checkRiftSource(source: String): String = withContext(Dispatchers.IO) {
        val h = nativeHandle
        if (h == 0L) "Engine unavailable" else RubyNativeBridge.nativeCheckRift(h, source)
    }

    fun clearLogs() {
        withHandle { RubyNativeBridge.nativeClearLogs(it) }
        _logs.value = emptyList()
    }

    fun showToast(msg: String) {
        _toastMessage.value = msg
    }

    fun clearToast() {
        _toastMessage.value = null
    }

    private inline fun withHandle(block: (Long) -> Unit) {
        val h = nativeHandle
        if (h != 0L) block(h)
    }
}
