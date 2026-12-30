package `in`.aevora.rubylight.ui.screens

import android.graphics.Bitmap
import android.os.Environment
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
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.AnnotatedString
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import `in`.aevora.rubylight.data.FileClipboard
import `in`.aevora.rubylight.data.FileEntry
import `in`.aevora.rubylight.data.FileManagerOps
import `in`.aevora.rubylight.data.FileSortMode
import `in`.aevora.rubylight.ui.components.CompactTextField
import `in`.aevora.rubylight.ui.components.RubyActionButton
import `in`.aevora.rubylight.ui.components.RubyChip
import `in`.aevora.rubylight.ui.components.TextPromptDialog
import `in`.aevora.rubylight.ui.theme.RubyColors
import kotlinx.coroutines.launch
import java.io.File
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

/**
 * Full ZArchiver-style built-in File Manager for Ruby Light.
 * Browse device storage (/storage/emulated/0), workspaces, and resources directly in place.
 * Supports create/rename/copy/move/delete, ZIP/APK extract & compress, inline text/code editing,
 * image preview, FileProvider share/open-with, and direct .scene / .scl / project opening.
 */
@OptIn(ExperimentalFoundationApi::class)
@Composable
fun FileManagerScreen(
    initialDir: File,
    activeProjectRoot: String?,
    workspacesDir: File,
    resourcesDir: File,
    hasStoragePermission: Boolean,
    onRequestStoragePermission: () -> Unit,
    onOpenSceneFile: (File) -> Unit,
    onOpenFolderAsProject: (File) -> Unit,
    onLinkResourcesDir: (File) -> Unit,
    onInspectSclFile: (File) -> Unit,
    onNotify: (String) -> Unit,
    onBack: (() -> Unit)? = null
) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    val clipboardManager = LocalClipboardManager.current

    var currentDir by remember(initialDir.absolutePath) { mutableStateOf(initialDir) }
    var entries by remember { mutableStateOf<List<FileEntry>>(emptyList()) }
    var loadError by remember { mutableStateOf<String?>(null) }
    var isLoading by remember { mutableStateOf(false) }
    var search by remember { mutableStateOf("") }
    var sortMode by remember { mutableStateOf(FileSortMode.Name) }
    var showHidden by remember { mutableStateOf(false) }
    var refreshTick by remember { mutableIntStateOf(0) }
    var fileClipboard by remember { mutableStateOf<FileClipboard?>(null) }

    var contextTarget by remember { mutableStateOf<FileEntry?>(null) }
    var renameTarget by remember { mutableStateOf<FileEntry?>(null) }
    var deleteTarget by remember { mutableStateOf<FileEntry?>(null) }
    var showNewFolder by remember { mutableStateOf(false) }
    var showNewFile by remember { mutableStateOf(false) }
    var textEditorTarget by remember { mutableStateOf<File?>(null) }
    var imagePreviewTarget by remember { mutableStateOf<File?>(null) }
    var propsTarget by remember { mutableStateOf<FileEntry?>(null) }

    LaunchedEffect(currentDir.absolutePath, sortMode, showHidden, refreshTick, hasStoragePermission) {
        isLoading = true
        loadError = null
        val res = FileManagerOps.listDirectory(currentDir, sortMode, showHidden)
        res.onSuccess { entries = it }
            .onFailure {
                entries = emptyList()
                loadError = it.message ?: "Unable to open folder"
            }
        isLoading = false
    }

    val filtered = remember(entries, search) {
        if (search.isBlank()) entries
        else entries.filter { it.name.contains(search, ignoreCase = true) }
    }

    val primaryStorage = remember { FileManagerOps.primaryStorageRoot() }
    val downloadDir = remember { Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOWNLOADS) }
    val docsDir = remember { Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOCUMENTS) }

    fun navigateTo(dir: File) {
        search = ""
        currentDir = dir
    }

    fun openEntry(entry: FileEntry) {
        val f = File(entry.path)
        if (entry.isDirectory) {
            navigateTo(f)
            return
        }
        when {
            entry.extension == "scene" -> onOpenSceneFile(f)
            entry.extension == "rbp" -> f.parentFile?.let { onOpenFolderAsProject(it) }
            entry.extension == "scl" -> onInspectSclFile(f)
            FileManagerOps.isTextEditable(entry.extension) -> textEditorTarget = f
            FileManagerOps.isImagePreviewable(entry.extension) -> imagePreviewTarget = f
            FileManagerOps.isArchive(entry.extension) -> contextTarget = entry
            else -> contextTarget = entry
        }
    }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .background(RubyColors.Background)
            .let { if (onBack != null) it.systemBarsPadding().imePadding() else it }
            .padding(horizontal = if (onBack != null) 12.dp else 8.dp, vertical = if (onBack != null) 10.dp else 6.dp),
        verticalArrangement = Arrangement.spacedBy(6.dp)
    ) {
        // Header (standalone mode has Back button + title)
        if (onBack != null) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                RubyActionButton("←", onClick = onBack)
                Column(modifier = Modifier.weight(1f)) {
                    Text("File Manager", color = RubyColors.TextPrimary, fontSize = 16.sp, fontWeight = FontWeight.Bold)
                    Text(
                        if (hasStoragePermission) "All Files Access enabled" else "App storage only — grant permission below",
                        color = if (hasStoragePermission) RubyColors.Success else RubyColors.Warning,
                        fontSize = 11.sp
                    )
                }
                RubyActionButton("↻", onClick = { refreshTick++ })
            }
        }

        // Permission banner when MANAGE_EXTERNAL_STORAGE / legacy storage is missing
        if (!hasStoragePermission) {
            Surface(
                color = RubyColors.Warning.copy(alpha = 0.12f),
                shape = RoundedCornerShape(8.dp),
                border = BorderStroke(1.dp, RubyColors.Warning.copy(alpha = 0.5f)),
                modifier = Modifier.fillMaxWidth()
            ) {
                Row(
                    modifier = Modifier.padding(horizontal = 10.dp, vertical = 8.dp),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    Text(
                        "Grant All Files Access to browse & edit files directly on your phone (Downloads, Swordigo mods, SD).",
                        color = RubyColors.TextPrimary,
                        fontSize = 11.sp,
                        modifier = Modifier.weight(1f)
                    )
                    RubyActionButton("Grant", primary = true, onClick = onRequestStoragePermission)
                }
            }
        }

        // Quick-jump storage shortcuts
        Row(
            modifier = Modifier.fillMaxWidth().horizontalScroll(rememberScrollState()),
            horizontalArrangement = Arrangement.spacedBy(5.dp)
        ) {
            RubyChip(
                text = "Internal",
                selected = currentDir.absolutePath == primaryStorage.absolutePath,
                onClick = { navigateTo(primaryStorage) }
            )
            RubyChip(
                text = "Download",
                selected = currentDir.absolutePath == downloadDir.absolutePath,
                onClick = { navigateTo(downloadDir) }
            )
            RubyChip(
                text = "Documents",
                selected = currentDir.absolutePath == docsDir.absolutePath,
                onClick = { navigateTo(docsDir) }
            )
            if (!activeProjectRoot.isNullOrBlank()) {
                RubyChip(
                    text = "Project",
                    selected = currentDir.absolutePath == activeProjectRoot,
                    accent = RubyColors.Info,
                    onClick = { navigateTo(File(activeProjectRoot)) }
                )
            }
            RubyChip(
                text = "Workspaces",
                selected = currentDir.absolutePath == workspacesDir.absolutePath,
                onClick = { navigateTo(workspacesDir) }
            )
            RubyChip(
                text = "Resources",
                selected = currentDir.absolutePath == resourcesDir.absolutePath,
                onClick = { navigateTo(resourcesDir) }
            )
        }

        // Path bar + Up button
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .clip(RoundedCornerShape(6.dp))
                .background(RubyColors.Surface)
                .border(1.dp, RubyColors.Border, RoundedCornerShape(6.dp))
                .padding(horizontal = 6.dp, vertical = 5.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(6.dp)
        ) {
            val parent = currentDir.parentFile
            RubyActionButton(
                "↑",
                enabled = parent != null,
                onClick = { parent?.let { navigateTo(it) } }
            )
            Text(
                text = currentDir.absolutePath,
                color = RubyColors.TextSecondary,
                fontSize = 11.sp,
                fontFamily = FontFamily.Monospace,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
                modifier = Modifier
                    .weight(1f)
                    .clickable {
                        clipboardManager.setText(AnnotatedString(currentDir.absolutePath))
                        onNotify("Copied path")
                    }
            )
            RubyChip(
                text = sortMode.label,
                onClick = {
                    val vals = FileSortMode.entries
                    sortMode = vals[(vals.indexOf(sortMode) + 1) % vals.size]
                }
            )
            RubyChip(
                text = if (showHidden) ".on" else ".off",
                selected = showHidden,
                onClick = { showHidden = !showHidden }
            )
        }

        // Search & create toolbar
        Row(
            modifier = Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(5.dp)
        ) {
            CompactTextField(
                value = search,
                onValueChange = { search = it },
                placeholder = "Filter ${entries.size} items…",
                modifier = Modifier.weight(1f)
            )
            RubyActionButton("+ Dir", onClick = { showNewFolder = true })
            RubyActionButton("+ File", primary = true, onClick = { showNewFile = true })
            if (onBack == null) {
                RubyActionButton("↻", onClick = { refreshTick++ })
            }
        }

        // Pending Copy/Cut clipboard bar
        fileClipboard?.let { clip ->
            Surface(
                color = RubyColors.Info.copy(alpha = 0.14f),
                shape = RoundedCornerShape(6.dp),
                border = BorderStroke(1.dp, RubyColors.Info.copy(alpha = 0.5f)),
                modifier = Modifier.fillMaxWidth()
            ) {
                Row(
                    modifier = Modifier.padding(horizontal = 8.dp, vertical = 6.dp),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(6.dp)
                ) {
                    Text(
                        "${if (clip.isCut) "MOVE" else "COPY"}: ${clip.paths.joinToString { File(it).name }}",
                        color = RubyColors.TextPrimary,
                        fontSize = 11.sp,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis,
                        modifier = Modifier.weight(1f)
                    )
                    RubyActionButton("Paste", primary = true, onClick = {
                        scope.launch {
                            FileManagerOps.copyOrMove(clip.paths, currentDir, clip.isCut)
                                .onSuccess { n ->
                                    onNotify("${if (clip.isCut) "Moved" else "Copied"} $n item(s)")
                                    fileClipboard = null
                                    refreshTick++
                                }
                                .onFailure { onNotify("Failed: ${it.message}") }
                        }
                    })
                    RubyActionButton("✕", onClick = { fileClipboard = null })
                }
            }
        }

        // Folder listing
        when {
            isLoading -> {
                Box(modifier = Modifier.weight(1f).fillMaxWidth(), contentAlignment = Alignment.Center) {
                    Text("Loading…", color = RubyColors.TextMuted, fontSize = 12.sp)
                }
            }
            loadError != null -> {
                Column(
                    modifier = Modifier.weight(1f).fillMaxWidth().padding(20.dp),
                    verticalArrangement = Arrangement.spacedBy(10.dp, Alignment.CenterVertically),
                    horizontalAlignment = Alignment.CenterHorizontally
                ) {
                    Text(loadError!!, color = RubyColors.Error, fontSize = 12.sp)
                    if (!hasStoragePermission) {
                        RubyActionButton("Grant All Files Access", primary = true, onClick = onRequestStoragePermission)
                    }
                    RubyActionButton("Go to Workspaces", onClick = { navigateTo(workspacesDir) })
                }
            }
            filtered.isEmpty() -> {
                Box(modifier = Modifier.weight(1f).fillMaxWidth(), contentAlignment = Alignment.Center) {
                    Text(
                        if (entries.isEmpty()) "Empty folder" else "No matching files",
                        color = RubyColors.TextMuted,
                        fontSize = 12.sp
                    )
                }
            }
            else -> {
                LazyColumn(
                    modifier = Modifier.weight(1f).fillMaxWidth(),
                    verticalArrangement = Arrangement.spacedBy(3.dp)
                ) {
                    items(filtered, key = { it.path }) { item ->
                        FileRow(
                            entry = item,
                            onClick = { openEntry(item) },
                            onLongClick = { contextTarget = item },
                            onMoreClick = { contextTarget = item }
                        )
                    }
                }
            }
        }
    }

    // Context action modal
    contextTarget?.let { target ->
        val file = File(target.path)
        AlertDialog(
            onDismissRequest = { contextTarget = null },
            containerColor = RubyColors.Surface,
            title = {
                Text(
                    target.name,
                    color = RubyColors.TextPrimary,
                    fontSize = 14.sp,
                    fontWeight = FontWeight.SemiBold,
                    maxLines = 2,
                    overflow = TextOverflow.Ellipsis
                )
            },
            text = {
                Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                    if (target.isDirectory) {
                        RubyActionButton("Open Folder", primary = true, modifier = Modifier.fillMaxWidth(), onClick = {
                            contextTarget = null; navigateTo(file)
                        })
                        RubyActionButton("Open as Project (In Place)", modifier = Modifier.fillMaxWidth(), onClick = {
                            contextTarget = null; onOpenFolderAsProject(file)
                        })
                        RubyActionButton("Link as Resources (In Place)", modifier = Modifier.fillMaxWidth(), onClick = {
                            contextTarget = null; onLinkResourcesDir(file)
                        })
                    } else {
                        if (target.extension == "scene") {
                            RubyActionButton("Open in ReCaver Editor", primary = true, modifier = Modifier.fillMaxWidth(), onClick = {
                                contextTarget = null; onOpenSceneFile(file)
                            })
                        }
                        if (target.extension == "scl") {
                            RubyActionButton("Browse .scl Templates", primary = true, modifier = Modifier.fillMaxWidth(), onClick = {
                                contextTarget = null; onInspectSclFile(file)
                            })
                        }
                        if (FileManagerOps.isTextEditable(target.extension)) {
                            RubyActionButton("Edit Text / Code", primary = true, modifier = Modifier.fillMaxWidth(), onClick = {
                                contextTarget = null; textEditorTarget = file
                            })
                        }
                        if (FileManagerOps.isImagePreviewable(target.extension)) {
                            RubyActionButton("Preview Image", primary = true, modifier = Modifier.fillMaxWidth(), onClick = {
                                contextTarget = null; imagePreviewTarget = file
                            })
                        }
                        if (FileManagerOps.isArchive(target.extension)) {
                            RubyActionButton("Extract Here", primary = true, modifier = Modifier.fillMaxWidth(), onClick = {
                                contextTarget = null
                                val dest = File(currentDir, file.nameWithoutExtension)
                                scope.launch {
                                    FileManagerOps.extractArchive(file, dest)
                                        .onSuccess { n ->
                                            onNotify("Extracted $n file(s) to ${dest.name}/")
                                            refreshTick++
                                        }
                                        .onFailure { onNotify("Extract failed: ${it.message}") }
                                }
                            })
                        }
                        RubyActionButton("Open With…", modifier = Modifier.fillMaxWidth(), onClick = {
                            contextTarget = null
                            FileManagerOps.openWithExternal(context, file)
                                .onFailure { onNotify("Open failed: ${it.message}") }
                        })
                        RubyActionButton("Share…", modifier = Modifier.fillMaxWidth(), onClick = {
                            contextTarget = null
                            FileManagerOps.shareFile(context, file)
                                .onFailure { onNotify("Share failed: ${it.message}") }
                        })
                    }

                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        RubyActionButton("Copy", modifier = Modifier.weight(1f), onClick = {
                            contextTarget = null
                            fileClipboard = FileClipboard(listOf(target.path), isCut = false)
                        })
                        RubyActionButton("Move", modifier = Modifier.weight(1f), onClick = {
                            contextTarget = null
                            fileClipboard = FileClipboard(listOf(target.path), isCut = true)
                        })
                        RubyActionButton("Rename", modifier = Modifier.weight(1f), onClick = {
                            contextTarget = null; renameTarget = target
                        })
                    }

                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        RubyActionButton("ZIP", modifier = Modifier.weight(1f), onClick = {
                            contextTarget = null
                            val outZip = File(currentDir, "${file.name}.zip")
                            scope.launch {
                                FileManagerOps.compressToZip(file, outZip)
                                    .onSuccess { n ->
                                        onNotify("Created ${outZip.name} ($n file(s))")
                                        refreshTick++
                                    }
                                    .onFailure { onNotify("ZIP failed: ${it.message}") }
                            }
                        })
                        RubyActionButton("Copy Path", modifier = Modifier.weight(1f), onClick = {
                            contextTarget = null
                            clipboardManager.setText(AnnotatedString(target.path))
                            onNotify("Copied path")
                        })
                        RubyActionButton("Info", modifier = Modifier.weight(1f), onClick = {
                            contextTarget = null; propsTarget = target
                        })
                    }

                    RubyActionButton("Delete", danger = true, modifier = Modifier.fillMaxWidth(), onClick = {
                        contextTarget = null; deleteTarget = target
                    })
                }
            },
            confirmButton = { RubyActionButton("Close", onClick = { contextTarget = null }) }
        )
    }

    if (showNewFolder) {
        TextPromptDialog(
            title = "New Folder",
            initialValue = "new_folder",
            placeholder = "Folder name",
            confirmLabel = "Create",
            onDismiss = { showNewFolder = false },
            onConfirm = { name ->
                showNewFolder = false
                scope.launch {
                    FileManagerOps.createDirectory(currentDir, name)
                        .onSuccess { onNotify("Created ${it.name}/"); refreshTick++ }
                        .onFailure { onNotify("Error: ${it.message}") }
                }
            }
        )
    }

    if (showNewFile) {
        TextPromptDialog(
            title = "New File",
            initialValue = "script.lua",
            placeholder = "filename.lua / .rift / .txt",
            confirmLabel = "Create",
            onDismiss = { showNewFile = false },
            onConfirm = { name ->
                showNewFile = false
                scope.launch {
                    FileManagerOps.createFile(currentDir, name)
                        .onSuccess {
                            onNotify("Created ${it.name}")
                            refreshTick++
                            if (FileManagerOps.isTextEditable(it.extension)) {
                                textEditorTarget = it
                            }
                        }
                        .onFailure { onNotify("Error: ${it.message}") }
                }
            }
        )
    }

    renameTarget?.let { target ->
        TextPromptDialog(
            title = "Rename",
            initialValue = target.name,
            placeholder = "New name",
            onDismiss = { renameTarget = null },
            onConfirm = { newName ->
                renameTarget = null
                scope.launch {
                    FileManagerOps.renameEntry(File(target.path), newName)
                        .onSuccess { onNotify("Renamed to ${it.name}"); refreshTick++ }
                        .onFailure { onNotify("Rename failed: ${it.message}") }
                }
            }
        )
    }

    deleteTarget?.let { target ->
        AlertDialog(
            onDismissRequest = { deleteTarget = null },
            containerColor = RubyColors.Surface,
            title = { Text("Delete ${if (target.isDirectory) "Folder" else "File"}?", color = RubyColors.TextPrimary, fontSize = 15.sp, fontWeight = FontWeight.SemiBold) },
            text = {
                Text(
                    "Permanently delete '${target.name}'?${if (target.isDirectory) " All contents inside will be deleted." else ""}",
                    color = RubyColors.TextSecondary,
                    fontSize = 12.sp
                )
            },
            dismissButton = { RubyActionButton("Cancel", onClick = { deleteTarget = null }) },
            confirmButton = {
                RubyActionButton("Delete", danger = true, onClick = {
                    val f = File(target.path)
                    deleteTarget = null
                    scope.launch {
                        FileManagerOps.deleteEntry(f)
                            .onSuccess { onNotify("Deleted ${target.name}"); refreshTick++ }
                            .onFailure { onNotify("Delete failed: ${it.message}") }
                    }
                })
            }
        )
    }

    propsTarget?.let { target ->
        val fmt = remember { SimpleDateFormat("yyyy-MM-dd HH:mm:ss", Locale.US) }
        AlertDialog(
            onDismissRequest = { propsTarget = null },
            containerColor = RubyColors.Surface,
            title = { Text("Properties", color = RubyColors.TextPrimary, fontSize = 15.sp, fontWeight = FontWeight.SemiBold) },
            text = {
                Column(verticalArrangement = Arrangement.spacedBy(4.dp)) {
                    Text("Name: ${target.name}", color = RubyColors.TextPrimary, fontSize = 12.sp)
                    Text("Type: ${if (target.isDirectory) "Folder" else target.extension.uppercase().ifEmpty { "File" }}", color = RubyColors.TextSecondary, fontSize = 12.sp)
                    Text(
                        if (target.isDirectory) "Items: ${if (target.childCount >= 0) target.childCount else "—"}"
                        else "Size: ${FileManagerOps.formatBytes(target.sizeBytes)} (${target.sizeBytes} B)",
                        color = RubyColors.TextSecondary,
                        fontSize = 12.sp
                    )
                    Text("Modified: ${fmt.format(Date(target.lastModifiedMs))}", color = RubyColors.TextSecondary, fontSize = 12.sp)
                    Text("Path: ${target.path}", color = RubyColors.TextMuted, fontSize = 11.sp, fontFamily = FontFamily.Monospace)
                }
            },
            confirmButton = { RubyActionButton("Close", onClick = { propsTarget = null }) }
        )
    }

    textEditorTarget?.let { file ->
        TextFileEditorDialog(
            file = file,
            onDismiss = { textEditorTarget = null },
            onSaved = {
                onNotify("Saved ${file.name}")
                refreshTick++
            }
        )
    }

    imagePreviewTarget?.let { file ->
        ImagePreviewDialog(
            file = file,
            onDismiss = { imagePreviewTarget = null }
        )
    }
}

@OptIn(ExperimentalFoundationApi::class)
@Composable
private fun FileRow(
    entry: FileEntry,
    onClick: () -> Unit,
    onLongClick: () -> Unit,
    onMoreClick: () -> Unit
) {
    val badge = when {
        entry.isDirectory -> "DIR"
        entry.extension == "scene" -> "SCN"
        entry.extension == "scl" -> "SCL"
        entry.extension == "rbp" -> "RBP"
        entry.extension == "lua" -> "LUA"
        entry.extension == "rift" -> "RFT"
        entry.extension in FileManagerOps.imageExtensions -> "IMG"
        entry.extension in FileManagerOps.archiveExtensions -> "ZIP"
        entry.extension in FileManagerOps.modelExtensions -> "3D"
        else -> entry.extension.take(3).uppercase(Locale.US).ifEmpty { "BIN" }
    }
    val badgeColor = when {
        entry.isDirectory -> RubyColors.Warning
        entry.extension == "scene" -> RubyColors.RubyLight
        entry.extension == "scl" -> Color(0xFFF472B6)
        entry.extension == "lua" || entry.extension == "rift" -> RubyColors.Success
        entry.extension in FileManagerOps.imageExtensions -> Color(0xFF38BDF8)
        entry.extension in FileManagerOps.archiveExtensions -> Color(0xFFA78BFA)
        entry.extension in FileManagerOps.modelExtensions -> RubyColors.Info
        else -> RubyColors.TextMuted
    }
    val fmt = remember { SimpleDateFormat("MMM d", Locale.US) }
    val meta = if (entry.isDirectory) {
        if (entry.childCount >= 0) "${entry.childCount} items · ${fmt.format(Date(entry.lastModifiedMs))}"
        else fmt.format(Date(entry.lastModifiedMs))
    } else {
        "${FileManagerOps.formatBytes(entry.sizeBytes)} · ${fmt.format(Date(entry.lastModifiedMs))}"
    }

    Row(
        modifier = Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(6.dp))
            .background(RubyColors.Surface)
            .border(1.dp, RubyColors.Border, RoundedCornerShape(6.dp))
            .combinedClickable(onClick = onClick, onLongClick = onLongClick)
            .padding(horizontal = 8.dp, vertical = 7.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(8.dp)
    ) {
        Box(
            modifier = Modifier
                .width(38.dp)
                .clip(RoundedCornerShape(4.dp))
                .background(badgeColor.copy(alpha = 0.16f))
                .padding(vertical = 4.dp),
            contentAlignment = Alignment.Center
        ) {
            Text(badge, color = badgeColor, fontSize = 9.sp, fontWeight = FontWeight.Bold)
        }
        Column(modifier = Modifier.weight(1f)) {
            Text(
                entry.name,
                color = RubyColors.TextPrimary,
                fontSize = 12.sp,
                fontWeight = if (entry.isDirectory) FontWeight.Medium else FontWeight.Normal,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis
            )
            Text(
                meta,
                color = RubyColors.TextMuted,
                fontSize = 10.sp,
                fontFamily = FontFamily.Monospace
            )
        }
        Text(
            "⋮",
            color = RubyColors.TextSecondary,
            fontSize = 16.sp,
            fontWeight = FontWeight.Bold,
            modifier = Modifier
                .clip(RoundedCornerShape(4.dp))
                .clickable(onClick = onMoreClick)
                .padding(horizontal = 8.dp, vertical = 2.dp)
        )
    }
}

@Composable
fun TextFileEditorDialog(
    file: File,
    onDismiss: () -> Unit,
    onSaved: () -> Unit
) {
    val scope = rememberCoroutineScope()
    var original by remember(file.absolutePath) { mutableStateOf("") }
    var text by remember(file.absolutePath) { mutableStateOf("") }
    var loading by remember(file.absolutePath) { mutableStateOf(true) }
    var error by remember(file.absolutePath) { mutableStateOf<String?>(null) }

    LaunchedEffect(file.absolutePath) {
        loading = true
        FileManagerOps.readText(file)
            .onSuccess { original = it; text = it }
            .onFailure { error = it.message ?: "Failed to read file" }
        loading = false
    }

    val dirty = text != original
    val lineCount = remember(text) { if (text.isEmpty()) 0 else text.count { it == '\n' } + 1 }

    AlertDialog(
        onDismissRequest = onDismiss,
        containerColor = RubyColors.Surface,
        title = {
            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                Text(
                    file.name,
                    color = RubyColors.TextPrimary,
                    fontSize = 14.sp,
                    fontWeight = FontWeight.SemiBold,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis,
                    modifier = Modifier.weight(1f)
                )
                if (dirty) Text("●", color = RubyColors.Warning, fontSize = 10.sp)
            }
        },
        text = {
            Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                when {
                    loading -> Text("Reading…", color = RubyColors.TextMuted, fontSize = 12.sp)
                    error != null -> Text(error!!, color = RubyColors.Error, fontSize = 12.sp)
                    else -> {
                        Text(
                            "$lineCount lines · ${text.length} chars",
                            color = RubyColors.TextMuted,
                            fontSize = 10.sp,
                            fontFamily = FontFamily.Monospace
                        )
                        CompactTextField(
                            value = text,
                            onValueChange = { text = it },
                            placeholder = "",
                            monospace = true,
                            singleLine = false,
                            modifier = Modifier.fillMaxWidth().height(320.dp)
                        )
                    }
                }
            }
        },
        dismissButton = {
            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                if (dirty) {
                    RubyActionButton("Revert", onClick = { text = original })
                }
                RubyActionButton("Close", onClick = onDismiss)
            }
        },
        confirmButton = {
            RubyActionButton(
                "Save",
                primary = true,
                enabled = !loading && error == null && dirty,
                onClick = {
                    scope.launch {
                        FileManagerOps.writeText(file, text)
                            .onSuccess {
                                original = text
                                onSaved()
                                onDismiss()
                            }
                            .onFailure { error = it.message ?: "Save failed" }
                    }
                }
            )
        }
    )
}

@Composable
fun ImagePreviewDialog(file: File, onDismiss: () -> Unit) {
    var bmp by remember(file.absolutePath) { mutableStateOf<Bitmap?>(null) }
    var dims by remember(file.absolutePath) { mutableStateOf<Pair<Int, Int>?>(null) }
    var done by remember(file.absolutePath) { mutableStateOf(false) }

    LaunchedEffect(file.absolutePath) {
        val result = FileManagerOps.decodePreviewBitmap(file)
        bmp = result?.first
        dims = result?.second
        done = true
    }

    AlertDialog(
        onDismissRequest = onDismiss,
        containerColor = RubyColors.Surface,
        title = { Text(file.name, color = RubyColors.TextPrimary, fontSize = 14.sp, fontWeight = FontWeight.SemiBold, maxLines = 1, overflow = TextOverflow.Ellipsis) },
        text = {
            Column(verticalArrangement = Arrangement.spacedBy(8.dp), horizontalAlignment = Alignment.CenterHorizontally) {
                if (bmp != null) {
                    Image(
                        bitmap = bmp!!.asImageBitmap(),
                        contentDescription = file.name,
                        contentScale = ContentScale.Fit,
                        modifier = Modifier
                            .fillMaxWidth()
                            .heightIn(min = 120.dp, max = 320.dp)
                            .clip(RoundedCornerShape(6.dp))
                            .background(RubyColors.Background)
                            .border(1.dp, RubyColors.Border, RoundedCornerShape(6.dp))
                    )
                    Text(
                        "${dims?.first}×${dims?.second} · ${FileManagerOps.formatBytes(file.length())}",
                        color = RubyColors.TextMuted,
                        fontSize = 11.sp,
                        fontFamily = FontFamily.Monospace
                    )
                } else if (!done) {
                    Text("Decoding image…", color = RubyColors.TextMuted, fontSize = 12.sp)
                } else {
                    Text("Unable to preview image", color = RubyColors.Error, fontSize = 12.sp)
                }
            }
        },
        confirmButton = { RubyActionButton("Close", onClick = onDismiss) }
    )
}
