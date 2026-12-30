package `in`.aevora.rubylight.ui.components

import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.foundation.text.KeyboardActions
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import `in`.aevora.rubylight.ui.theme.RubyColors
import java.util.Locale

@Composable
fun RubyChip(
    text: String,
    selected: Boolean = false,
    accent: Color = RubyColors.RubyPrimary,
    onClick: (() -> Unit)? = null,
    modifier: Modifier = Modifier
) {
    val bg = if (selected) accent.copy(alpha = 0.2f) else RubyColors.SurfaceElevated
    val fg = if (selected) accent else RubyColors.TextSecondary
    val border = if (selected) accent.copy(alpha = 0.7f) else RubyColors.Border
    val clickMod = if (onClick != null) Modifier.clickable(onClick = onClick) else Modifier
    Box(
        modifier = modifier
            .clip(RoundedCornerShape(6.dp))
            .background(bg)
            .border(1.dp, border, RoundedCornerShape(6.dp))
            .then(clickMod)
            .padding(horizontal = 8.dp, vertical = 4.dp),
        contentAlignment = Alignment.Center
    ) {
        Text(
            text = text,
            color = fg,
            fontSize = 11.sp,
            fontWeight = FontWeight.Medium,
            maxLines = 1,
            overflow = TextOverflow.Ellipsis
        )
    }
}

@Composable
fun RubyActionButton(
    label: String,
    onClick: () -> Unit,
    modifier: Modifier = Modifier,
    primary: Boolean = false,
    enabled: Boolean = true,
    danger: Boolean = false
) {
    val bg = when {
        !enabled -> RubyColors.SurfaceElevated.copy(alpha = 0.45f)
        primary -> RubyColors.RubyPrimary
        danger -> RubyColors.Error.copy(alpha = 0.16f)
        else -> RubyColors.SurfaceElevated
    }
    val fg = when {
        !enabled -> RubyColors.TextMuted
        primary -> Color.White
        danger -> RubyColors.Error
        else -> RubyColors.TextPrimary
    }
    val border = when {
        !enabled -> RubyColors.Border.copy(alpha = 0.4f)
        primary -> RubyColors.RubyLight.copy(alpha = 0.5f)
        danger -> RubyColors.Error.copy(alpha = 0.45f)
        else -> RubyColors.Border
    }
    Surface(
        modifier = modifier.clip(RoundedCornerShape(6.dp)).clickable(enabled = enabled, onClick = onClick),
        color = bg,
        shape = RoundedCornerShape(6.dp),
        border = BorderStroke(1.dp, border)
    ) {
        Box(
            modifier = Modifier.padding(horizontal = 10.dp, vertical = 7.dp),
            contentAlignment = Alignment.Center
        ) {
            Text(
                text = label,
                color = fg,
                fontSize = 12.sp,
                fontWeight = FontWeight.Medium,
                maxLines = 1
            )
        }
    }
}

@Composable
fun CompactTextField(
    value: String,
    onValueChange: (String) -> Unit,
    placeholder: String,
    modifier: Modifier = Modifier,
    monospace: Boolean = false,
    singleLine: Boolean = true,
    keyboardType: KeyboardType = KeyboardType.Text,
    onDone: (() -> Unit)? = null
) {
    BasicTextField(
        value = value,
        onValueChange = onValueChange,
        singleLine = singleLine,
        textStyle = TextStyle(
            color = RubyColors.TextPrimary,
            fontSize = 12.sp,
            fontFamily = if (monospace) FontFamily.Monospace else FontFamily.SansSerif
        ),
        cursorBrush = SolidColor(RubyColors.RubyLight),
        keyboardOptions = KeyboardOptions(
            keyboardType = keyboardType,
            imeAction = if (onDone != null) ImeAction.Done else ImeAction.Default
        ),
        keyboardActions = KeyboardActions(onDone = { onDone?.invoke() }),
        modifier = modifier
            .clip(RoundedCornerShape(6.dp))
            .background(RubyColors.Background)
            .border(1.dp, RubyColors.Border, RoundedCornerShape(6.dp))
            .padding(horizontal = 8.dp, vertical = 7.dp),
        decorationBox = { inner ->
            if (value.isEmpty()) {
                Text(placeholder, color = RubyColors.TextMuted, fontSize = 12.sp, maxLines = 1)
            }
            inner()
        }
    )
}

/**
 * Touch-friendly numeric stepper + direct text input for transform axes.
 */
@Composable
fun NumericAxisField(
    axis: String,
    axisColor: Color,
    value: Float,
    step: Float,
    onCommit: (Float) -> Unit,
    modifier: Modifier = Modifier
) {
    var text by remember(value) { mutableStateOf(formatNum(value)) }

    Row(
        modifier = modifier
            .clip(RoundedCornerShape(6.dp))
            .background(RubyColors.Background)
            .border(1.dp, RubyColors.Border, RoundedCornerShape(6.dp)),
        verticalAlignment = Alignment.CenterVertically
    ) {
        Box(
            modifier = Modifier
                .width(22.dp)
                .background(axisColor.copy(alpha = 0.18f))
                .padding(vertical = 7.dp),
            contentAlignment = Alignment.Center
        ) {
            Text(axis, color = axisColor, fontSize = 11.sp, fontWeight = FontWeight.Bold)
        }
        Box(
            modifier = Modifier
                .width(24.dp)
                .clickable { onCommit(value - step) }
                .padding(vertical = 7.dp),
            contentAlignment = Alignment.Center
        ) {
            Text("−", color = RubyColors.TextSecondary, fontSize = 13.sp, fontWeight = FontWeight.Bold)
        }
        BasicTextField(
            value = text,
            onValueChange = { text = it },
            singleLine = true,
            textStyle = TextStyle(
                color = RubyColors.TextPrimary,
                fontSize = 12.sp,
                fontFamily = FontFamily.Monospace
            ),
            cursorBrush = SolidColor(RubyColors.RubyLight),
            keyboardOptions = KeyboardOptions(
                keyboardType = KeyboardType.Decimal,
                imeAction = ImeAction.Done
            ),
            keyboardActions = KeyboardActions(onDone = {
                text.toFloatOrNull()?.let(onCommit) ?: run { text = formatNum(value) }
            }),
            modifier = Modifier.weight(1f).padding(horizontal = 4.dp, vertical = 7.dp)
        )
        Box(
            modifier = Modifier
                .width(24.dp)
                .clickable { onCommit(value + step) }
                .padding(vertical = 7.dp),
            contentAlignment = Alignment.Center
        ) {
            Text("+", color = RubyColors.TextSecondary, fontSize = 13.sp, fontWeight = FontWeight.Bold)
        }
    }
}

private fun formatNum(v: Float): String {
    val s = String.format(Locale.US, "%.2f", v)
    return s.trimEnd('0').trimEnd('.').ifEmpty { "0" }
}

@Composable
fun TextPromptDialog(
    title: String,
    initialValue: String,
    placeholder: String,
    confirmLabel: String = "Apply",
    onDismiss: () -> Unit,
    onConfirm: (String) -> Unit
) {
    var value by remember { mutableStateOf(initialValue) }
    AlertDialog(
        onDismissRequest = onDismiss,
        containerColor = RubyColors.Surface,
        titleContentColor = RubyColors.TextPrimary,
        title = { Text(title, fontSize = 15.sp, fontWeight = FontWeight.SemiBold) },
        text = {
            CompactTextField(
                value = value,
                onValueChange = { value = it },
                placeholder = placeholder,
                modifier = Modifier.fillMaxWidth(),
                onDone = { if (value.isNotBlank()) onConfirm(value.trim()) }
            )
        },
        dismissButton = { RubyActionButton("Cancel", onClick = onDismiss) },
        confirmButton = {
            RubyActionButton(
                confirmLabel,
                primary = true,
                enabled = value.isNotBlank(),
                onClick = { onConfirm(value.trim()) }
            )
        }
    )
}
