package `in`.aevora.rubylight.data

import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.net.Uri
import android.os.Build
import android.os.Environment
import android.webkit.MimeTypeMap
import androidx.compose.runtime.Immutable
import androidx.core.content.ContextCompat
import androidx.core.content.FileProvider
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import java.io.BufferedInputStream
import java.io.BufferedOutputStream
import java.io.File
import java.io.FileInputStream
import java.io.FileOutputStream
import java.util.Locale
import java.util.zip.ZipEntry
import java.util.zip.ZipInputStream
import java.util.zip.ZipOutputStream

enum class FileSortMode(val label: String) {
    Name("Name"),
    Modified("Date"),
    Size("Size")
}

@Immutable
data class FileEntry(
    val name: String,
    val path: String,
    val isDirectory: Boolean,
    val sizeBytes: Long,
    val lastModifiedMs: Long,
    val extension: String,
    val childCount: Int = -1
)

@Immutable
data class FileClipboard(
    val paths: List<String>,
    val isCut: Boolean
)

/**
 * Full local filesystem operations for Ruby Light's built-in file manager.
 * All IO runs off the Android UI thread on Dispatchers.IO.
 */
object FileManagerOps {

    val textExtensions = setOf(
        "lua", "rift", "rbp", "txt", "json", "xml", "cfg", "ini",
        "md", "log", "properties", "yaml", "yml", "csv", "toml", "glsl", "vert", "frag", "shader"
    )

    val imageExtensions = setOf("png", "jpg", "jpeg", "webp")
    val archiveExtensions = setOf("zip", "apk", "jar")
    val modelExtensions = setOf("pod", "glb", "gltf", "wmesh")

    fun hasAllFilesAccess(context: Context): Boolean {
        return if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            Environment.isExternalStorageManager()
        } else {
            ContextCompat.checkSelfPermission(
                context, android.Manifest.permission.READ_EXTERNAL_STORAGE
            ) == PackageManager.PERMISSION_GRANTED &&
                ContextCompat.checkSelfPermission(
                    context, android.Manifest.permission.WRITE_EXTERNAL_STORAGE
                ) == PackageManager.PERMISSION_GRANTED
        }
    }

    fun primaryStorageRoot(): File = Environment.getExternalStorageDirectory()

    fun isTextEditable(ext: String): Boolean = ext.lowercase(Locale.US) in textExtensions
    fun isImagePreviewable(ext: String): Boolean = ext.lowercase(Locale.US) in imageExtensions
    fun isArchive(ext: String): Boolean = ext.lowercase(Locale.US) in archiveExtensions
    fun isModel(ext: String): Boolean = ext.lowercase(Locale.US) in modelExtensions

    fun formatBytes(bytes: Long): String {
        if (bytes < 1024L) return "$bytes B"
        val kb = bytes / 1024.0
        if (kb < 1024.0) return String.format(Locale.US, "%.1f KB", kb)
        val mb = kb / 1024.0
        if (mb < 1024.0) return String.format(Locale.US, "%.2f MB", mb)
        return String.format(Locale.US, "%.2f GB", mb / 1024.0)
    }

    suspend fun listDirectory(
        dir: File,
        sortMode: FileSortMode = FileSortMode.Name,
        showHidden: Boolean = false
    ): Result<List<FileEntry>> = withContext(Dispatchers.IO) {
        runCatching {
            val raw = dir.listFiles() ?: error("Cannot read directory (check All Files Access permission)")
            val entries = raw
                .asSequence()
                .filter { showHidden || !it.name.startsWith(".") }
                .map { f ->
                    val isDir = f.isDirectory
                    FileEntry(
                        name = f.name,
                        path = f.absolutePath,
                        isDirectory = isDir,
                        sizeBytes = if (isDir) 0L else f.length(),
                        lastModifiedMs = f.lastModified(),
                        extension = if (isDir) "" else f.extension.lowercase(Locale.US),
                        childCount = if (isDir) (f.list()?.size ?: -1) else -1
                    )
                }
                .toList()

            val comparator = when (sortMode) {
                FileSortMode.Name -> compareBy<FileEntry>({ !it.isDirectory }, { it.name.lowercase(Locale.US) })
                FileSortMode.Modified -> compareBy<FileEntry>({ !it.isDirectory }, { -it.lastModifiedMs }, { it.name.lowercase(Locale.US) })
                FileSortMode.Size -> compareBy<FileEntry>({ !it.isDirectory }, { -it.sizeBytes }, { it.name.lowercase(Locale.US) })
            }
            entries.sortedWith(comparator)
        }
    }

    suspend fun createDirectory(parent: File, name: String): Result<File> = withContext(Dispatchers.IO) {
        runCatching {
            val clean = name.trim()
            require(clean.isNotEmpty() && !clean.contains('/') && !clean.contains('\\')) { "Invalid folder name" }
            val target = File(parent, clean)
            require(!target.exists()) { "Already exists: $clean" }
            check(target.mkdirs()) { "Failed to create folder: $clean" }
            target
        }
    }

    suspend fun createFile(parent: File, name: String, initialContent: String = ""): Result<File> =
        withContext(Dispatchers.IO) {
            runCatching {
                val clean = name.trim()
                require(clean.isNotEmpty() && !clean.contains('/') && !clean.contains('\\')) { "Invalid file name" }
                val target = File(parent, clean)
                require(!target.exists()) { "Already exists: $clean" }
                target.writeText(initialContent, Charsets.UTF_8)
                target
            }
        }

    suspend fun renameEntry(file: File, newName: String): Result<File> = withContext(Dispatchers.IO) {
        runCatching {
            val clean = newName.trim()
            require(clean.isNotEmpty() && !clean.contains('/') && !clean.contains('\\')) { "Invalid name" }
            val parent = file.parentFile ?: error("No parent folder")
            val dest = File(parent, clean)
            require(!dest.exists()) { "Target already exists: $clean" }
            check(file.renameTo(dest)) { "Rename failed" }
            dest
        }
    }

    suspend fun deleteEntry(file: File): Result<Unit> = withContext(Dispatchers.IO) {
        runCatching {
            check(file.exists()) { "File not found" }
            check(file.deleteRecursively()) { "Failed to delete ${file.name}" }
        }
    }

    suspend fun copyOrMove(sources: List<String>, destDir: File, isCut: Boolean): Result<Int> =
        withContext(Dispatchers.IO) {
            runCatching {
                check(destDir.isDirectory) { "Destination is not a directory" }
                var count = 0
                for (srcPath in sources) {
                    val src = File(srcPath)
                    if (!src.exists()) continue
                    val target = uniqueTarget(destDir, src.name)
                    // Guard against copying/moving a folder into itself.
                    if (src.isDirectory) {
                        val srcCanon = src.canonicalPath + File.separator
                        val dstCanon = target.canonicalPath + File.separator
                        if (dstCanon.startsWith(srcCanon)) {
                            error("Cannot ${if (isCut) "move" else "copy"} '${src.name}' into itself")
                        }
                    }
                    if (isCut) {
                        if (!src.renameTo(target)) {
                            copyRecursive(src, target)
                            check(src.deleteRecursively()) { "Copied but failed to remove source: ${src.name}" }
                        }
                    } else {
                        copyRecursive(src, target)
                    }
                    count++
                }
                count
            }
        }

    private fun uniqueTarget(dir: File, name: String): File {
        var candidate = File(dir, name)
        if (!candidate.exists()) return candidate
        val dot = name.lastIndexOf('.')
        val stem = if (dot > 0) name.substring(0, dot) else name
        val ext = if (dot > 0) name.substring(dot) else ""
        var n = 2
        while (candidate.exists()) {
            candidate = File(dir, "${stem}_$n$ext")
            n++
        }
        return candidate
    }

    private fun copyRecursive(src: File, dst: File) {
        if (src.isDirectory) {
            dst.mkdirs()
            src.listFiles()?.forEach { child ->
                copyRecursive(child, File(dst, child.name))
            }
        } else {
            dst.parentFile?.mkdirs()
            FileInputStream(src).use { input ->
                FileOutputStream(dst).use { output ->
                    input.copyTo(output, bufferSize = 32 * 1024)
                }
            }
        }
    }

    suspend fun extractArchive(archiveFile: File, destDir: File): Result<Int> = withContext(Dispatchers.IO) {
        runCatching {
            destDir.mkdirs()
            val canonicalRoot = destDir.canonicalPath + File.separator
            var extracted = 0
            ZipInputStream(BufferedInputStream(FileInputStream(archiveFile))).use { zis ->
                var entry = zis.nextEntry
                while (entry != null) {
                    val out = File(destDir, entry.name)
                    if (!out.canonicalPath.startsWith(canonicalRoot)) {
                        zis.closeEntry()
                        entry = zis.nextEntry
                        continue
                    }
                    if (entry.isDirectory) {
                        out.mkdirs()
                    } else {
                        out.parentFile?.mkdirs()
                        FileOutputStream(out).use { zis.copyTo(it, 32 * 1024) }
                        extracted++
                    }
                    zis.closeEntry()
                    entry = zis.nextEntry
                }
            }
            extracted
        }
    }

    suspend fun compressToZip(target: File, zipOutFile: File): Result<Int> = withContext(Dispatchers.IO) {
        runCatching {
            var count = 0
            ZipOutputStream(BufferedOutputStream(FileOutputStream(zipOutFile))).use { zos ->
                if (target.isFile) {
                    zos.putNextEntry(ZipEntry(target.name))
                    FileInputStream(target).use { it.copyTo(zos, 32 * 1024) }
                    zos.closeEntry()
                    count = 1
                } else {
                    val baseParent = target.parentFile ?: target
                    target.walkTopDown().filter { it.isFile }.forEach { f ->
                        val rel = f.relativeTo(baseParent).path.replace('\\', '/')
                        zos.putNextEntry(ZipEntry(rel))
                        FileInputStream(f).use { it.copyTo(zos, 32 * 1024) }
                        zos.closeEntry()
                        count++
                    }
                }
            }
            count
        }
    }

    suspend fun readText(file: File, maxBytes: Long = 2L * 1024 * 1024): Result<String> =
        withContext(Dispatchers.IO) {
            runCatching {
                require(file.isFile) { "Not a file" }
                require(file.length() <= maxBytes) { "File too large for inline text editor (${formatBytes(file.length())})" }
                file.readText(Charsets.UTF_8)
            }
        }

    suspend fun writeText(file: File, content: String): Result<Unit> = withContext(Dispatchers.IO) {
        runCatching {
            file.parentFile?.mkdirs()
            file.writeText(content, Charsets.UTF_8)
        }
    }

    suspend fun decodePreviewBitmap(file: File, maxDim: Int = 1024): Pair<Bitmap, Pair<Int, Int>>? =
        withContext(Dispatchers.IO) {
            try {
                val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
                BitmapFactory.decodeFile(file.absolutePath, bounds)
                if (bounds.outWidth <= 0 || bounds.outHeight <= 0) return@withContext null
                var sample = 1
                while (bounds.outWidth / sample > maxDim || bounds.outHeight / sample > maxDim) {
                    sample *= 2
                }
                val opts = BitmapFactory.Options().apply { inSampleSize = sample }
                val bmp = BitmapFactory.decodeFile(file.absolutePath, opts) ?: return@withContext null
                bmp to (bounds.outWidth to bounds.outHeight)
            } catch (_: Exception) {
                null
            }
        }

    fun shareFile(context: Context, file: File): Result<Unit> = runCatching {
        val uri: Uri = FileProvider.getUriForFile(context, "${context.packageName}.fileprovider", file)
        val mime = guessMime(file.extension)
        val intent = Intent(Intent.ACTION_SEND).apply {
            type = mime
            putExtra(Intent.EXTRA_STREAM, uri)
            addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
        }
        context.startActivity(Intent.createChooser(intent, "Share ${file.name}").addFlags(Intent.FLAG_ACTIVITY_NEW_TASK))
    }

    fun openWithExternal(context: Context, file: File): Result<Unit> = runCatching {
        val uri: Uri = FileProvider.getUriForFile(context, "${context.packageName}.fileprovider", file)
        val mime = guessMime(file.extension)
        val intent = Intent(Intent.ACTION_VIEW).apply {
            setDataAndType(uri, mime)
            addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_ACTIVITY_NEW_TASK)
        }
        context.startActivity(Intent.createChooser(intent, "Open ${file.name}").addFlags(Intent.FLAG_ACTIVITY_NEW_TASK))
    }

    private fun guessMime(ext: String): String {
        val lower = ext.lowercase(Locale.US)
        if (lower == "lua" || lower == "rift" || lower == "rbp") return "text/plain"
        return MimeTypeMap.getSingleton().getMimeTypeFromExtension(lower) ?: "application/octet-stream"
    }
}
