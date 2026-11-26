#include "camera_bounds_gizmo.h"
#include <QPainter>
#include <QPainterPath>
#include <QFont>
#include <QFontMetrics>
#include <algorithm>

namespace ruby::viewport {

bool CameraBoundsGizmo::world_to_screen(float wx, float wy, float wz,
                                       int vp_w, int vp_h,
                                       const float view[16],
                                       const float proj[16],
                                       float& out_sx, float& out_sy) {
    if (vp_w <= 0 || vp_h <= 0) return false;
    float vp[16] = {};
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            for (int k = 0; k < 4; ++k) {
                vp[col * 4 + row] += proj[k * 4 + row] * view[col * 4 + k];
            }
        }
    }
    const float world[4] = {wx, wy, wz, 1.0f};
    float cx = vp[0]*world[0] + vp[4]*world[1] + vp[8]*world[2]  + vp[12]*world[3];
    float cy = vp[1]*world[0] + vp[5]*world[1] + vp[9]*world[2]  + vp[13]*world[3];
    float cw = vp[3]*world[0] + vp[7]*world[1] + vp[11]*world[2] + vp[15]*world[3];
    if (cw <= 0.0001f) return false;
    out_sx = ( cx / cw + 1.0f) * 0.5f * static_cast<float>(vp_w);
    out_sy = (-cy / cw + 1.0f) * 0.5f * static_cast<float>(vp_h);
    return true;
}

bool CameraBoundsGizmo::screen_to_world_xy(float sx, float sy,
                                          int vp_w, int vp_h,
                                          const float view[16],
                                          const float proj[16],
                                          float& out_wx, float& out_wy) {
    if (vp_w <= 0 || vp_h <= 0) return false;
    float nx = (2.0f * sx / static_cast<float>(vp_w)) - 1.0f;
    float ny = 1.0f - (2.0f * sy / static_cast<float>(vp_h));

    float f_inv_x = (proj[0] != 0.0f) ? (1.0f / proj[0]) : 1.0f;
    float f_inv_y = (proj[5] != 0.0f) ? (1.0f / proj[5]) : 1.0f;

    float right[3]   = { view[0], view[4], view[8] };
    float up[3]      = { view[1], view[5], view[9] };
    float forward[3] = { -view[2], -view[6], -view[10] };

    float dir[3] = {
        forward[0] + right[0] * (nx * f_inv_x) + up[0] * (ny * f_inv_y),
        forward[1] + right[1] * (nx * f_inv_x) + up[1] * (ny * f_inv_y),
        forward[2] + right[2] * (nx * f_inv_x) + up[2] * (ny * f_inv_y)
    };
    float len = std::sqrt(dir[0]*dir[0] + dir[1]*dir[1] + dir[2]*dir[2]);
    if (len > 1e-6f) { dir[0] /= len; dir[1] /= len; dir[2] /= len; }

    float eye[3] = {
        -(view[0]*view[12] + view[1]*view[13] + view[2]*view[14]),
        -(view[4]*view[12] + view[5]*view[13] + view[6]*view[14]),
        -(view[8]*view[12] + view[9]*view[13] + view[10]*view[14])
    };

    if (std::abs(dir[2]) < 1e-6f) return false;
    float t = -eye[2] / dir[2];

    out_wx = eye[0] + t * dir[0];
    out_wy = eye[1] + t * dir[1];
    return true;
}

BoundsHandle CameraBoundsGizmo::hit_test(const QPointF& mouse_pos,
                                        const av::CameraBounds& bounds,
                                        int vp_w, int vp_h,
                                        const float view[16],
                                        const float proj[16]) {
    if (!bounds.enabled || bounds.width <= 0 || bounds.height <= 0)
        return BoundsHandle::None;

    const float sx = static_cast<float>(mouse_pos.x());
    const float sy = static_cast<float>(mouse_pos.y());

    auto dist_sq = [](float x1, float y1, float x2, float y2) {
        float dx = x1 - x2;
        float dy = y1 - y2;
        return dx*dx + dy*dy;
    };

    const float kCornerThreshSq   = 16.0f * 16.0f;
    const float kEdgePillThreshSq = 16.0f * 16.0f;
    const float kCenterThreshSq   = 16.0f * 16.0f;
    const float kEdgeLineThreshSq = 10.0f * 10.0f;

    float s_bl_x, s_bl_y, s_br_x, s_br_y, s_tr_x, s_tr_y, s_tl_x, s_tl_y;
    float s_center_x, s_center_y;

    bool has_bl = world_to_screen(bounds.min_x(), bounds.min_y(), 0.0f, vp_w, vp_h, view, proj, s_bl_x, s_bl_y);
    bool has_br = world_to_screen(bounds.max_x(), bounds.min_y(), 0.0f, vp_w, vp_h, view, proj, s_br_x, s_br_y);
    bool has_tr = world_to_screen(bounds.max_x(), bounds.max_y(), 0.0f, vp_w, vp_h, view, proj, s_tr_x, s_tr_y);
    bool has_tl = world_to_screen(bounds.min_x(), bounds.max_y(), 0.0f, vp_w, vp_h, view, proj, s_tl_x, s_tl_y);
    bool has_c  = world_to_screen(bounds.center_x(), bounds.center_y(), 0.0f, vp_w, vp_h, view, proj, s_center_x, s_center_y);

    // 1. Corners (highest priority)
    if (has_bl && dist_sq(sx, sy, s_bl_x, s_bl_y) <= kCornerThreshSq) return BoundsHandle::CornerBL;
    if (has_br && dist_sq(sx, sy, s_br_x, s_br_y) <= kCornerThreshSq) return BoundsHandle::CornerBR;
    if (has_tl && dist_sq(sx, sy, s_tl_x, s_tl_y) <= kCornerThreshSq) return BoundsHandle::CornerTL;
    if (has_tr && dist_sq(sx, sy, s_tr_x, s_tr_y) <= kCornerThreshSq) return BoundsHandle::CornerTR;

    // 2. Edge midpoints
    float mid_left_x, mid_left_y, mid_right_x, mid_right_y, mid_bot_x, mid_bot_y, mid_top_x, mid_top_y;
    bool has_ml = world_to_screen(bounds.min_x(), bounds.center_y(), 0.0f, vp_w, vp_h, view, proj, mid_left_x, mid_left_y);
    bool has_mr = world_to_screen(bounds.max_x(), bounds.center_y(), 0.0f, vp_w, vp_h, view, proj, mid_right_x, mid_right_y);
    bool has_mb = world_to_screen(bounds.center_x(), bounds.min_y(), 0.0f, vp_w, vp_h, view, proj, mid_bot_x, mid_bot_y);
    bool has_mt = world_to_screen(bounds.center_x(), bounds.max_y(), 0.0f, vp_w, vp_h, view, proj, mid_top_x, mid_top_y);

    if (has_ml && dist_sq(sx, sy, mid_left_x, mid_left_y) <= kEdgePillThreshSq) return BoundsHandle::Left;
    if (has_mr && dist_sq(sx, sy, mid_right_x, mid_right_y) <= kEdgePillThreshSq) return BoundsHandle::Right;
    if (has_mb && dist_sq(sx, sy, mid_bot_x, mid_bot_y) <= kEdgePillThreshSq) return BoundsHandle::Bottom;
    if (has_mt && dist_sq(sx, sy, mid_top_x, mid_top_y) <= kEdgePillThreshSq) return BoundsHandle::Top;

    // 3. Center grab icon
    if (has_c && dist_sq(sx, sy, s_center_x, s_center_y) <= kCenterThreshSq) return BoundsHandle::Center;

    // 4. Ray-plane proximity along the 4 borders (Z = 0)
    float wx = 0.0f, wy = 0.0f;
    if (screen_to_world_xy(sx, sy, vp_w, vp_h, view, proj, wx, wy)) {
        const float min_x = bounds.min_x();
        const float max_x = bounds.max_x();
        const float min_y = bounds.min_y();
        const float max_y = bounds.max_y();

        const float margin = 10.0f;
        if (wy >= (min_y - margin) && wy <= (max_y + margin)) {
            float esx, esy;
            float clamped_wy = std::clamp(wy, min_y, max_y);
            if (world_to_screen(min_x, clamped_wy, 0.0f, vp_w, vp_h, view, proj, esx, esy)) {
                if (dist_sq(sx, sy, esx, esy) <= kEdgeLineThreshSq) return BoundsHandle::Left;
            }
            if (world_to_screen(max_x, clamped_wy, 0.0f, vp_w, vp_h, view, proj, esx, esy)) {
                if (dist_sq(sx, sy, esx, esy) <= kEdgeLineThreshSq) return BoundsHandle::Right;
            }
        }
        if (wx >= (min_x - margin) && wx <= (max_x + margin)) {
            float esx, esy;
            float clamped_wx = std::clamp(wx, min_x, max_x);
            if (world_to_screen(clamped_wx, min_y, 0.0f, vp_w, vp_h, view, proj, esx, esy)) {
                if (dist_sq(sx, sy, esx, esy) <= kEdgeLineThreshSq) return BoundsHandle::Bottom;
            }
            if (world_to_screen(clamped_wx, max_y, 0.0f, vp_w, vp_h, view, proj, esx, esy)) {
                if (dist_sq(sx, sy, esx, esy) <= kEdgeLineThreshSq) return BoundsHandle::Top;
            }
        }
    }

    return BoundsHandle::None;
}

void CameraBoundsGizmo::draw(QPainter& p,
                             const av::CameraBounds& bounds,
                             int vp_w, int vp_h,
                             const float view[16],
                             const float proj[16],
                             BoundsHandle hover,
                             BoundsHandle active,
                             bool selected) {
    if (!bounds.enabled || bounds.width <= 0 || bounds.height <= 0) return;

    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);

    const bool is_active = (active != BoundsHandle::None);
    const bool is_hovered = (hover != BoundsHandle::None);
    const QColor base_color = (selected || is_active)
                                  ? QColor(245, 158, 11)   // vibrant amber gold
                                  : (is_hovered ? QColor(56, 189, 248) : QColor(6, 182, 212)); // cyan

    float s_bl_x, s_bl_y, s_br_x, s_br_y, s_tr_x, s_tr_y, s_tl_x, s_tl_y;
    float s_center_x, s_center_y;

    bool has_bl = world_to_screen(bounds.min_x(), bounds.min_y(), 0.0f, vp_w, vp_h, view, proj, s_bl_x, s_bl_y);
    bool has_br = world_to_screen(bounds.max_x(), bounds.min_y(), 0.0f, vp_w, vp_h, view, proj, s_br_x, s_br_y);
    bool has_tr = world_to_screen(bounds.max_x(), bounds.max_y(), 0.0f, vp_w, vp_h, view, proj, s_tr_x, s_tr_y);
    bool has_tl = world_to_screen(bounds.min_x(), bounds.max_y(), 0.0f, vp_w, vp_h, view, proj, s_tl_x, s_tl_y);
    bool has_c  = world_to_screen(bounds.center_x(), bounds.center_y(), 0.0f, vp_w, vp_h, view, proj, s_center_x, s_center_y);

    // ── 1. If all 4 corners project, draw full 2D screen shroud & polygon ──
    if (has_bl && has_br && has_tr && has_tl) {
        QPolygonF quad;
        quad << QPointF(s_bl_x, s_bl_y) << QPointF(s_br_x, s_br_y)
             << QPointF(s_tr_x, s_tr_y) << QPointF(s_tl_x, s_tl_y);

        QPainterPath full_screen;
        full_screen.addRect(0, 0, vp_w, vp_h);
        QPainterPath camera_rect;
        camera_rect.addPolygon(quad);
        QPainterPath shroud = full_screen.subtracted(camera_rect);
        p.fillPath(shroud, QColor(10, 14, 20, selected ? 95 : 75));

        // Outer glow
        QPen glow_pen(QColor(base_color.red(), base_color.green(), base_color.blue(), 60), 5.0);
        p.setPen(glow_pen);
        p.setBrush(Qt::NoBrush);
        p.drawPolygon(quad);

        // Core crisp outline
        QPen border_pen(base_color, (selected || is_active || is_hovered) ? 2.5 : 1.8);
        p.setPen(border_pen);
        p.drawPolygon(quad);

        // 3x3 camera rule of thirds when selected
        if (selected || is_active) {
            QPen rule_pen(QColor(base_color.red(), base_color.green(), base_color.blue(), 45), 1.0, Qt::DashLine);
            p.setPen(rule_pen);
            for (int i = 1; i <= 2; ++i) {
                float f = i / 3.0f;
                float h1_x = s_tl_x * (1 - f) + s_bl_x * f;
                float h1_y = s_tl_y * (1 - f) + s_bl_y * f;
                float h2_x = s_tr_x * (1 - f) + s_br_x * f;
                float h2_y = s_tr_y * (1 - f) + s_br_y * f;
                p.drawLine(QPointF(h1_x, h1_y), QPointF(h2_x, h2_y));

                float v1_x = s_tl_x * (1 - f) + s_tr_x * f;
                float v1_y = s_tl_y * (1 - f) + s_tr_y * f;
                float v2_x = s_bl_x * (1 - f) + s_br_x * f;
                float v2_y = s_bl_y * (1 - f) + s_br_y * f;
                p.drawLine(QPointF(v1_x, v1_y), QPointF(v2_x, v2_y));
            }
        }
    }

    // ── 2. Edge Midpoint Grab Handles (Pills) ──
    auto draw_edge_pill = [&](float px, float py, BoundsHandle handle_id, bool vert, bool is_danger = false) {
        bool hov = (hover == handle_id);
        bool act = (active == handle_id);
        float pw = vert ? 6.0f : 16.0f;
        float ph = vert ? 16.0f : 6.0f;
        QRectF r(px - pw * 0.5f, py - ph * 0.5f, pw, ph);

        QColor fill = act ? QColor(255, 255, 255)
                          : (hov ? QColor(245, 158, 11) : (is_danger ? QColor(239, 68, 68) : base_color));
        p.setPen(QPen(QColor(15, 23, 42, 220), 1.2));
        p.setBrush(fill);
        p.drawRoundedRect(r, 2.5, 2.5);
    };

    float mid_left_x, mid_left_y, mid_right_x, mid_right_y, mid_bot_x, mid_bot_y, mid_top_x, mid_top_y;
    bool has_ml = world_to_screen(bounds.min_x(), bounds.center_y(), 0.0f, vp_w, vp_h, view, proj, mid_left_x, mid_left_y);
    bool has_mr = world_to_screen(bounds.max_x(), bounds.center_y(), 0.0f, vp_w, vp_h, view, proj, mid_right_x, mid_right_y);
    bool has_mb = world_to_screen(bounds.center_x(), bounds.min_y(), 0.0f, vp_w, vp_h, view, proj, mid_bot_x, mid_bot_y);
    bool has_mt = world_to_screen(bounds.center_x(), bounds.max_y(), 0.0f, vp_w, vp_h, view, proj, mid_top_x, mid_top_y);

    if (has_ml) draw_edge_pill(mid_left_x, mid_left_y, BoundsHandle::Left, true);
    if (has_mr) draw_edge_pill(mid_right_x, mid_right_y, BoundsHandle::Right, true);
    if (has_mb) draw_edge_pill(mid_bot_x, mid_bot_y, BoundsHandle::Bottom, false, true);
    if (has_mt) draw_edge_pill(mid_top_x, mid_top_y, BoundsHandle::Top, false);

    // ── 3. Corner Handles (Rounded Squares) ──
    auto draw_corner_handle = [&](float px, float py, BoundsHandle handle_id) {
        bool hov = (hover == handle_id);
        bool act = (active == handle_id);
        const float hs = (hov || act) ? 10.0f : 8.5f;
        QRectF r(px - hs * 0.5f, py - hs * 0.5f, hs, hs);

        QColor fill = act ? QColor(255, 255, 255) : (hov ? QColor(245, 158, 11) : QColor(248, 250, 252));
        p.setPen(QPen(base_color, 1.5));
        p.setBrush(fill);
        p.drawRoundedRect(r, 2.0, 2.0);
    };

    if (has_bl) draw_corner_handle(s_bl_x, s_bl_y, BoundsHandle::CornerBL);
    if (has_br) draw_corner_handle(s_br_x, s_br_y, BoundsHandle::CornerBR);
    if (has_tl) draw_corner_handle(s_tl_x, s_tl_y, BoundsHandle::CornerTL);
    if (has_tr) draw_corner_handle(s_tr_x, s_tr_y, BoundsHandle::CornerTR);

    // ── 4. Center Move Crosshair + Position Readout ──
    if (has_c) {
        bool c_hov = (hover == BoundsHandle::Center);
        bool c_act = (active == BoundsHandle::Center);
        float cr = (c_hov || c_act) ? 9.0f : 7.0f;
        p.setPen(QPen(QColor(15, 23, 42, 200), 1.5));
        p.setBrush(c_act ? QColor(245, 158, 11) : (c_hov ? QColor(255, 255, 255) : base_color));
        p.drawEllipse(QPointF(s_center_x, s_center_y), cr, cr);

        // Crosshair reticle
        p.setPen(QPen(c_act ? QColor(15, 23, 42) : QColor(255, 255, 255), 1.2));
        p.drawLine(QPointF(s_center_x - cr * 0.5f, s_center_y), QPointF(s_center_x + cr * 0.5f, s_center_y));
        p.drawLine(QPointF(s_center_x, s_center_y - cr * 0.5f), QPointF(s_center_x, s_center_y + cr * 0.5f));
    }

    // ── 5. Edge Label Badges (Abyss danger callout & extents) ──
    QFont label_font = p.font();
    label_font.setPixelSize(10);
    label_font.setBold(true);
    p.setFont(label_font);
    QFontMetrics lfm(label_font);

    auto draw_edge_badge = [&](float px, float py, const QString& text, const QColor& badge_color) {
        int tw = lfm.horizontalAdvance(text);
        int th = lfm.height();
        QRectF br(px - (tw + 12) * 0.5f, py - (th + 6) * 0.5f, tw + 12, th + 6);
        p.setPen(QPen(badge_color, 1.0));
        p.setBrush(QColor(15, 23, 42, 220));
        p.drawRoundedRect(br, 3.0, 3.0);
        p.setPen(badge_color);
        p.drawText(br, Qt::AlignCenter, text);
    };

    if (has_mb && (selected || is_hovered || is_active)) {
        draw_edge_badge(mid_bot_x, mid_bot_y + 16.0f,
                        QString("⚠️ Abyss (Death Pit) Y=%1").arg(bounds.min_y(), 0, 'f', 1),
                        QColor(239, 68, 68));
    }
    if (has_mt && (selected || is_hovered || is_active)) {
        draw_edge_badge(mid_top_x, mid_top_y - 16.0f,
                        QString("Ceiling Y=%1").arg(bounds.max_y(), 0, 'f', 1),
                        base_color);
    }
    if (has_ml && (selected || is_hovered || is_active)) {
        draw_edge_badge(mid_left_x - 30.0f, mid_left_y,
                        QString("Left X=%1").arg(bounds.min_x(), 0, 'f', 1),
                        base_color);
    }
    if (has_mr && (selected || is_hovered || is_active)) {
        draw_edge_badge(mid_right_x + 30.0f, mid_right_y,
                        QString("Right X=%1").arg(bounds.max_x(), 0, 'f', 1),
                        base_color);
    }

    // ── 6. Dimension Badge at Top ──
    {
        QString w_str = (std::abs(bounds.width - std::round(bounds.width)) < 0.05f)
                            ? QString::number(static_cast<int>(std::round(bounds.width)))
                            : QString::number(bounds.width, 'f', 1);
        QString h_str = (std::abs(bounds.height - std::round(bounds.height)) < 0.05f)
                            ? QString::number(static_cast<int>(std::round(bounds.height)))
                            : QString::number(bounds.height, 'f', 1);
        QString badge = QStringLiteral("Scene Bounds: %1 × %2").arg(w_str, h_str);

        int text_w = lfm.horizontalAdvance(badge);
        int text_h = lfm.height();
        float badge_w = static_cast<float>(text_w + 20);
        float badge_h = static_cast<float>(text_h + 8);

        float badge_x = has_c ? (s_center_x - badge_w * 0.5f) : (vp_w * 0.5f - badge_w * 0.5f);
        badge_x = std::clamp(badge_x, 12.0f, static_cast<float>(vp_w) - badge_w - 12.0f);
        float badge_y = 48.0f;
        if (has_mt && mid_top_y > 48.0f && mid_top_y < static_cast<float>(vp_h) - 40.0f) {
            badge_y = mid_top_y - badge_h - 14.0f;
            if (badge_y < 48.0f) badge_y = mid_top_y + 14.0f;
        }
        badge_y = std::clamp(badge_y, 48.0f, static_cast<float>(vp_h) - badge_h - 12.0f);

        QRectF badge_rect(badge_x, badge_y, badge_w, badge_h);

        p.setPen(QPen(base_color, 1.2));
        p.setBrush(QColor(15, 23, 42, 235));
        p.drawRoundedRect(badge_rect, 4.0, 4.0);

        p.setPen(QColor(241, 245, 249));
        p.drawText(badge_rect, Qt::AlignCenter, badge);
    }

    p.restore();
}

av::CameraBounds CameraBoundsGizmo::calculate_drag(const av::CameraBounds& initial,
                                                   BoundsHandle handle,
                                                   float world_dx, float world_dy,
                                                   float min_size) {
    av::CameraBounds b = initial;
    float new_min_x = b.x;
    float new_max_x = b.x + b.width;
    float new_min_y = b.y;
    float new_max_y = b.y + b.height;

    switch (handle) {
        case BoundsHandle::Center:
            b.x += world_dx;
            b.y += world_dy;
            return b;

        case BoundsHandle::Left:
            new_min_x += world_dx;
            if (new_max_x - new_min_x < min_size) new_min_x = new_max_x - min_size;
            break;

        case BoundsHandle::Right:
            new_max_x += world_dx;
            if (new_max_x - new_min_x < min_size) new_max_x = new_min_x + min_size;
            break;

        case BoundsHandle::Bottom:
            new_min_y += world_dy;
            if (new_max_y - new_min_y < min_size) new_min_y = new_max_y - min_size;
            break;

        case BoundsHandle::Top:
            new_max_y += world_dy;
            if (new_max_y - new_min_y < min_size) new_max_y = new_min_y + min_size;
            break;

        case BoundsHandle::CornerBL:
            new_min_x += world_dx;
            new_min_y += world_dy;
            if (new_max_x - new_min_x < min_size) new_min_x = new_max_x - min_size;
            if (new_max_y - new_min_y < min_size) new_min_y = new_max_y - min_size;
            break;

        case BoundsHandle::CornerBR:
            new_max_x += world_dx;
            new_min_y += world_dy;
            if (new_max_x - new_min_x < min_size) new_max_x = new_min_x + min_size;
            if (new_max_y - new_min_y < min_size) new_min_y = new_max_y - min_size;
            break;

        case BoundsHandle::CornerTL:
            new_min_x += world_dx;
            new_max_y += world_dy;
            if (new_max_x - new_min_x < min_size) new_min_x = new_max_x - min_size;
            if (new_max_y - new_min_y < min_size) new_max_y = new_min_y + min_size;
            break;

        case BoundsHandle::CornerTR:
            new_max_x += world_dx;
            new_max_y += world_dy;
            if (new_max_x - new_min_x < min_size) new_max_x = new_min_x + min_size;
            if (new_max_y - new_min_y < min_size) new_max_y = new_min_y + min_size;
            break;

        default:
            break;
    }

    b.x = new_min_x;
    b.y = new_min_y;
    b.width = new_max_x - new_min_x;
    b.height = new_max_y - new_min_y;
    return b;
}

} // namespace ruby::viewport
