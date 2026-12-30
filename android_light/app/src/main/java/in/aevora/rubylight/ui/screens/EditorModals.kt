package `in`.aevora.rubylight.ui.screens

import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import `in`.aevora.rubylight.model.LuaHookInfo
import `in`.aevora.rubylight.ui.components.CompactTextField
import `in`.aevora.rubylight.ui.components.RubyActionButton
import `in`.aevora.rubylight.ui.theme.RubyColors

@Composable
fun AddComponentDialog(
    classes: List<String>,
    onDismiss: () -> Unit,
    onPick: (String) -> Unit
) {
    var filter by remember { mutableStateOf("") }
    val filtered = remember(classes, filter) {
        if (filter.isBlank()) classes else classes.filter { it.contains(filter, true) }
    }
    AlertDialog(
        onDismissRequest = onDismiss,
        containerColor = RubyColors.Surface,
        title = { Text("Add Component", color = RubyColors.TextPrimary, fontSize = 15.sp, fontWeight = FontWeight.SemiBold) },
        text = {
            Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                CompactTextField(
                    value = filter,
                    onValueChange = { filter = it },
                    placeholder = "Search component…",
                    modifier = Modifier.fillMaxWidth()
                )
                LazyColumn(modifier = Modifier.heightIn(max = 280.dp)) {
                    items(filtered, key = { it }) { cls ->
                        Text(
                            text = cls,
                            color = RubyColors.TextPrimary,
                            fontSize = 13.sp,
                            modifier = Modifier
                                .fillMaxWidth()
                                .clickable { onPick(cls) }
                                .padding(vertical = 9.dp, horizontal = 4.dp)
                        )
                        HorizontalDivider(color = RubyColors.Border)
                    }
                }
            }
        },
        confirmButton = { RubyActionButton("Close", onClick = onDismiss) }
    )
}

@Composable
fun LuaHookEditorDialog(
    hook: LuaHookInfo,
    onDismiss: () -> Unit,
    onSave: (String) -> Unit,
    onClear: () -> Unit
) {
    var source by remember(hook) { mutableStateOf(hook.source) }
    AlertDialog(
        onDismissRequest = onDismiss,
        containerColor = RubyColors.Surface,
        title = { Text("Lua: ${hook.label}", color = RubyColors.TextPrimary, fontSize = 15.sp, fontWeight = FontWeight.SemiBold) },
        text = {
            Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                if (hook.bytecodeOnly) {
                    Text(
                        "This hook currently contains compiled Lua bytecode only. Saving replaces it with source.",
                        color = RubyColors.Warning,
                        fontSize = 11.sp
                    )
                }
                CompactTextField(
                    value = source,
                    onValueChange = { source = it },
                    placeholder = "local self = ...\n",
                    monospace = true,
                    singleLine = false,
                    modifier = Modifier.fillMaxWidth().height(220.dp)
                )
            }
        },
        dismissButton = {
            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                RubyActionButton("Clear", danger = true, onClick = onClear)
                RubyActionButton("Cancel", onClick = onDismiss)
            }
        },
        confirmButton = { RubyActionButton("Save Lua", primary = true, onClick = { onSave(source) }) }
    )
}

@Composable
fun FileRiftSourceDialog(
    initialSource: String,
    onCheck: suspend (String) -> String,
    onApply: suspend (String) -> String,
    onDismiss: () -> Unit
) {
    var source by remember(initialSource) { mutableStateOf(initialSource) }
    var diagnostic by remember { mutableStateOf("") }
    var busy by remember { mutableStateOf(false) }
    var pendingAction by remember { mutableStateOf<String?>(null) }

    LaunchedEffect(pendingAction) {
        val act = pendingAction ?: return@LaunchedEffect
        busy = true
        diagnostic = when (act) {
            "check" -> onCheck(source).ifEmpty { "Syntax OK" }
            "apply" -> {
                val err = onApply(source)
                if (err.isEmpty()) {
                    onDismiss()
                    ""
                } else err
            }
            else -> ""
        }
        busy = false
        pendingAction = null
    }

    AlertDialog(
        onDismissRequest = onDismiss,
        containerColor = RubyColors.Surface,
        title = { Text("FileRift Scene Source", color = RubyColors.TextPrimary, fontSize = 15.sp, fontWeight = FontWeight.SemiBold) },
        text = {
            Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                CompactTextField(
                    value = source,
                    onValueChange = { source = it },
                    placeholder = "object \"...\" { }",
                    monospace = true,
                    singleLine = false,
                    modifier = Modifier.fillMaxWidth().height(300.dp)
                )
                if (diagnostic.isNotEmpty()) {
                    Text(
                        text = diagnostic,
                        color = if (diagnostic == "Syntax OK") RubyColors.Success else RubyColors.Error,
                        fontSize = 11.sp
                    )
                }
            }
        },
        dismissButton = {
            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                RubyActionButton("Check", enabled = !busy, onClick = { pendingAction = "check" })
                RubyActionButton("Close", enabled = !busy, onClick = onDismiss)
            }
        },
        confirmButton = {
            RubyActionButton("Apply", primary = true, enabled = !busy, onClick = { pendingAction = "apply" })
        }
    )
}

@Composable
fun SclTemplatePickerDialog(
    libraryName: String,
    templates: List<String>,
    onDismiss: () -> Unit,
    onPlace: (String) -> Unit
) {
    AlertDialog(
        onDismissRequest = onDismiss,
        containerColor = RubyColors.Surface,
        title = { Text("Place from $libraryName.scl", color = RubyColors.TextPrimary, fontSize = 15.sp, fontWeight = FontWeight.SemiBold) },
        text = {
            if (templates.isEmpty()) {
                Text("No templates found in $libraryName.scl", color = RubyColors.TextSecondary, fontSize = 12.sp)
            } else {
                LazyColumn(modifier = Modifier.heightIn(max = 280.dp)) {
                    items(templates, key = { it }) { tpl ->
                        Text(
                            text = tpl,
                            color = RubyColors.TextPrimary,
                            fontSize = 13.sp,
                            modifier = Modifier
                                .fillMaxWidth()
                                .clickable { onPlace(tpl) }
                                .padding(vertical = 9.dp, horizontal = 4.dp)
                        )
                        HorizontalDivider(color = RubyColors.Border)
                    }
                }
            }
        },
        confirmButton = { RubyActionButton("Close", onClick = onDismiss) }
    )
}
