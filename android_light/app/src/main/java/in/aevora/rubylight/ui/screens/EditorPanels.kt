package `in`.aevora.rubylight.ui.screens

import android.graphics.Bitmap
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.ExperimentalFoundationApi
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.combinedClickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.platform.LocalClipboardManager
import androidx.compose.ui.text.AnnotatedString
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import `in`.aevora.rubylight.model.*
import `in`.aevora.rubylight.ui.components.*
import `in`.aevora.rubylight.ui.theme.RubyColors

// ---------------------------------------------------------------------------
// 1. HIERARCHY PANEL
// ---------------------------------------------------------------------------

@OptIn(ExperimentalFoundationApi::class)
@Composable
fun HierarchyPanel(
    objects: List<SceneObjectInfo>,
    selectedIndex: Int,
    onSelect: (Int) -> Unit,
    onFocus: (Int) -> Unit,
    onToggleHidden: (Int, Boolean) -> Unit,
    onDuplicate: (Int) -> Unit,
    onDelete: (Int) -> Unit,
    onRename: (Int, String) -> Unit,
    onAddPrimitive: (kind: String) -> Unit
) {
    var search by remember { mutableStateOf("") }
    var showAddMenu by remember { mutableStateOf(false) }
    var contextTarget by remember { mutableStateOf<SceneObjectInfo?>(null) }
    var renameTarget by remember { mutableStateOf<SceneObjectInfo?>(null) }

    val filtered = remember(objects, search) {
        if (search.isBlank()) objects
        else objects.filter {
            it.name.contains(search, true) ||
                it.template.contains(search, true) ||
                it.role.contains(search, true)
        }
    }

    Column(modifier = Modifier.fillMaxSize().padding(8.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
        Row(
            modifier = Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(6.dp)
        ) {
            CompactTextField(
                value = search,
                onValueChange = { search = it },
                placeholder = "Search objects (${objects.size})…",
                modifier = Modifier.weight(1f)
            )
            Box {
                RubyActionButton("+ Add", primary = true, onClick = { showAddMenu = true })
                DropdownMenu(
                    expanded = showAddMenu,
                    onDismissRequest = { showAddMenu = false },
                    modifier = Modifier.background(RubyColors.SurfaceElevated)
                ) {
                    listOf("Empty", "SpawnPoint", "Portal", "PointLight", "UtilityShape", "ScriptTrigger").forEach { kind ->
                        DropdownMenuItem(
                            text = { Text(kind, color = RubyColors.TextPrimary, fontSize = 13.sp) },
                            onClick = {
                                showAddMenu = false
                                onAddPrimitive(kind)
                            }
                        )
                    }
                }
            }
        }

        if (filtered.isEmpty()) {
            Box(modifier = Modifier.fillMaxSize(), contentAlignment = Alignment.Center) {
                Text(
                    if (objects.isEmpty()) "No objects in scene" else "No matching objects",
                    color = RubyColors.TextMuted,
                    fontSize = 12.sp
                )
            }
        } else {
            LazyColumn(
                modifier = Modifier.fillMaxSize(),
                verticalArrangement = Arrangement.spacedBy(3.dp)
            ) {
                items(filtered, key = { "${it.index}:${it.name}" }) { obj ->
                    val isSelected = obj.index == selectedIndex
                    val roleColor = roleAccent(obj.role)
                    Row(
                        modifier = Modifier
                            .fillMaxWidth()
                            .clip(RoundedCornerShape(6.dp))
                            .background(if (isSelected) RubyColors.RubySoft else RubyColors.Background)
                            .border(
                                1.dp,
                                if (isSelected) RubyColors.RubyPrimary.copy(alpha = 0.65f) else RubyColors.Border,
                                RoundedCornerShape(6.dp)
                            )
                            .combinedClickable(
                                onClick = { onSelect(obj.index) },
                                onLongClick = { contextTarget = obj }
                            )
                            .padding(horizontal = 8.dp, vertical = 7.dp),
                        verticalAlignment = Alignment.CenterVertically,
                        horizontalArrangement = Arrangement.spacedBy(7.dp)
                    ) {
                        Box(
                            modifier = Modifier
                                .size(7.dp)
                                .clip(RoundedCornerShape(2.dp))
                                .background(roleColor.copy(alpha = if (obj.hidden) 0.35f else 1f))
                        )
                        Column(modifier = Modifier.weight(1f)) {
                            Text(
                                text = obj.name,
                                color = if (obj.hidden) RubyColors.TextMuted else RubyColors.TextPrimary,
                                fontSize = 12.sp,
                                fontWeight = if (isSelected) FontWeight.SemiBold else FontWeight.Normal,
                                maxLines = 1,
                                overflow = TextOverflow.Ellipsis
                            )
                            if (obj.template.isNotEmpty()) {
                                Text(
                                    text = "tpl: ${obj.template}",
                                    color = RubyColors.TextMuted,
                                    fontSize = 10.sp,
                                    fontFamily = FontFamily.Monospace,
                                    maxLines = 1,
                                    overflow = TextOverflow.Ellipsis
                                )
                            }
                        }
                        Text(
                            text = "${obj.componentCount}c",
                            color = RubyColors.TextMuted,
                            fontSize = 10.sp,
                            fontFamily = FontFamily.Monospace
                        )
                        Text(
                            text = if (obj.hidden) "OFF" else "VIS",
                            color = if (obj.hidden) RubyColors.TextMuted else RubyColors.Info,
                            fontSize = 10.sp,
                            fontWeight = FontWeight.Bold,
                            modifier = Modifier
                                .clip(RoundedCornerShape(4.dp))
                                .clickable { onToggleHidden(obj.index, !obj.hidden) }
                                .padding(horizontal = 5.dp, vertical = 2.dp)
                        )
                    }
                }
            }
        }
    }

    contextTarget?.let { target ->
        AlertDialog(
            onDismissRequest = { contextTarget = null },
            containerColor = RubyColors.Surface,
            title = { Text(target.name, color = RubyColors.TextPrimary, fontSize = 15.sp, fontWeight = FontWeight.SemiBold) },
            text = {
                Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                    RubyActionButton("Focus Camera", onClick = { onFocus(target.index); contextTarget = null }, modifier = Modifier.fillMaxWidth())
                    RubyActionButton("Rename", onClick = { renameTarget = target; contextTarget = null }, modifier = Modifier.fillMaxWidth())
                    RubyActionButton("Duplicate", onClick = { onDuplicate(target.index); contextTarget = null }, modifier = Modifier.fillMaxWidth())
                    RubyActionButton(
                        if (target.hidden) "Show Object" else "Hide Object",
                        onClick = { onToggleHidden(target.index, !target.hidden); contextTarget = null },
                        modifier = Modifier.fillMaxWidth()
                    )
                    RubyActionButton("Delete", danger = true, onClick = { onDelete(target.index); contextTarget = null }, modifier = Modifier.fillMaxWidth())
                }
            },
            confirmButton = { RubyActionButton("Close", onClick = { contextTarget = null }) }
        )
    }

    renameTarget?.let { target ->
        TextPromptDialog(
            title = "Rename Object",
            initialValue = target.name,
            placeholder = "Object identifier",
            onDismiss = { renameTarget = null },
            onConfirm = { newName ->
                onRename(target.index, newName)
                renameTarget = null
            }
        )
    }
}

private fun roleAccent(role: String): Color = when (role) {
    "spawn" -> RubyColors.Success
    "portal" -> Color(0xFFA78BFA)
    "light" -> Color(0xFFFBBF24)
    "terrain" -> Color(0xFF4ADE80)
    "water" -> Color(0xFF38BDF8)
    "trigger" -> RubyColors.Warning
    "script" -> RubyColors.Success
    "model", "sprite" -> RubyColors.Info
    "template" -> Color(0xFFF472B6)
    else -> RubyColors.TextMuted
}

// ---------------------------------------------------------------------------
// 2. INSPECTOR PANEL (Transform + FileRift Schema Components + Lua Hooks)
// ---------------------------------------------------------------------------

@Composable
fun InspectorPanel(
    snapshot: EngineSnapshot,
    components: List<ComponentInfo>,
    componentClasses: List<String>,
    onTransformChange: (x: Float, y: Float, z: Float, rotDeg: Float, scale: Float) -> Unit,
    onRename: (String) -> Unit,
    onToggleHidden: (Boolean) -> Unit,
    onFocus: () -> Unit,
    onDuplicate: () -> Unit,
    onDelete: () -> Unit,
    onAddComponent: (String) -> Unit,
    onRemoveComponent: (Int) -> Unit,
    onSetField: (compIndex: Int, field: ComponentFieldInfo, value: String?) -> Unit,
    onSetLuaHook: (compIndex: Int, hook: LuaHookInfo, source: String, clear: Boolean) -> Unit
) {
    if (snapshot.selection < 0) {
        Box(modifier = Modifier.fillMaxSize().padding(16.dp), contentAlignment = Alignment.Center) {
            Text(
                "Tap an object in the viewport or Scene hierarchy to inspect and edit its transform, components, and Lua hooks.",
                color = RubyColors.TextMuted,
                fontSize = 12.sp
            )
        }
        return
    }

    var showRename by remember { mutableStateOf(false) }
    var showAddComp by remember { mutableStateOf(false) }
    var activeHook by remember { mutableStateOf<Pair<Int, LuaHookInfo>?>(null) }
    val expandedIds = remember(snapshot.selection) { mutableStateMapOf<Int, Boolean>() }

    LazyColumn(
        modifier = Modifier.fillMaxSize().padding(8.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp)
    ) {
        // Object header & quick actions
        item(key = "header") {
            Surface(
                color = RubyColors.Background,
                shape = RoundedCornerShape(8.dp),
                border = BorderStroke(1.dp, RubyColors.Border)
            ) {
                Column(modifier = Modifier.padding(10.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        Text(
                            snapshot.selName.ifEmpty { "Object #${snapshot.selection}" },
                            color = RubyColors.TextPrimary,
                            fontWeight = FontWeight.SemiBold,
                            fontSize = 14.sp,
                            modifier = Modifier.weight(1f),
                            maxLines = 1,
                            overflow = TextOverflow.Ellipsis
                        )
                        if (snapshot.selTemplate.isNotEmpty()) {
                            RubyChip("tpl: ${snapshot.selTemplate.substringAfterLast('/')}", accent = Color(0xFFF472B6))
                        }
                    }
                    Row(
                        modifier = Modifier.fillMaxWidth().horizontalScroll(rememberScrollState()),
                        horizontalArrangement = Arrangement.spacedBy(6.dp)
                    ) {
                        RubyActionButton("Focus", onClick = onFocus)
                        RubyActionButton("Rename", onClick = { showRename = true })
                        RubyActionButton(if (snapshot.selHidden) "Show" else "Hide", onClick = { onToggleHidden(!snapshot.selHidden) })
                        RubyActionButton("Dup", onClick = onDuplicate)
                        RubyActionButton("Del", danger = true, onClick = onDelete)
                    }
                }
            }
        }

        // Transform section
        item(key = "transform") {
            Surface(
                color = RubyColors.Background,
                shape = RoundedCornerShape(8.dp),
                border = BorderStroke(1.dp, RubyColors.Border)
            ) {
                Column(modifier = Modifier.padding(10.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                    Text("TRANSFORM", color = RubyColors.TextMuted, fontSize = 10.sp, fontWeight = FontWeight.Bold)
                    NumericAxisField(
                        "X", RubyColors.Error, snapshot.selX, 8f,
                        onCommit = { onTransformChange(it, snapshot.selY, snapshot.selZ, snapshot.selRot, snapshot.selScale) }
                    )
                    NumericAxisField(
                        "Y", RubyColors.Success, snapshot.selY, 8f,
                        onCommit = { onTransformChange(snapshot.selX, it, snapshot.selZ, snapshot.selRot, snapshot.selScale) }
                    )
                    NumericAxisField(
                        "Z", RubyColors.Info, snapshot.selZ, 8f,
                        onCommit = { onTransformChange(snapshot.selX, snapshot.selY, it, snapshot.selRot, snapshot.selScale) }
                    )
                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        NumericAxisField(
                            "R", RubyColors.Warning, snapshot.selRot, 5f,
                            onCommit = { onTransformChange(snapshot.selX, snapshot.selY, snapshot.selZ, it, snapshot.selScale) },
                            modifier = Modifier.weight(1f)
                        )
                        NumericAxisField(
                            "S", Color(0xFFA78BFA), snapshot.selScale, 0.1f,
                            onCommit = { onTransformChange(snapshot.selX, snapshot.selY, snapshot.selZ, snapshot.selRot, it.coerceAtLeast(0.05f)) },
                            modifier = Modifier.weight(1f)
                        )
                    }
                }
            }
        }

        // Components Header
        item(key = "comp_hdr") {
            Row(
                modifier = Modifier.fillMaxWidth().padding(top = 2.dp),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Text("COMPONENTS (${components.size})", color = RubyColors.TextMuted, fontSize = 10.sp, fontWeight = FontWeight.Bold)
                RubyActionButton("+ Component", primary = true, onClick = { showAddComp = true })
            }
        }

        // Component cards backed by FileRift schema introspection
        items(components, key = { "${it.index}:${it.id}:${it.className}" }) { comp ->
            val expanded = expandedIds[comp.id] ?: (components.size <= 3)
            Surface(
                color = RubyColors.Background,
                shape = RoundedCornerShape(8.dp),
                border = BorderStroke(1.dp, RubyColors.Border)
            ) {
                Column(modifier = Modifier.fillMaxWidth()) {
                    Row(
                        modifier = Modifier
                            .fillMaxWidth()
                            .clickable { expandedIds[comp.id] = !expanded }
                            .padding(horizontal = 10.dp, vertical = 8.dp),
                        verticalAlignment = Alignment.CenterVertically,
                        horizontalArrangement = Arrangement.spacedBy(6.dp)
                    ) {
                        Text(if (expanded) "▾" else "▸", color = RubyColors.TextSecondary, fontSize = 12.sp)
                        Column(modifier = Modifier.weight(1f)) {
                            Text(
                                comp.displayName + if (comp.label.isNotEmpty()) " (${comp.label})" else "",
                                color = RubyColors.TextPrimary,
                                fontSize = 12.sp,
                                fontWeight = FontWeight.SemiBold,
                                maxLines = 1,
                                overflow = TextOverflow.Ellipsis
                            )
                            Text(
                                "#${comp.id}" + if (comp.parentId != 0) " ← #${comp.parentId}" else "",
                                color = RubyColors.TextMuted,
                                fontSize = 10.sp,
                                fontFamily = FontFamily.Monospace
                            )
                        }
                        if (comp.hooks.isNotEmpty()) {
                            RubyChip("λ ${comp.hooks.size}", accent = RubyColors.Success)
                        }
                        Text(
                            "×",
                            color = RubyColors.Error,
                            fontSize = 15.sp,
                            fontWeight = FontWeight.Bold,
                            modifier = Modifier
                                .clip(RoundedCornerShape(4.dp))
                                .clickable { onRemoveComponent(comp.index) }
                                .padding(horizontal = 6.dp, vertical = 1.dp)
                        )
                    }

                    if (expanded) {
                        HorizontalDivider(color = RubyColors.Border)
                        Column(
                            modifier = Modifier.padding(10.dp),
                            verticalArrangement = Arrangement.spacedBy(7.dp)
                        ) {
                            comp.fields.take(24).forEach { field ->
                                ComponentFieldRow(
                                    field = field,
                                    onCommit = { v -> onSetField(comp.index, field, v) }
                                )
                            }
                            if (comp.fields.size > 24) {
                                Text(
                                    "${comp.fields.size - 24} more fields — edit full text in FileRift Source.",
                                    color = RubyColors.TextMuted,
                                    fontSize = 10.sp
                                )
                            }
                            if (comp.hooks.isNotEmpty()) {
                                HorizontalDivider(color = RubyColors.Border)
                                Text("LUA HOOKS", color = RubyColors.TextMuted, fontSize = 10.sp, fontWeight = FontWeight.Bold)
                                comp.hooks.forEach { hook ->
                                    Row(
                                        modifier = Modifier
                                            .fillMaxWidth()
                                            .clip(RoundedCornerShape(6.dp))
                                            .background(RubyColors.Success.copy(alpha = 0.1f))
                                            .border(1.dp, RubyColors.Success.copy(alpha = 0.35f), RoundedCornerShape(6.dp))
                                            .clickable { activeHook = comp.index to hook }
                                            .padding(horizontal = 8.dp, vertical = 6.dp),
                                        horizontalArrangement = Arrangement.SpaceBetween,
                                        verticalAlignment = Alignment.CenterVertically
                                    ) {
                                        Text("λ ${hook.label}", color = RubyColors.Success, fontSize = 12.sp, fontFamily = FontFamily.Monospace)
                                        Text(if (hook.bytecodeOnly) "bytecode" else "Edit →", color = RubyColors.TextSecondary, fontSize = 11.sp)
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if (showRename) {
        TextPromptDialog(
            title = "Rename Object",
            initialValue = snapshot.selName,
            placeholder = "Object identifier",
            onDismiss = { showRename = false },
            onConfirm = { showRename = false; onRename(it) }
        )
    }

    if (showAddComp) {
        AddComponentDialog(
            classes = componentClasses,
            onDismiss = { showAddComp = false },
            onPick = { cls -> showAddComp = false; onAddComponent(cls) }
        )
    }

    activeHook?.let { (compIdx, hook) ->
        LuaHookEditorDialog(
            hook = hook,
            onDismiss = { activeHook = null },
            onSave = { src -> onSetLuaHook(compIdx, hook, src, false); activeHook = null },
            onClear = { onSetLuaHook(compIdx, hook, "", true); activeHook = null }
        )
    }
}

@Composable
private fun ComponentFieldRow(field: ComponentFieldInfo, onCommit: (String?) -> Unit) {
    var draft by remember(field.value, field.name) { mutableStateOf(field.value) }
    var showChoices by remember { mutableStateOf(false) }

    Row(
        modifier = Modifier.fillMaxWidth(),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(8.dp)
    ) {
        Column(modifier = Modifier.weight(0.42f)) {
            Text(
                field.label,
                color = if (field.authored) RubyColors.TextPrimary else RubyColors.TextSecondary,
                fontSize = 11.sp,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis
            )
            if (field.section.isNotEmpty() || field.componentRef) {
                Text(
                    buildString {
                        if (field.section.isNotEmpty()) append(field.section)
                        if (field.componentRef) {
                            if (isNotEmpty()) append(" · ")
                            append("ref")
                        }
                    },
                    color = RubyColors.TextMuted,
                    fontSize = 9.sp,
                    maxLines = 1
                )
            }
        }

        if (field.choices.isNotEmpty()) {
            Box(modifier = Modifier.weight(0.58f)) {
                RubyActionButton(
                    label = field.value.ifEmpty { "—" },
                    onClick = { showChoices = true },
                    modifier = Modifier.fillMaxWidth()
                )
                DropdownMenu(
                    expanded = showChoices,
                    onDismissRequest = { showChoices = false },
                    modifier = Modifier.background(RubyColors.SurfaceElevated)
                ) {
                    field.choices.forEach { choice ->
                        DropdownMenuItem(
                            text = { Text(choice, color = RubyColors.TextPrimary, fontSize = 12.sp) },
                            onClick = {
                                showChoices = false
                                onCommit(choice)
                            }
                        )
                    }
                }
            }
        } else {
            CompactTextField(
                value = draft,
                onValueChange = { draft = it },
                placeholder = if (field.authored) "" else "default",
                monospace = true,
                modifier = Modifier.weight(0.58f),
                onDone = {
                    val v = draft.trim()
                    onCommit(v.ifEmpty { null })
                }
            )
        }
    }
}

// ---------------------------------------------------------------------------
// 3. ASSETS PANEL (Bounded LRU thumbnails + place .glb/.pod/.scl + new scene)
// ---------------------------------------------------------------------------

@Composable
fun AssetsPanel(
    assets: List<AssetEntry>,
    onRefresh: () -> Unit,
    onOpenScene: (String) -> Unit,
    onCreateScene: (name: String, type: Int) -> Unit,
    onPlaceModel: (String) -> Unit,
    onInspectScl: (AssetEntry) -> Unit,
    loadThumbnail: suspend (String) -> Bitmap?
) {
    var search by remember { mutableStateOf("") }
    var filter by remember { mutableStateOf<AssetKind?>(null) }
    var showNewScene by remember { mutableStateOf(false) }
    var editingTextFile by remember { mutableStateOf<java.io.File?>(null) }
    var previewImageFile by remember { mutableStateOf<java.io.File?>(null) }

    val filtered = remember(assets, search, filter) {
        assets.filter { a ->
            (filter == null || a.kind == filter) &&
                (search.isBlank() || a.name.contains(search, true) || a.relativePath.contains(search, true))
        }
    }

    Column(modifier = Modifier.fillMaxSize().padding(8.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
        Row(horizontalArrangement = Arrangement.spacedBy(6.dp), verticalAlignment = Alignment.CenterVertically) {
            CompactTextField(
                value = search,
                onValueChange = { search = it },
                placeholder = "Search assets (${assets.size})…",
                modifier = Modifier.weight(1f)
            )
            RubyActionButton("+ Scene", primary = true, onClick = { showNewScene = true })
            RubyActionButton("↻", onClick = onRefresh)
        }

        Row(
            modifier = Modifier.horizontalScroll(rememberScrollState()),
            horizontalArrangement = Arrangement.spacedBy(5.dp)
        ) {
            RubyChip("All", selected = filter == null, onClick = { filter = null })
            listOf(AssetKind.Scene, AssetKind.Library, AssetKind.Model, AssetKind.Texture, AssetKind.Script).forEach { k ->
                RubyChip(k.label, selected = filter == k, onClick = { filter = if (filter == k) null else k })
            }
        }

        if (filtered.isEmpty()) {
            Box(modifier = Modifier.fillMaxSize(), contentAlignment = Alignment.Center) {
                Text(
                    "No matching assets. Use the Files tab or Project Hub to browse phone storage and link your Swordigo resources folder.",
                    color = RubyColors.TextMuted,
                    fontSize = 12.sp,
                    modifier = Modifier.padding(16.dp)
                )
            }
        } else {
            LazyColumn(modifier = Modifier.fillMaxSize(), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                items(filtered, key = { it.absolutePath }) { asset ->
                    AssetRow(
                        asset = asset,
                        loadThumbnail = loadThumbnail,
                        onClick = {
                            val f = java.io.File(asset.absolutePath)
                            when {
                                asset.kind == AssetKind.Scene -> onOpenScene(asset.absolutePath)
                                asset.kind == AssetKind.Library -> onInspectScl(asset)
                                asset.kind == AssetKind.Model -> onPlaceModel(asset.name)
                                `in`.aevora.rubylight.data.FileManagerOps.isImagePreviewable(f.extension) -> previewImageFile = f
                                `in`.aevora.rubylight.data.FileManagerOps.isTextEditable(f.extension) -> editingTextFile = f
                                else -> {}
                            }
                        }
                    )
                }
            }
        }
    }

    if (showNewScene) {
        TextPromptDialog(
            title = "Create Blank Scene",
            initialValue = "level_01",
            placeholder = "scene_name",
            confirmLabel = "Create",
            onDismiss = { showNewScene = false },
            onConfirm = { name ->
                showNewScene = false
                onCreateScene(name, 1)
            }
        )
    }

    editingTextFile?.let { f ->
        TextFileEditorDialog(
            file = f,
            onDismiss = { editingTextFile = null },
            onSaved = { onRefresh() }
        )
    }

    previewImageFile?.let { f ->
        ImagePreviewDialog(
            file = f,
            onDismiss = { previewImageFile = null }
        )
    }
}

@Composable
private fun AssetRow(
    asset: AssetEntry,
    loadThumbnail: suspend (String) -> Bitmap?,
    onClick: () -> Unit
) {
    var thumb by remember(asset.absolutePath) { mutableStateOf<Bitmap?>(null) }
    LaunchedEffect(asset.absolutePath) {
        if (asset.kind == AssetKind.Texture) {
            thumb = loadThumbnail(asset.absolutePath)
        }
    }

    val badgeColor = when (asset.kind) {
        AssetKind.Scene -> RubyColors.RubyLight
        AssetKind.Library -> Color(0xFFF472B6)
        AssetKind.Model -> RubyColors.Info
        AssetKind.Texture -> RubyColors.Success
        AssetKind.Audio -> RubyColors.Warning
        AssetKind.Script -> Color(0xFFA78BFA)
        AssetKind.Other -> RubyColors.TextMuted
    }

    Row(
        modifier = Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(6.dp))
            .background(RubyColors.Background)
            .border(1.dp, RubyColors.Border, RoundedCornerShape(6.dp))
            .clickable(onClick = onClick)
            .padding(horizontal = 8.dp, vertical = 6.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(8.dp)
    ) {
        if (thumb != null) {
            Image(
                bitmap = thumb!!.asImageBitmap(),
                contentDescription = asset.name,
                contentScale = ContentScale.Crop,
                modifier = Modifier.size(30.dp).clip(RoundedCornerShape(4.dp)).border(1.dp, RubyColors.Border, RoundedCornerShape(4.dp))
            )
        } else {
            Box(
                modifier = Modifier
                    .width(44.dp)
                    .clip(RoundedCornerShape(4.dp))
                    .background(badgeColor.copy(alpha = 0.14f))
                    .padding(vertical = 4.dp),
                contentAlignment = Alignment.Center
            ) {
                Text(asset.kind.label, color = badgeColor, fontSize = 9.sp, fontWeight = FontWeight.Bold)
            }
        }
        Column(modifier = Modifier.weight(1f)) {
            Text(asset.name, color = RubyColors.TextPrimary, fontSize = 12.sp, maxLines = 1, overflow = TextOverflow.Ellipsis)
            Text(
                (if (asset.isFromResources) "res/" else "") + asset.relativePath,
                color = RubyColors.TextMuted,
                fontSize = 10.sp,
                fontFamily = FontFamily.Monospace,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis
            )
        }
        val fExt = java.io.File(asset.absolutePath).extension
        val actionText = when {
            asset.kind == AssetKind.Scene -> "Open"
            asset.kind == AssetKind.Library -> "Browse"
            asset.kind == AssetKind.Model -> "Place"
            `in`.aevora.rubylight.data.FileManagerOps.isImagePreviewable(fExt) -> "View"
            `in`.aevora.rubylight.data.FileManagerOps.isTextEditable(fExt) -> "Edit"
            else -> null
        }
        if (actionText != null) {
            Text(
                actionText,
                color = RubyColors.Info,
                fontSize = 11.sp,
                fontWeight = FontWeight.Medium
            )
        }
    }
}

// ---------------------------------------------------------------------------
// 4. CONSOLE & DIAGNOSTICS PANEL (Stats + Log Ring + Live Simulation Lua)
// ---------------------------------------------------------------------------

@Composable
fun ConsolePanel(
    snapshot: EngineSnapshot,
    sceneMeta: SceneMetaInfo,
    logs: List<LogEntry>,
    onEvalLua: (String) -> Unit,
    onClear: () -> Unit
) {
    var levelFilter by remember { mutableIntStateOf(-1) } // -1=all
    var luaInput by remember { mutableStateOf("") }
    val clipboard = LocalClipboardManager.current

    val filtered = remember(logs, levelFilter) {
        if (levelFilter < 0) logs else logs.filter { it.level == levelFilter }
    }

    Column(modifier = Modifier.fillMaxSize().padding(8.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
        // Real engine stats readout
        Surface(
            color = RubyColors.Background,
            shape = RoundedCornerShape(8.dp),
            border = BorderStroke(1.dp, RubyColors.Border)
        ) {
            Row(
                modifier = Modifier.fillMaxWidth().padding(horizontal = 10.dp, vertical = 7.dp),
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Column {
                    Text(snapshot.backend, color = RubyColors.RubyLight, fontSize = 11.sp, fontWeight = FontWeight.SemiBold)
                    Text(
                        "${snapshot.surfaceW}×${snapshot.surfaceH} · ${snapshot.objectCount} objs · ${sceneMeta.imports.size} scl",
                        color = RubyColors.TextMuted,
                        fontSize = 10.sp,
                        fontFamily = FontFamily.Monospace
                    )
                }
                Column(horizontalAlignment = Alignment.End) {
                    Text(
                        "%.1f FPS".format(snapshot.fps),
                        color = RubyColors.Success,
                        fontSize = 11.sp,
                        fontWeight = FontWeight.Bold,
                        fontFamily = FontFamily.Monospace
                    )
                    Text(
                        "%.1f ms".format(snapshot.frameMs),
                        color = RubyColors.TextMuted,
                        fontSize = 10.sp,
                        fontFamily = FontFamily.Monospace
                    )
                }
            }
        }

        // Filter row
        Row(horizontalArrangement = Arrangement.spacedBy(5.dp), verticalAlignment = Alignment.CenterVertically) {
            RubyChip("All", selected = levelFilter == -1, onClick = { levelFilter = -1 })
            RubyChip("Info", selected = levelFilter == 0, accent = RubyColors.Info, onClick = { levelFilter = 0 })
            RubyChip("Warn", selected = levelFilter == 1, accent = RubyColors.Warning, onClick = { levelFilter = 1 })
            RubyChip("Err", selected = levelFilter == 2, accent = RubyColors.Error, onClick = { levelFilter = 2 })
            Spacer(Modifier.weight(1f))
            RubyActionButton("Copy", onClick = {
                clipboard.setText(AnnotatedString(filtered.joinToString("\n") { it.message }))
            })
            RubyActionButton("Clear", onClick = onClear)
        }

        // Live console Lua input
        Row(horizontalArrangement = Arrangement.spacedBy(6.dp), verticalAlignment = Alignment.CenterVertically) {
            CompactTextField(
                value = luaInput,
                onValueChange = { luaInput = it },
                placeholder = "Eval Lua (sim)…",
                monospace = true,
                modifier = Modifier.weight(1f),
                onDone = {
                    if (luaInput.isNotBlank()) {
                        onEvalLua(luaInput)
                        luaInput = ""
                    }
                }
            )
            RubyActionButton("Run", primary = true, enabled = luaInput.isNotBlank(), onClick = {
                onEvalLua(luaInput)
                luaInput = ""
            })
        }

        LazyColumn(
            modifier = Modifier
                .weight(1f)
                .fillMaxWidth()
                .clip(RoundedCornerShape(6.dp))
                .background(RubyColors.Background)
                .border(1.dp, RubyColors.Border, RoundedCornerShape(6.dp))
                .padding(6.dp),
            verticalArrangement = Arrangement.spacedBy(3.dp)
        ) {
            items(filtered, key = { it.seq }) { entry ->
                val color = when (entry.level) {
                    2 -> RubyColors.Error
                    1 -> RubyColors.Warning
                    else -> RubyColors.TextSecondary
                }
                Text(
                    text = entry.message,
                    color = color,
                    fontSize = 11.sp,
                    fontFamily = FontFamily.Monospace
                )
            }
        }
    }
}
