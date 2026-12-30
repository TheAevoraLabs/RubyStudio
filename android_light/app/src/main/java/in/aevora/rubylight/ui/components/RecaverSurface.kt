package `in`.aevora.rubylight.ui.components

import android.annotation.SuppressLint
import android.view.MotionEvent
import android.view.SurfaceHolder
import android.view.SurfaceView
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.viewinterop.AndroidView
import `in`.aevora.rubylight.data.RubyShellController

/**
 * Native ReCaver viewport backed directly by an Android SurfaceView + ANativeWindow.
 * Rendering runs entirely on the native RubyShell render thread, completely decoupled
 * from Jetpack Compose recomposition.
 */
@SuppressLint("ClickableViewAccessibility")
@Composable
fun RecaverSurface(
    shell: RubyShellController,
    modifier: Modifier = Modifier
) {
    val density = LocalDensity.current.density

    DisposableEffect(shell) {
        onDispose {
            shell.cancelTouches()
            shell.clearSurface()
        }
    }

    AndroidView(
        modifier = modifier,
        factory = { ctx ->
            SurfaceView(ctx).apply {
                holder.addCallback(object : SurfaceHolder.Callback {
                    override fun surfaceCreated(holder: SurfaceHolder) {
                        val w = width.coerceAtLeast(1)
                        val h = height.coerceAtLeast(1)
                        shell.setSurface(holder.surface, w, h, density)
                    }

                    override fun surfaceChanged(holder: SurfaceHolder, format: Int, width: Int, height: Int) {
                        shell.resizeSurface(width.coerceAtLeast(1), height.coerceAtLeast(1), density)
                    }

                    override fun surfaceDestroyed(holder: SurfaceHolder) {
                        shell.cancelTouches()
                        shell.clearSurface()
                    }
                })

                setOnTouchListener { _, event ->
                    when (event.actionMasked) {
                        MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> {
                            val idx = event.actionIndex
                            shell.touchBegin(event.getPointerId(idx), event.getX(idx), event.getY(idx))
                        }
                        MotionEvent.ACTION_MOVE -> {
                            for (i in 0 until event.pointerCount) {
                                shell.touchMove(event.getPointerId(i), event.getX(i), event.getY(i))
                            }
                        }
                        MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP -> {
                            val idx = event.actionIndex
                            shell.touchEnd(event.getPointerId(idx))
                        }
                        MotionEvent.ACTION_CANCEL -> {
                            shell.cancelTouches()
                        }
                    }
                    true
                }
            }
        }
    )
}
