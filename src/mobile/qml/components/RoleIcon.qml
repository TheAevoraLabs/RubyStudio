import QtQuick
import ".."

// Shared Ruby GX / ReCaver SceneObjectRole vector icon rendered cleanly on Canvas
// from the exact unit-square strokes defined in CaverEngine's SceneObjectRoles.h.
Canvas {
    id: root
    property string iconKey: "anchor"
    property color tintColor: Theme.textSecondary
    property real strokeWidth: 1.5

    width: Theme.dp(18)
    height: Theme.dp(18)

    onIconKeyChanged: requestPaint()
    onTintColorChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()

    onPaint: {
        var ctx = getContext("2d")
        ctx.clearRect(0, 0, width, height)
        var cx = width * 0.5
        var cy = height * 0.5
        var r = Math.min(width, height) * 0.42
        function L(x1, y1, x2, y2) {
            ctx.beginPath()
            ctx.moveTo(cx + x1 * r, cy + y1 * r)
            ctx.lineTo(cx + x2 * r, cy + y2 * r)
            ctx.stroke()
        }

        ctx.strokeStyle = tintColor
        ctx.fillStyle = tintColor
        ctx.lineWidth = Math.max(1.2, strokeWidth)
        ctx.lineCap = "round"
        ctx.lineJoin = "round"

        switch (iconKey) {
        case "portal":
            L(-0.65, 0.8, -0.65, -0.8); L(-0.65, -0.8, 0.2, -0.8); L(0.2, -0.8, 0.2, 0.8)
            L(-0.4, 0.8, 0.8, 0.8); L(0.34, 0.15, 0.86, 0.15)
            L(0.6, -0.08, 0.86, 0.15); L(0.6, 0.38, 0.86, 0.15)
            break
        case "spawn":
            L(0, 0.95, -0.63, -0.12); L(-0.63, -0.12, -0.5, -0.65)
            L(-0.5, -0.65, 0.5, -0.65); L(0.5, -0.65, 0.63, -0.12)
            L(0.63, -0.12, 0, 0.95); L(-0.23, -0.2, 0.23, -0.2)
            break
        case "point_light":
        case "light_rig":
            L(-0.48, -0.5, 0.48, -0.5); L(0.48, -0.5, 0.48, 0.15)
            L(0.48, 0.15, 0, 0.5); L(0, 0.5, -0.48, 0.15); L(-0.48, 0.15, -0.48, -0.5)
            L(-0.23, 0.73, 0.23, 0.73); L(-0.88, -0.22, -0.64, -0.22)
            L(0.64, -0.22, 0.88, -0.22); L(0, -0.68, 0, -0.96)
            if (iconKey === "light_rig") {
                L(-0.62, -0.62, -0.85, -0.85); L(0.62, -0.62, 0.85, -0.85)
            }
            break
        case "effects":
            L(0, -0.85, -0.67, 0.18); L(-0.67, 0.18, -0.38, 0.73)
            L(-0.38, 0.73, 0.44, 0.73); L(0.44, 0.73, 0.72, 0.2)
            L(0.72, 0.2, 0.3, -0.25); L(0.3, -0.25, 0.22, 0.21); L(0.22, 0.21, 0, -0.85)
            break
        case "audio":
            L(-0.75, -0.28, -0.32, -0.28); L(-0.32, -0.28, 0.2, -0.69)
            L(0.2, -0.69, 0.2, 0.69); L(0.2, 0.69, -0.32, 0.28)
            L(-0.32, 0.28, -0.75, 0.28); L(-0.75, 0.28, -0.75, -0.28)
            L(0.44, -0.37, 0.75, 0); L(0.75, 0, 0.44, 0.37)
            break
        case "program":
            L(-0.26, -0.47, -0.76, 0); L(-0.76, 0, -0.26, 0.47)
            L(0.26, -0.47, 0.76, 0); L(0.76, 0, 0.26, 0.47)
            L(0.16, -0.74, -0.16, 0.74)
            break
        case "teleport_dest":
            L(0, -0.8, 0, 0.22); L(-0.36, -0.12, 0, 0.22); L(0.36, -0.12, 0, 0.22)
            L(-0.68, 0.26, -0.68, 0.64); L(-0.68, 0.64, 0.68, 0.64); L(0.68, 0.64, 0.68, 0.26)
            break
        case "trigger_3d":
        case "model":
            L(-0.6, -0.32, 0, -0.73); L(0, -0.73, 0.6, -0.32)
            L(0.6, -0.32, 0.6, 0.4); L(0.6, 0.4, 0, 0.8)
            L(0, 0.8, -0.6, 0.4); L(-0.6, 0.4, -0.6, -0.32)
            L(-0.6, -0.32, 0, 0.06); L(0, 0.06, 0.6, -0.32); L(0, 0.06, 0, 0.8)
            break
        case "camera_region":
        case "trigger":
        case "collider":
        case "utility_shape":
        case "teleport_region":
            L(-0.72, -0.66, 0.72, -0.66); L(0.72, -0.66, 0.72, 0.66)
            L(0.72, 0.66, -0.72, 0.66); L(-0.72, 0.66, -0.72, -0.66)
            if (iconKey === "camera_region") {
                L(-0.35, 0, 0.35, 0); L(0, -0.3, 0, 0.3)
            } else if (iconKey === "trigger") {
                L(0, -0.37, 0, 0.12); L(0, 0.31, 0, 0.42)
            } else if (iconKey === "teleport_region") {
                L(-0.37, 0, 0.39, 0); L(0.12, -0.25, 0.39, 0); L(0.12, 0.25, 0.39, 0)
            } else if (iconKey === "collider") {
                L(-0.46, 0.28, 0.45, 0.28)
            }
            break
        case "terrain":
            L(-0.82, 0.48, -0.35, -0.42); L(-0.35, -0.42, 0.08, 0.05)
            L(0.08, 0.05, 0.38, -0.52); L(0.38, -0.52, 0.82, 0.48)
            L(-0.82, 0.48, 0.82, 0.48)
            break
        case "water":
            L(-0.8, -0.1, -0.4, -0.38); L(-0.4, -0.38, 0, -0.1)
            L(0, -0.1, 0.4, -0.38); L(0.4, -0.38, 0.8, -0.1)
            L(-0.8, 0.38, -0.4, 0.1); L(-0.4, 0.1, 0, 0.38)
            L(0, 0.38, 0.4, 0.1); L(0.4, 0.1, 0.8, 0.38)
            break
        case "actor":
            L(0, -0.78, 0.36, -0.42); L(0.36, -0.42, 0, -0.06)
            L(0, -0.06, -0.36, -0.42); L(-0.36, -0.42, 0, -0.78)
            L(-0.55, 0.72, -0.35, 0.18); L(-0.35, 0.18, 0.35, 0.18); L(0.35, 0.18, 0.55, 0.72)
            break
        default:
            L(0, -0.8, 0.77, 0); L(0.77, 0, 0, 0.8)
            L(0, 0.8, -0.77, 0); L(-0.77, 0, 0, -0.8)
            L(-0.18, -0.23, 0.2, -0.23); L(0.2, -0.23, 0, 0.08)
            L(0, 0.28, 0, 0.36)
            break
        }
    }
}
