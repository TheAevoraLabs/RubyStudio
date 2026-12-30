package `in`.aevora.rubylight.ui.theme

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Typography
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.sp

/**
 * Ruby Light Design System.
 * Derived from Ruby Studio's iconic obsidian + crimson palette, tuned for compact
 * touch-first editor readability with hairline borders and zero decorative bloat.
 */
object RubyColors {
    val Background = Color(0xFF0F121A)
    val Surface = Color(0xFF151924)
    val SurfaceElevated = Color(0xFF1C2130)
    val SurfaceOverlay = Color(0xE8141822)
    val Border = Color(0xFF283044)
    val BorderStrong = Color(0xFF39435E)

    val RubyPrimary = Color(0xFFE63946)
    val RubyLight = Color(0xFFFF4D6D)
    val RubyDark = Color(0xFFA80038)
    val RubySoft = Color(0x28E63946)

    val TextPrimary = Color(0xFFEEF1F7)
    val TextSecondary = Color(0xFF94A0B8)
    val TextMuted = Color(0xFF667189)

    val Success = Color(0xFF3FB97C)
    val Warning = Color(0xFFE5A93C)
    val Error = Color(0xFFF46C6C)
    val Info = Color(0xFF5B9CF6)
}

private val RubyDarkScheme = darkColorScheme(
    primary = RubyColors.RubyPrimary,
    onPrimary = Color.White,
    primaryContainer = RubyColors.RubyDark,
    onPrimaryContainer = Color(0xFFFFD6DC),
    secondary = RubyColors.SurfaceElevated,
    onSecondary = RubyColors.TextPrimary,
    background = RubyColors.Background,
    onBackground = RubyColors.TextPrimary,
    surface = RubyColors.Surface,
    onSurface = RubyColors.TextPrimary,
    surfaceVariant = RubyColors.SurfaceElevated,
    onSurfaceVariant = RubyColors.TextSecondary,
    outline = RubyColors.Border,
    error = RubyColors.Error,
    onError = Color.Black
)

private val RubyTypography = Typography(
    titleMedium = TextStyle(fontSize = 15.sp, fontWeight = FontWeight.SemiBold, letterSpacing = (-0.1).sp),
    titleSmall = TextStyle(fontSize = 13.sp, fontWeight = FontWeight.SemiBold),
    bodyMedium = TextStyle(fontSize = 13.sp, fontWeight = FontWeight.Normal),
    bodySmall = TextStyle(fontSize = 12.sp, fontWeight = FontWeight.Normal),
    labelMedium = TextStyle(fontSize = 12.sp, fontWeight = FontWeight.Medium),
    labelSmall = TextStyle(fontSize = 11.sp, fontWeight = FontWeight.Medium, fontFamily = FontFamily.Monospace)
)

@Composable
fun RubyLightTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = RubyDarkScheme,
        typography = RubyTypography,
        content = content
    )
}
