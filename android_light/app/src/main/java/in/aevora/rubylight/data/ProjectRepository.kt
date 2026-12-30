package `in`.aevora.rubylight.data

import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.net.Uri
import android.util.LruCache
import androidx.documentfile.provider.DocumentFile
import `in`.aevora.rubylight.model.AssetEntry
import `in`.aevora.rubylight.model.AssetKind
import `in`.aevora.rubylight.model.ProjectInfo
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import org.json.JSONArray
import org.json.JSONObject
import java.io.BufferedInputStream
import java.io.BufferedOutputStream
import java.io.File
import java.io.FileInputStream
import java.io.FileOutputStream
import java.util.zip.ZipEntry
import java.util.zip.ZipInputStream
import java.util.zip.ZipOutputStream

/**
 * Manages Ruby Light workspaces, .rbp project metadata, recent projects,
 * SAF directory import, .zip project export/import, asset scanning, and a
 * bounded in-memory thumbnail cache decoded off the UI thread.
 */
class ProjectRepository(private val context: Context) {
    private val prefs = context.getSharedPreferences("rubylight_prefs", Context.MODE_PRIVATE)
    val workspacesDir: File = File(context.filesDir, "workspaces").apply { mkdirs() }
    val globalResourcesDir: File = File(context.filesDir, "resources").apply { mkdirs() }

    // Bounded 16 MiB thumbnail cache for PNG/JPG previews.
    private val thumbCache = object : LruCache<String, Bitmap>(16 * 1024 * 1024) {
        override fun sizeOf(key: String, value: Bitmap): Int = value.byteCount
    }

    fun getAutosaveEnabled(): Boolean = prefs.getBoolean("autosave_enabled", true)
    fun setAutosaveEnabled(enabled: Boolean) {
        prefs.edit().putBoolean("autosave_enabled", enabled).apply()
    }

    fun getDefaultResourcesDir(): String {
        val saved = prefs.getString("default_resources_dir", "") ?: ""
        return if (saved.isNotBlank() && File(saved).isDirectory) saved else globalResourcesDir.absolutePath
    }

    fun setDefaultResourcesDir(path: String) {
        prefs.edit().putString("default_resources_dir", path).apply()
    }

    fun loadRecentProjects(): List<ProjectInfo> {
        val raw = prefs.getString("recent_projects", "[]") ?: "[]"
        return try {
            val arr = JSONArray(raw)
            buildList {
                for (i in 0 until arr.length()) {
                    val o = arr.getJSONObject(i)
                    val root = o.optString("rootPath")
                    if (root.isNotBlank() && File(root).exists()) {
                        add(
                            ProjectInfo(
                                name = o.optString("name", File(root).name),
                                rootPath = root,
                                resourcesPath = o.optString("resourcesPath", getDefaultResourcesDir()),
                                lastOpenedMs = o.optLong("lastOpenedMs", 0L),
                                lastScene = o.optString("lastScene", "")
                            )
                        )
                    }
                }
            }.sortedByDescending { it.lastOpenedMs }
        } catch (_: Exception) {
            emptyList()
        }
    }

    fun recordRecentProject(info: ProjectInfo) {
        val merged = (listOf(info.copy(lastOpenedMs = System.currentTimeMillis())) +
            loadRecentProjects().filterNot { it.rootPath == info.rootPath })
            .take(16)
        val arr = JSONArray()
        merged.forEach { p ->
            arr.put(
                JSONObject()
                    .put("name", p.name)
                    .put("rootPath", p.rootPath)
                    .put("resourcesPath", p.resourcesPath)
                    .put("lastOpenedMs", p.lastOpenedMs)
                    .put("lastScene", p.lastScene)
            )
        }
        prefs.edit().putString("recent_projects", arr.toString()).apply()
    }

    suspend fun createProject(rawName: String, resourcesPath: String): ProjectInfo = withContext(Dispatchers.IO) {
        val safeName = rawName.trim().ifEmpty { "UntitledRuby" }
            .replace(Regex("[^a-zA-Z0-9_\\- ]"), "_")
        val slug = safeName.replace(' ', '_').lowercase()
        var root = File(workspacesDir, slug)
        var counter = 2
        while (root.exists()) {
            root = File(workspacesDir, "${slug}_$counter")
            counter++
        }
        File(root, "scenes").mkdirs()
        File(root, "resources").mkdirs()
        File(root, "scripts").mkdirs()

        // Write Ruby Studio compatible .rbp metadata file.
        val rbp = File(root, "$slug.rbp")
        rbp.writeText(
            """
            [project]
            name = "$safeName"
            format = "rubylight-1"
            engine = "recaver"
            resources = "${resourcesPath.ifBlank { File(root, "resources").absolutePath }}"
            entry_scene = "scenes/main.scene"
            """.trimIndent() + "\n"
        )

        val info = ProjectInfo(
            name = safeName,
            rootPath = root.absolutePath,
            resourcesPath = resourcesPath.ifBlank { File(root, "resources").absolutePath },
            lastOpenedMs = System.currentTimeMillis(),
            lastScene = File(root, "scenes/main.scene").absolutePath
        )
        recordRecentProject(info)
        info
    }

    suspend fun openLocalProject(dir: File): ProjectInfo = withContext(Dispatchers.IO) {
        require(dir.isDirectory) { "Folder does not exist: ${dir.absolutePath}" }
        val rbp = dir.listFiles()?.firstOrNull { it.isFile && it.extension.equals("rbp", true) }
        val firstScene = dir.walkTopDown().maxDepth(5).firstOrNull { it.isFile && it.extension.equals("scene", true) }
        val resDir = File(dir, "resources").takeIf { it.isDirectory }
            ?: File(dir, "assets").takeIf { it.isDirectory }
            ?: File(getDefaultResourcesDir())
        val info = ProjectInfo(
            name = rbp?.nameWithoutExtension ?: dir.name,
            rootPath = dir.absolutePath,
            resourcesPath = resDir.absolutePath,
            lastOpenedMs = System.currentTimeMillis(),
            lastScene = firstScene?.absolutePath ?: ""
        )
        recordRecentProject(info)
        info
    }

    suspend fun importFolderFromSaf(treeUri: Uri, targetFolderName: String? = null): ProjectInfo =
        withContext(Dispatchers.IO) {
            val doc = DocumentFile.fromTreeUri(context, treeUri)
                ?: error("Unable to open selected folder")
            val name = (targetFolderName ?: doc.name ?: "ImportedProject")
                .replace(Regex("[^a-zA-Z0-9_\\- ]"), "_")
            val dest = File(workspacesDir, name.lowercase().replace(' ', '_'))
            dest.mkdirs()
            copyDocTree(doc, dest)
            val firstScene = dest.walkTopDown().firstOrNull { it.isFile && it.extension.equals("scene", true) }
            val info = ProjectInfo(
                name = name,
                rootPath = dest.absolutePath,
                resourcesPath = File(dest, "resources").takeIf { it.isDirectory }?.absolutePath
                    ?: getDefaultResourcesDir(),
                lastOpenedMs = System.currentTimeMillis(),
                lastScene = firstScene?.absolutePath ?: ""
            )
            recordRecentProject(info)
            info
        }

    suspend fun importResourcesFromSaf(treeUri: Uri): String = withContext(Dispatchers.IO) {
        val doc = DocumentFile.fromTreeUri(context, treeUri)
            ?: error("Unable to open resources folder")
        copyDocTree(doc, globalResourcesDir)
        setDefaultResourcesDir(globalResourcesDir.absolutePath)
        globalResourcesDir.absolutePath
    }

    private fun copyDocTree(src: DocumentFile, dst: File) {
        dst.mkdirs()
        for (child in src.listFiles()) {
            val childName = child.name ?: continue
            if (child.isDirectory) {
                copyDocTree(child, File(dst, childName))
            } else if (child.isFile) {
                val outFile = File(dst, childName)
                context.contentResolver.openInputStream(child.uri)?.use { input ->
                    FileOutputStream(outFile).use { output ->
                        input.copyTo(output, bufferSize = 32 * 1024)
                    }
                }
            }
        }
    }

    suspend fun exportProjectZip(project: ProjectInfo, destUri: Uri): Long = withContext(Dispatchers.IO) {
        val root = File(project.rootPath)
        var count = 0L
        context.contentResolver.openOutputStream(destUri)?.use { rawOut ->
            ZipOutputStream(BufferedOutputStream(rawOut)).use { zos ->
                root.walkTopDown().filter { it.isFile }.forEach { f ->
                    val rel = f.relativeTo(root).path.replace('\\', '/')
                    zos.putNextEntry(ZipEntry(rel))
                    FileInputStream(f).use { it.copyTo(zos, 32 * 1024) }
                    zos.closeEntry()
                    count++
                }
            }
        } ?: error("Unable to write destination ZIP")
        count
    }

    suspend fun importProjectZip(srcUri: Uri): ProjectInfo = withContext(Dispatchers.IO) {
        val target = File(workspacesDir, "import_${System.currentTimeMillis()}").apply { mkdirs() }
        val canonicalTarget = target.canonicalPath + File.separator
        context.contentResolver.openInputStream(srcUri)?.use { rawIn ->
            ZipInputStream(BufferedInputStream(rawIn)).use { zis ->
                var entry = zis.nextEntry
                while (entry != null) {
                    val out = File(target, entry.name)
                    // Protect against zip-slip path traversal.
                    if (!out.canonicalPath.startsWith(canonicalTarget)) {
                        zis.closeEntry()
                        entry = zis.nextEntry
                        continue
                    }
                    if (entry.isDirectory) {
                        out.mkdirs()
                    } else {
                        out.parentFile?.mkdirs()
                        FileOutputStream(out).use { zis.copyTo(it, 32 * 1024) }
                    }
                    zis.closeEntry()
                    entry = zis.nextEntry
                }
            }
        } ?: error("Unable to read ZIP archive")

        val firstScene = target.walkTopDown().firstOrNull { it.isFile && it.extension.equals("scene", true) }
        val rbp = target.walkTopDown().firstOrNull { it.isFile && it.extension.equals("rbp", true) }
        val name = rbp?.nameWithoutExtension ?: target.name
        val info = ProjectInfo(
            name = name,
            rootPath = target.absolutePath,
            resourcesPath = File(target, "resources").takeIf { it.isDirectory }?.absolutePath
                ?: getDefaultResourcesDir(),
            lastOpenedMs = System.currentTimeMillis(),
            lastScene = firstScene?.absolutePath ?: ""
        )
        recordRecentProject(info)
        info
    }

    suspend fun scanAssets(project: ProjectInfo): List<AssetEntry> = withContext(Dispatchers.IO) {
        val results = mutableListOf<AssetEntry>()
        val seen = HashSet<String>()

        fun scanRoot(dir: File, isRes: Boolean, maxFiles: Int) {
            if (!dir.isDirectory) return
            var n = 0
            for (f in dir.walkTopDown().maxDepth(8)) {
                if (n >= maxFiles) break
                if (!f.isFile) continue
                if (f.name.startsWith(".")) continue
                val rel = f.relativeTo(dir).path.replace('\\', '/')
                val key = "${if (isRes) "R" else "P"}:$rel"
                if (!seen.add(key)) continue
                val kind = classifyExtension(f.extension.lowercase())
                results.add(
                    AssetEntry(
                        name = f.name,
                        relativePath = rel,
                        absolutePath = f.absolutePath,
                        kind = kind,
                        sizeBytes = f.length(),
                        isFromResources = isRes
                    )
                )
                n++
            }
        }

        scanRoot(File(project.rootPath), false, 1500)
        val resDir = File(project.resourcesPath)
        if (resDir.absolutePath != File(project.rootPath).absolutePath) {
            scanRoot(resDir, true, 2500)
        }
        results.sortedWith(compareBy({ it.kind.ordinal }, { it.name.lowercase() }))
    }

    suspend fun loadThumbnail(path: String, maxPx: Int = 96): Bitmap? = withContext(Dispatchers.IO) {
        val key = "$path@$maxPx"
        thumbCache.get(key)?.let { return@withContext it }
        val file = File(path)
        if (!file.isFile) return@withContext null
        val ext = file.extension.lowercase()
        if (ext != "png" && ext != "jpg" && ext != "jpeg" && ext != "webp") return@withContext null
        try {
            val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
            BitmapFactory.decodeFile(path, bounds)
            var sample = 1
            while (bounds.outWidth / sample > maxPx * 2 || bounds.outHeight / sample > maxPx * 2) {
                sample *= 2
            }
            val opts = BitmapFactory.Options().apply { inSampleSize = sample }
            val bmp = BitmapFactory.decodeFile(path, opts) ?: return@withContext null
            thumbCache.put(key, bmp)
            bmp
        } catch (_: Exception) {
            null
        }
    }

    fun readTextFile(path: String): String = try {
        File(path).readText(Charsets.UTF_8)
    } catch (_: Exception) {
        ""
    }

    fun writeTextFile(path: String, content: String): Boolean = try {
        File(path).parentFile?.mkdirs()
        File(path).writeText(content, Charsets.UTF_8)
        true
    } catch (_: Exception) {
        false
    }

    private fun classifyExtension(ext: String): AssetKind = when (ext) {
        "scene" -> AssetKind.Scene
        "scl" -> AssetKind.Library
        "pod", "glb", "gltf", "wmesh" -> AssetKind.Model
        "png", "jpg", "jpeg", "webp", "pvr", "tex", "ktx2" -> AssetKind.Texture
        "wav", "ogg", "mp3" -> AssetKind.Audio
        "lua", "rift" -> AssetKind.Script
        else -> AssetKind.Other
    }
}
