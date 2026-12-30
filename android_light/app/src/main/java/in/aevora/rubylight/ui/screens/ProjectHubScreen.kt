package `in`.aevora.rubylight.ui.screens

import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import `in`.aevora.rubylight.R
import `in`.aevora.rubylight.model.ProjectInfo
import `in`.aevora.rubylight.ui.components.CompactTextField
import `in`.aevora.rubylight.ui.components.RubyActionButton
import `in`.aevora.rubylight.ui.components.RubyChip
import `in`.aevora.rubylight.ui.theme.RubyColors
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

@Composable
fun ProjectHubScreen(
    recentProjects: List<ProjectInfo>,
    defaultResourcesDir: String,
    hasStoragePermission: Boolean,
    onRequestStoragePermission: () -> Unit,
    onOpenFileManager: () -> Unit,
    onCreateProject: (name: String, sceneType: Int) -> Unit,
    onOpenProject: (ProjectInfo) -> Unit,
    onPickFolderSaf: () -> Unit,
    onPickResourcesSaf: () -> Unit,
    onImportZip: () -> Unit
) {
    var showCreate by remember { mutableStateOf(false) }
    var search by remember { mutableStateOf("") }

    val filtered = remember(recentProjects, search) {
        if (search.isBlank()) recentProjects
        else recentProjects.filter { it.name.contains(search, true) || it.rootPath.contains(search, true) }
    }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .background(RubyColors.Background)
            .systemBarsPadding()
            .padding(horizontal = 16.dp, vertical = 14.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        // Brand Header
        Row(
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(10.dp),
            modifier = Modifier.fillMaxWidth()
        ) {
            Image(
                painter = painterResource(R.drawable.ic_launcher_foreground),
                contentDescription = "Ruby Light",
                modifier = Modifier
                    .size(40.dp)
                    .clip(RoundedCornerShape(10.dp))
                    .background(RubyColors.Surface)
                    .border(1.dp, RubyColors.Border, RoundedCornerShape(10.dp))
            )
            Column(modifier = Modifier.weight(1f)) {
                Text("Ruby Light", color = RubyColors.TextPrimary, fontSize = 18.sp, fontWeight = FontWeight.Bold)
                Text(
                    "Native Android · Embedded ReCaver",
                    color = RubyColors.TextSecondary,
                    fontSize = 12.sp
                )
            }
            RubyActionButton("+ New", primary = true, onClick = { showCreate = true })
        }

        // All Files Access banner (Android 11+ MANAGE_EXTERNAL_STORAGE)
        if (!hasStoragePermission) {
            Surface(
                color = RubyColors.Warning.copy(alpha = 0.12f),
                shape = RoundedCornerShape(8.dp),
                border = BorderStroke(1.dp, RubyColors.Warning.copy(alpha = 0.5f)),
                modifier = Modifier.fillMaxWidth()
            ) {
                Row(
                    modifier = Modifier.padding(horizontal = 12.dp, vertical = 9.dp),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    Text(
                        "Grant All Files Access to browse phone storage, edit mods in place, and open Swordigo assets directly.",
                        color = RubyColors.TextPrimary,
                        fontSize = 11.sp,
                        modifier = Modifier.weight(1f)
                    )
                    RubyActionButton("Allow", primary = true, onClick = onRequestStoragePermission)
                }
            }
        }

        // Quick Actions Row
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            RubyActionButton("Files", primary = true, onClick = onOpenFileManager, modifier = Modifier.weight(1f))
            RubyActionButton("SAF Folder", onClick = onPickFolderSaf, modifier = Modifier.weight(1f))
            RubyActionButton("ZIP", onClick = onImportZip, modifier = Modifier.weight(0.8f))
            RubyActionButton("Res", onClick = onPickResourcesSaf, modifier = Modifier.weight(0.8f))
        }

        // Resources indicator
        Surface(
            color = RubyColors.Surface,
            shape = RoundedCornerShape(8.dp),
            border = BorderStroke(1.dp, RubyColors.Border),
            modifier = Modifier.fillMaxWidth()
        ) {
            Column(modifier = Modifier.padding(horizontal = 12.dp, vertical = 8.dp)) {
                Text("GAME RESOURCES", color = RubyColors.TextMuted, fontSize = 10.sp, fontWeight = FontWeight.Bold)
                Text(
                    text = defaultResourcesDir.ifBlank { "Tap Files or Res to link Swordigo assets folder" },
                    color = RubyColors.TextSecondary,
                    fontSize = 11.sp,
                    fontFamily = FontFamily.Monospace,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis
                )
            }
        }

        // Recent projects header + search
        Row(
            modifier = Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.SpaceBetween
        ) {
            Text(
                "RECENT PROJECTS (${filtered.size})",
                color = RubyColors.TextMuted,
                fontSize = 11.sp,
                fontWeight = FontWeight.Bold
            )
            CompactTextField(
                value = search,
                onValueChange = { search = it },
                placeholder = "Filter…",
                modifier = Modifier.width(150.dp)
            )
        }

        if (filtered.isEmpty()) {
            Surface(
                color = RubyColors.Surface,
                shape = RoundedCornerShape(10.dp),
                border = BorderStroke(1.dp, RubyColors.Border),
                modifier = Modifier.fillMaxWidth().padding(top = 4.dp)
            ) {
                Column(
                    modifier = Modifier.padding(24.dp),
                    horizontalAlignment = Alignment.CenterHorizontally,
                    verticalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    Text("No projects yet", color = RubyColors.TextPrimary, fontWeight = FontWeight.SemiBold)
                    Text(
                        "Create a blank ReCaver project, import an existing folder, or open a .zip workspace.",
                        color = RubyColors.TextSecondary,
                        fontSize = 12.sp
                    )
                    Spacer(Modifier.height(4.dp))
                    RubyActionButton("Create First Project", primary = true, onClick = { showCreate = true })
                }
            }
        } else {
            LazyColumn(
                modifier = Modifier.weight(1f).fillMaxWidth(),
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                items(filtered, key = { it.rootPath }) { proj ->
                    ProjectRow(proj = proj, onClick = { onOpenProject(proj) })
                }
            }
        }
    }

    if (showCreate) {
        CreateProjectDialog(
            onDismiss = { showCreate = false },
            onCreate = { name, type ->
                showCreate = false
                onCreateProject(name, type)
            }
        )
    }
}

@Composable
private fun ProjectRow(proj: ProjectInfo, onClick: () -> Unit) {
    val fmt = remember { SimpleDateFormat("MMM d, HH:mm", Locale.US) }
    val timeStr = if (proj.lastOpenedMs > 0L) fmt.format(Date(proj.lastOpenedMs)) else ""
    Surface(
        color = RubyColors.Surface,
        shape = RoundedCornerShape(8.dp),
        border = BorderStroke(1.dp, RubyColors.Border),
        modifier = Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(8.dp))
            .clickable(onClick = onClick)
    ) {
        Row(
            modifier = Modifier.padding(12.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(10.dp)
        ) {
            Box(
                modifier = Modifier
                    .size(34.dp)
                    .clip(RoundedCornerShape(7.dp))
                    .background(RubyColors.RubySoft)
                    .border(1.dp, RubyColors.RubyPrimary.copy(alpha = 0.4f), RoundedCornerShape(7.dp)),
                contentAlignment = Alignment.Center
            ) {
                Text(
                    proj.name.take(1).uppercase(),
                    color = RubyColors.RubyLight,
                    fontWeight = FontWeight.Bold,
                    fontSize = 14.sp
                )
            }
            Column(modifier = Modifier.weight(1f)) {
                Text(proj.name, color = RubyColors.TextPrimary, fontWeight = FontWeight.SemiBold, fontSize = 14.sp)
                Text(
                    proj.rootPath,
                    color = RubyColors.TextMuted,
                    fontSize = 11.sp,
                    fontFamily = FontFamily.Monospace,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis
                )
            }
            if (timeStr.isNotEmpty()) {
                Text(timeStr, color = RubyColors.TextMuted, fontSize = 11.sp)
            }
        }
    }
}

@Composable
private fun CreateProjectDialog(
    onDismiss: () -> Unit,
    onCreate: (name: String, sceneType: Int) -> Unit
) {
    var name by remember { mutableStateOf("MyMod") }
    var sceneType by remember { mutableIntStateOf(1) } // 0=ORG, 1=2.5D, 2=3D, 3=2D
    val types = listOf(0 to "ORG", 1 to "2.5D", 2 to "3D", 3 to "2D")

    AlertDialog(
        onDismissRequest = onDismiss,
        containerColor = RubyColors.Surface,
        title = { Text("New Ruby Project", color = RubyColors.TextPrimary, fontSize = 15.sp, fontWeight = FontWeight.SemiBold) },
        text = {
            Column(verticalArrangement = Arrangement.spacedBy(10.dp)) {
                Text("Project Name", color = RubyColors.TextSecondary, fontSize = 12.sp)
                CompactTextField(
                    value = name,
                    onValueChange = { name = it },
                    placeholder = "MyMod",
                    modifier = Modifier.fillMaxWidth()
                )
                Text("Starter Scene Type", color = RubyColors.TextSecondary, fontSize = 12.sp)
                Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    types.forEach { (id, label) ->
                        RubyChip(
                            text = label,
                            selected = sceneType == id,
                            onClick = { sceneType = id },
                            modifier = Modifier.weight(1f)
                        )
                    }
                }
            }
        },
        dismissButton = { RubyActionButton("Cancel", onClick = onDismiss) },
        confirmButton = {
            RubyActionButton("Create", primary = true, enabled = name.isNotBlank(), onClick = {
                onCreate(name.trim(), sceneType)
            })
        }
    )
}
