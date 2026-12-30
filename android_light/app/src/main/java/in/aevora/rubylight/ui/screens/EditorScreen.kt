package `in`.aevora.rubylight.ui.screens

import android.annotation.SuppressLint
import android.content.res.Configuration
import android.view.MotionEvent
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.ExperimentalComposeUiApi
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.input.pointer.pointerInteropFilter
import androidx.compose.ui.platform.LocalConfiguration
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import `in`.aevora.rubylight.data.RubyShellController
import `in`.aevora.rubylight.model.*
import `in`.aevora.rubylight.ui.components.RecaverSurface
import `in`.aevora.rubylight.ui.components.RubyActionButton
import `in`.aevora.rubylight.ui.components.RubyChip
import `in`.aevora.rubylight.ui.theme.RubyColors
import java.io.File

@Composable
fun EditorScreen(
    shell: RubyShellController,
    hasStoragePermission: Boolean,
    onRequestStoragePermission: () -> Unit,
    onExitToHub: () -> Unit,
    onExportZip: () -> Unit
) {
    val snapshot by shell.snapshot.collectAsState()
    val objects by shell.objects.collectAsState()
    val components by shell.components.collectAsState()
    val sceneMeta by shell.sceneMeta.collectAsState()
    val componentClasses by shell.componentClasses.collectAsState()
    val assets by shell.assets.collectAsState()
    val logs by shell.logs.collectAsState()
    val autosave by shell.autosaveEnabled.collectAsState()
    val sclTemplates by shell.sclTemplates.collectAsState()

    var activeTab by remember { mutableStateOf(ToolTab.Hierarchy) }
    var panelOpen by remember { mutableStateOf(true) }
    var showMenu by remember { mutableStateOf(false) }
    var showRiftSource by remember { mutableStateOf<String?>(null) }
    var riftLoading by remember { mutableStateOf(false) }

    val cfg = LocalConfiguration.current
    val wideLayout = cfg.orientation == Configuration.ORIENTATION_LANDSCAPE || cfg.screenWidthDp >= 640

    LaunchedEffect(riftLoading) {
        if (riftLoading) {
            showRiftSource = shell.exportRiftSource()
            riftLoading = false
        }
    }

    val sceneTitle = snapshot.scenePath.takeIf { it.isNotBlank() }?.let { File(it).name } ?: "Untitled"

    Column(
        modifier = Modifier
            .fillMaxSize()
            .background(RubyColors.Background)
            .systemBarsPadding()
            .imePadding()
    ) {
        // Compact Top Toolbar
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .background(RubyColors.Surface)
                .border(BorderStroke(1.dp, RubyColors.Border))
                .padding(horizontal = 8.dp, vertical = 6.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(5.dp)
        ) {
            RubyActionButton("←", onClick = {
                if (snapshot.dirty) shell.saveActiveScene()
                onExitToHub()
            })

            Column(modifier = Modifier.weight(1f).padding(horizontal = 4.dp)) {
                Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(4.dp)) {
                    Text(
                        sceneTitle,
                        color = RubyColors.TextPrimary,
                        fontSize = 13.sp,
                        fontWeight = FontWeight.SemiBold,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis
                    )
                    if (snapshot.dirty) {
                        Text("●", color = RubyColors.Warning, fontSize = 10.sp)
                    }
                }
                Text(
                    "${snapshot.backend} · ${snapshot.objectCount} objs",
                    color = RubyColors.TextMuted,
                    fontSize = 10.sp,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis
                )
            }

            RubyActionButton("↶", enabled = snapshot.canUndo, onClick = { shell.undo() })
            RubyActionButton("↷", enabled = snapshot.canRedo, onClick = { shell.redo() })

            if (!snapshot.simulating) {
                RubyActionButton("▶", primary = true, onClick = { shell.play() })
            } else {
                RubyActionButton(if (snapshot.playing) "❚❚" else "▶", onClick = {
                    if (snapshot.playing) shell.pauseSim() else shell.play()
                })
                RubyActionButton("■", danger = true, onClick = { shell.stopSim() })
            }

            RubyActionButton("Save", onClick = { shell.saveActiveScene() })

            Box {
                RubyActionButton("⋮", onClick = { showMenu = true })
                DropdownMenu(
                    expanded = showMenu,
                    onDismissRequest = { showMenu = false },
                    modifier = Modifier.background(RubyColors.SurfaceElevated)
                ) {
                    DropdownMenuItem(
                        text = { Text("Frame Scene", color = RubyColors.TextPrimary, fontSize = 13.sp) },
                        onClick = { showMenu = false; shell.frameScene() }
                    )
                    DropdownMenuItem(
                        text = { Text("Reset Camera", color = RubyColors.TextPrimary, fontSize = 13.sp) },
                        onClick = { showMenu = false; shell.resetCamera() }
                    )
                    DropdownMenuItem(
                        text = {
                            Text(
                                if (snapshot.gameView) "✓ Game Camera" else "Game Camera",
                                color = RubyColors.TextPrimary,
                                fontSize = 13.sp
                            )
                        },
                        onClick = { showMenu = false; shell.setGameView(!snapshot.gameView) }
                    )
                    DropdownMenuItem(
                        text = { Text("FileRift Source…", color = RubyColors.TextPrimary, fontSize = 13.sp) },
                        onClick = { showMenu = false; riftLoading = true }
                    )
                    DropdownMenuItem(
                        text = {
                            Text(
                                if (autosave) "✓ Autosave" else "Autosave",
                                color = RubyColors.TextPrimary,
                                fontSize = 13.sp
                            )
                        },
                        onClick = { showMenu = false; shell.setAutosaveEnabled(!autosave) }
                    )
                    DropdownMenuItem(
                        text = { Text("Export Project ZIP…", color = RubyColors.TextPrimary, fontSize = 13.sp) },
                        onClick = { showMenu = false; onExportZip() }
                    )
                    HorizontalDivider(color = RubyColors.Border)
                    listOf(0 to "Type: ORG", 1 to "Type: 2.5D", 2 to "Type: 3D", 3 to "Type: 2D").forEach { (id, lbl) ->
                        DropdownMenuItem(
                            text = {
                                Text(
                                    if (sceneMeta.sceneType == id) "✓ $lbl" else lbl,
                                    color = RubyColors.TextSecondary,
                                    fontSize = 12.sp
                                )
                            },
                            onClick = { showMenu = false; shell.setSceneType(id) }
                        )
                    }
                }
            }
        }

        // Main adaptive workspace
        if (wideLayout) {
            Row(modifier = Modifier.weight(1f).fillMaxWidth()) {
                ViewportPane(
                    shell = shell,
                    snapshot = snapshot,
                    panelOpen = panelOpen,
                    onTogglePanel = { panelOpen = !panelOpen },
                    modifier = Modifier.weight(if (panelOpen) 0.62f else 1f).fillMaxHeight()
                )
                if (panelOpen) {
                    ToolPanelHost(
                        shell = shell,
                        snapshot = snapshot,
                        objects = objects,
                        components = components,
                        componentClasses = componentClasses,
                        sceneMeta = sceneMeta,
                        assets = assets,
                        logs = logs,
                        hasStoragePermission = hasStoragePermission,
                        onRequestStoragePermission = onRequestStoragePermission,
                        activeTab = activeTab,
                        onSelectTab = { activeTab = it },
                        onCollapse = { panelOpen = false },
                        modifier = Modifier
                            .weight(0.38f)
                            .widthIn(min = 270.dp, max = 420.dp)
                            .fillMaxHeight()
                            .border(BorderStroke(1.dp, RubyColors.Border))
                    )
                }
            }
        } else {
            Column(modifier = Modifier.weight(1f).fillMaxWidth()) {
                ViewportPane(
                    shell = shell,
                    snapshot = snapshot,
                    panelOpen = panelOpen,
                    onTogglePanel = { panelOpen = !panelOpen },
                    modifier = Modifier.weight(if (panelOpen) 0.50f else 1f).fillMaxWidth()
                )
                if (panelOpen) {
                    ToolPanelHost(
                        shell = shell,
                        snapshot = snapshot,
                        objects = objects,
                        components = components,
                        componentClasses = componentClasses,
                        sceneMeta = sceneMeta,
                        assets = assets,
                        logs = logs,
                        hasStoragePermission = hasStoragePermission,
                        onRequestStoragePermission = onRequestStoragePermission,
                        activeTab = activeTab,
                        onSelectTab = { activeTab = it },
                        onCollapse = { panelOpen = false },
                        modifier = Modifier
                            .weight(0.50f)
                            .fillMaxWidth()
                            .border(BorderStroke(1.dp, RubyColors.Border))
                    )
                }
            }
        }
    }

    showRiftSource?.let { src ->
        FileRiftSourceDialog(
            initialSource = src,
            onCheck = { shell.checkRiftSource(it) },
            onApply = { shell.importRiftSource(it) },
            onDismiss = { showRiftSource = null }
        )
    }

    sclTemplates?.let { (libName, tpls) ->
        SclTemplatePickerDialog(
            libraryName = libName,
            templates = tpls,
            onDismiss = { shell.dismissSclTemplates() },
            onPlace = { tpl ->
                shell.placeTemplate(libName, tpl)
                shell.dismissSclTemplates()
            }
        )
    }
}

@Composable
private fun ViewportPane(
    shell: RubyShellController,
    snapshot: EngineSnapshot,
    panelOpen: Boolean,
    onTogglePanel: () -> Unit,
    modifier: Modifier = Modifier
) {
    Box(modifier = modifier.background(RubyColors.Background)) {
        // Real embedded ReCaver native SurfaceView
        RecaverSurface(shell = shell, modifier = Modifier.fillMaxSize())

        // Compact floating Gizmo & Camera bar (hidden during simulation)
        if (!snapshot.simulating) {
            Row(
                modifier = Modifier
                    .align(Alignment.TopStart)
                    .padding(8.dp)
                    .clip(RoundedCornerShape(8.dp))
                    .background(RubyColors.SurfaceOverlay)
                    .border(1.dp, RubyColors.Border, RoundedCornerShape(8.dp))
                    .horizontalScroll(rememberScrollState())
                    .padding(4.dp),
                horizontalArrangement = Arrangement.spacedBy(4.dp),
                verticalAlignment = Alignment.CenterVertically
            ) {
                GizmoMode.entries.forEach { mode ->
                    RubyChip(
                        text = mode.label,
                        selected = snapshot.gizmoMode == mode.id,
                        onClick = { shell.setGizmoMode(mode) }
                    )
                }
                RubyChip("Frame", onClick = { shell.frameScene() })
                RubyChip(if (snapshot.gameView) "GameCam ✓" else "GameCam", selected = snapshot.gameView, accent = RubyColors.Info, onClick = {
                    shell.setGameView(!snapshot.gameView)
                })
            }
        }

        // Toggle panel button when collapsed
        if (!panelOpen) {
            RubyActionButton(
                label = "Panels",
                primary = true,
                onClick = onTogglePanel,
                modifier = Modifier.align(Alignment.BottomEnd).padding(10.dp)
            )
        }

        // Subtle live FPS + selection pill
        if (snapshot.fps > 0f || snapshot.selection >= 0) {
            Row(
                modifier = Modifier
                    .align(Alignment.BottomStart)
                    .padding(8.dp)
                    .clip(RoundedCornerShape(6.dp))
                    .background(RubyColors.SurfaceOverlay)
                    .border(1.dp, RubyColors.Border, RoundedCornerShape(6.dp))
                    .padding(horizontal = 8.dp, vertical = 4.dp),
                horizontalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                if (snapshot.fps > 0f) {
                    Text(
                        "%.0f fps".format(snapshot.fps),
                        color = RubyColors.Success,
                        fontSize = 10.sp,
                        fontFamily = FontFamily.Monospace
                    )
                }
                if (snapshot.selection >= 0 && !snapshot.simulating) {
                    Text(
                        snapshot.selName.ifEmpty { "#${snapshot.selection}" },
                        color = RubyColors.TextPrimary,
                        fontSize = 10.sp,
                        fontWeight = FontWeight.Medium
                    )
                }
            }
        }

        // In-viewport playtest controls (GameControlButton1..6 verified from GameOverlayView.cpp)
        if (snapshot.simulating) {
            PlaytestPad(
                onControl = { btn, down -> shell.setGameControl(btn, down) },
                modifier = Modifier.align(Alignment.BottomCenter).fillMaxWidth().padding(12.dp)
            )
        }
    }
}

@Composable
private fun ToolPanelHost(
    shell: RubyShellController,
    snapshot: EngineSnapshot,
    objects: List<SceneObjectInfo>,
    components: List<ComponentInfo>,
    componentClasses: List<String>,
    sceneMeta: SceneMetaInfo,
    assets: List<AssetEntry>,
    logs: List<LogEntry>,
    hasStoragePermission: Boolean,
    onRequestStoragePermission: () -> Unit,
    activeTab: ToolTab,
    onSelectTab: (ToolTab) -> Unit,
    onCollapse: () -> Unit,
    modifier: Modifier = Modifier
) {
    Column(modifier = modifier.background(RubyColors.Surface)) {
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .background(RubyColors.Background)
                .border(BorderStroke(1.dp, RubyColors.Border))
                .padding(horizontal = 6.dp, vertical = 5.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(4.dp)
        ) {
            ToolTab.entries.forEach { tab ->
                val selected = tab == activeTab
                Box(
                    modifier = Modifier
                        .weight(1f)
                        .clip(RoundedCornerShape(6.dp))
                        .background(if (selected) RubyColors.RubyPrimary else Color.Transparent)
                        .clickable { onSelectTab(tab) }
                        .padding(vertical = 6.dp),
                    contentAlignment = Alignment.Center
                ) {
                    Text(
                        text = tab.label,
                        color = if (selected) Color.White else RubyColors.TextSecondary,
                        fontSize = 10.sp,
                        fontWeight = if (selected) FontWeight.SemiBold else FontWeight.Medium,
                        maxLines = 1
                    )
                }
            }
            Text(
                "✕",
                color = RubyColors.TextMuted,
                fontSize = 13.sp,
                modifier = Modifier
                    .clip(RoundedCornerShape(6.dp))
                    .clickable(onClick = onCollapse)
                    .padding(horizontal = 8.dp, vertical = 5.dp)
            )
        }

        Box(modifier = Modifier.weight(1f).fillMaxWidth()) {
            when (activeTab) {
                ToolTab.Hierarchy -> HierarchyPanel(
                    objects = objects,
                    selectedIndex = snapshot.selection,
                    onSelect = { shell.selectObject(it) },
                    onFocus = { shell.focusObject(it) },
                    onToggleHidden = { idx, hidden -> shell.setObjectHidden(idx, hidden) },
                    onDuplicate = { shell.duplicateObject(it) },
                    onDelete = { shell.deleteObject(it) },
                    onRename = { idx, name -> shell.renameObject(idx, name) },
                    onAddPrimitive = { shell.createPrimitive(it) }
                )
                ToolTab.Inspector -> InspectorPanel(
                    snapshot = snapshot,
                    components = components,
                    componentClasses = componentClasses,
                    onTransformChange = { x, y, z, r, s -> shell.setObjectTransform(snapshot.selection, x, y, z, r, s) },
                    onRename = { shell.renameObject(snapshot.selection, it) },
                    onToggleHidden = { shell.setObjectHidden(snapshot.selection, it) },
                    onFocus = { shell.focusObject(snapshot.selection) },
                    onDuplicate = { shell.duplicateObject(snapshot.selection) },
                    onDelete = { shell.deleteObject(snapshot.selection) },
                    onAddComponent = { shell.addComponent(snapshot.selection, it) },
                    onRemoveComponent = { shell.removeComponent(snapshot.selection, it) },
                    onSetField = { ci, f, v -> shell.setComponentField(snapshot.selection, ci, f, v) },
                    onSetLuaHook = { ci, h, src, clr -> shell.setComponentLuaHook(snapshot.selection, ci, h, src, clr) }
                )
                ToolTab.Assets -> AssetsPanel(
                    assets = assets,
                    onRefresh = { shell.refreshAssets() },
                    onOpenScene = { shell.openScene(it) },
                    onCreateScene = { n, t -> shell.createNewScene(n, t) },
                    onPlaceModel = { shell.placeModel(it) },
                    onInspectScl = { shell.inspectSclTemplates(it) },
                    loadThumbnail = { shell.loadThumbnail(it) }
                )
                ToolTab.Files -> {
                    val activeProj by shell.activeProject.collectAsState()
                    val initDir = activeProj?.rootPath?.takeIf { File(it).isDirectory }?.let { File(it) }
                        ?: if (hasStoragePermission) `in`.aevora.rubylight.data.FileManagerOps.primaryStorageRoot()
                           else shell.repository.workspacesDir
                    FileManagerScreen(
                        initialDir = initDir,
                        activeProjectRoot = activeProj?.rootPath,
                        workspacesDir = shell.repository.workspacesDir,
                        resourcesDir = File(activeProj?.resourcesPath ?: shell.repository.getDefaultResourcesDir()),
                        hasStoragePermission = hasStoragePermission,
                        onRequestStoragePermission = onRequestStoragePermission,
                        onOpenSceneFile = { shell.openLocalSceneFile(it) },
                        onOpenFolderAsProject = { shell.openLocalFolderAsProject(it) },
                        onLinkResourcesDir = { shell.linkLocalResourcesDir(it) },
                        onInspectSclFile = { shell.inspectSclFile(it) },
                        onNotify = { shell.showToast(it) },
                        onBack = null
                    )
                }
                ToolTab.Console -> ConsolePanel(
                    snapshot = snapshot,
                    sceneMeta = sceneMeta,
                    logs = logs,
                    onEvalLua = { shell.evalLua(it) },
                    onClear = { shell.clearLogs() }
                )
            }
        }
    }
}

@Composable
private fun PlaytestPad(onControl: (Int, Boolean) -> Unit, modifier: Modifier = Modifier) {
    Row(modifier = modifier, horizontalArrangement = Arrangement.SpaceBetween, verticalAlignment = Alignment.Bottom) {
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            PadButton("◀", 1, onControl)
            PadButton("▶", 2, onControl)
        }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            PadButton("USE", 5, onControl)
            PadButton("MAG", 6, onControl)
            PadButton("ATK", 4, onControl)
            PadButton("JMP", 3, onControl)
        }
    }
}

@SuppressLint("ClickableViewAccessibility")
@OptIn(ExperimentalComposeUiApi::class)
@Composable
private fun PadButton(label: String, buttonId: Int, onControl: (Int, Boolean) -> Unit) {
    var pressed by remember { mutableStateOf(false) }
    Box(
        modifier = Modifier
            .sizeIn(minWidth = 48.dp, minHeight = 46.dp)
            .clip(RoundedCornerShape(10.dp))
            .background(if (pressed) RubyColors.RubyPrimary.copy(alpha = 0.72f) else RubyColors.SurfaceOverlay)
            .border(1.dp, if (pressed) RubyColors.RubyLight else RubyColors.BorderStrong, RoundedCornerShape(10.dp))
            .pointerInteropFilter { ev ->
                when (ev.actionMasked) {
                    MotionEvent.ACTION_DOWN -> { pressed = true; onControl(buttonId, true); true }
                    MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> { pressed = false; onControl(buttonId, false); true }
                    else -> false
                }
            }
            .padding(horizontal = 10.dp, vertical = 10.dp),
        contentAlignment = Alignment.Center
    ) {
        Text(label, color = Color.White, fontSize = 11.sp, fontWeight = FontWeight.Bold)
    }
}
