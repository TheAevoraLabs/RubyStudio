package `in`.aevora.rubylight

import android.Manifest
import android.content.Intent
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.provider.Settings
import androidx.activity.ComponentActivity
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Snackbar
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import `in`.aevora.rubylight.data.FileManagerOps
import `in`.aevora.rubylight.data.RubyShellController
import `in`.aevora.rubylight.ui.screens.EditorScreen
import `in`.aevora.rubylight.ui.screens.FileManagerScreen
import `in`.aevora.rubylight.ui.screens.ProjectHubScreen
import `in`.aevora.rubylight.ui.theme.RubyColors
import `in`.aevora.rubylight.ui.theme.RubyLightTheme
import java.io.File

class MainActivity : ComponentActivity() {
    private lateinit var shell: RubyShellController
    private var hasStoragePermissionState by mutableStateOf(false)

    private val legacyStorageLauncher = registerForActivityResult(
        ActivityResultContracts.RequestMultiplePermissions()
    ) {
        hasStoragePermissionState = FileManagerOps.hasAllFilesAccess(this)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        shell = RubyShellController(applicationContext)
        hasStoragePermissionState = FileManagerOps.hasAllFilesAccess(this)

        intent?.let { handleViewIntent(it) }

        setContent {
            RubyLightTheme {
                val activeProject by shell.activeProject.collectAsState()
                val recentProjects by shell.recentProjects.collectAsState()
                val toastMsg by shell.toastMessage.collectAsState()
                val snackbarHostState = remember { SnackbarHostState() }
                var showStandaloneFiles by remember { mutableStateOf(false) }

                LaunchedEffect(toastMsg) {
                    val m = toastMsg ?: return@LaunchedEffect
                    snackbarHostState.showSnackbar(m)
                    shell.clearToast()
                }

                val pickProjectFolder = rememberLauncherForActivityResult(
                    ActivityResultContracts.OpenDocumentTree()
                ) { uri -> uri?.let { shell.importProjectFolder(it) } }

                val pickResourcesFolder = rememberLauncherForActivityResult(
                    ActivityResultContracts.OpenDocumentTree()
                ) { uri -> uri?.let { shell.importResourcesFolder(it) } }

                val importZip = rememberLauncherForActivityResult(
                    ActivityResultContracts.OpenDocument()
                ) { uri -> uri?.let { shell.importProjectZip(it) } }

                val exportZip = rememberLauncherForActivityResult(
                    ActivityResultContracts.CreateDocument("application/zip")
                ) { uri -> uri?.let { shell.exportActiveProjectZip(it) } }

                Box(modifier = Modifier.fillMaxSize()) {
                    when {
                        activeProject != null -> {
                            EditorScreen(
                                shell = shell,
                                hasStoragePermission = hasStoragePermissionState,
                                onRequestStoragePermission = { requestAllFilesAccess() },
                                onExitToHub = { shell.closeProject() },
                                onExportZip = {
                                    val slug = (activeProject?.name ?: "ruby_project").replace(' ', '_')
                                    exportZip.launch("$slug.zip")
                                }
                            )
                        }
                        showStandaloneFiles -> {
                            val startDir = if (hasStoragePermissionState) {
                                FileManagerOps.primaryStorageRoot()
                            } else {
                                shell.repository.workspacesDir
                            }
                            FileManagerScreen(
                                initialDir = startDir,
                                activeProjectRoot = null,
                                workspacesDir = shell.repository.workspacesDir,
                                resourcesDir = File(shell.repository.getDefaultResourcesDir()),
                                hasStoragePermission = hasStoragePermissionState,
                                onRequestStoragePermission = { requestAllFilesAccess() },
                                onOpenSceneFile = { f ->
                                    showStandaloneFiles = false
                                    shell.openLocalSceneFile(f)
                                },
                                onOpenFolderAsProject = { dir ->
                                    showStandaloneFiles = false
                                    shell.openLocalFolderAsProject(dir)
                                },
                                onLinkResourcesDir = { dir ->
                                    shell.linkLocalResourcesDir(dir)
                                },
                                onInspectSclFile = { f ->
                                    shell.inspectSclFile(f)
                                },
                                onNotify = { shell.showToast(it) },
                                onBack = { showStandaloneFiles = false }
                            )
                        }
                        else -> {
                            ProjectHubScreen(
                                recentProjects = recentProjects,
                                defaultResourcesDir = shell.repository.getDefaultResourcesDir(),
                                hasStoragePermission = hasStoragePermissionState,
                                onRequestStoragePermission = { requestAllFilesAccess() },
                                onOpenFileManager = { showStandaloneFiles = true },
                                onCreateProject = { name, type -> shell.createAndOpenProject(name, type) },
                                onOpenProject = { shell.openProject(it) },
                                onPickFolderSaf = { pickProjectFolder.launch(null) },
                                onPickResourcesSaf = { pickResourcesFolder.launch(null) },
                                onImportZip = { importZip.launch(arrayOf("application/zip", "application/octet-stream")) }
                            )
                        }
                    }

                    SnackbarHost(
                        hostState = snackbarHostState,
                        modifier = Modifier.align(Alignment.BottomCenter).padding(12.dp)
                    ) { data ->
                        Snackbar(
                            snackbarData = data,
                            containerColor = RubyColors.SurfaceElevated,
                            contentColor = RubyColors.TextPrimary
                        )
                    }
                }
            }
        }
    }

    override fun onNewIntent(intent: Intent) {
        super.onNewIntent(intent)
        handleViewIntent(intent)
    }

    private fun handleViewIntent(intent: Intent) {
        if (intent.action == Intent.ACTION_VIEW) {
            intent.data?.let { shell.handleIncomingViewUri(it) }
        }
    }

    private fun requestAllFilesAccess() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            try {
                val intent = Intent(
                    Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
                    Uri.parse("package:$packageName")
                )
                startActivity(intent)
            } catch (_: Exception) {
                try {
                    startActivity(Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION))
                } catch (e: Exception) {
                    shell.showToast("Cannot open storage settings: ${e.message}")
                }
            }
        } else {
            legacyStorageLauncher.launch(
                arrayOf(
                    Manifest.permission.READ_EXTERNAL_STORAGE,
                    Manifest.permission.WRITE_EXTERNAL_STORAGE
                )
            )
        }
    }

    override fun onPause() {
        super.onPause()
        shell.onPause()
    }

    override fun onResume() {
        super.onResume()
        hasStoragePermissionState = FileManagerOps.hasAllFilesAccess(this)
        shell.onResume()
    }

    override fun onDestroy() {
        super.onDestroy()
        if (isFinishing) {
            shell.shutdownEngine()
        }
    }
}
