// ============================================================================
// scmap_editor_view.cpp — Visual scmap canvas editor
// ============================================================================

#include "scmap_editor_view.h"
#include <QSignalBlocker>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QInputDialog>
#include <QMessageBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QToolButton>
#include <QStyle>
#include <QShortcut>
#include <QListWidget>
#include <QDialogButtonBox>
#include <QApplication>
#include <QSet>
#include <QRadialGradient>
#include <QLinearGradient>
#if defined(RUBY_NATIVE_SCMAP)
#include "caver/editor/MapEditorView.h"
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#endif
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QDialog>
#include <QFormLayout>
#include <QSpinBox>
#include <QCheckBox>
#include <cmath>
#include <algorithm>

static const char* DIR_NAMES[9] = { "", "E", "NE", "N", "NW", "W", "SW", "S", "SE" };
static const std::pair<double,double> DIR_VEC[9] = {
    {0,0}, {1,0}, {0.7071,-0.7071}, {0,-1}, {-0.7071,-0.7071},
    {-1,0}, {-0.7071,0.7071}, {0,1}, {0.7071,0.7071}
};

void ScmapEditorView::MapIcons::load() {
    if (loaded) return;
    const auto loadSprite = [](const char* resource) {
        // The resource crop follows OpenGL atlas scanline order.
        return QPixmap(QString::fromLatin1(resource)).transformed(QTransform::fromScale(1, -1));
    };
    node = loadSprite(":/map_icons/icons/ui_map_node.png");
    icon_town = loadSprite(":/map_icons/icons/ui_map_icon_town.png");
    icon_boss = loadSprite(":/map_icons/icons/ui_map_icon_boss.png");
    icon_portal = loadSprite(":/map_icons/icons/ui_map_icon_portal.png");
    icon_portal_big = loadSprite(":/map_icons/icons/ui_map_icon_portal_big.png");
    icon_treasure = loadSprite(":/map_icons/icons/ui_map_icon_treasure.png");
    icon_locked = loadSprite(":/map_icons/icons/ui_map_icon_locked.png");
    icon_checkmark = loadSprite(":/map_icons/icons/ui_map_icon_checkmark.png");
    icon_quest = loadSprite(":/map_icons/icons/ui_map_icon_quest.png");
    marker_selected = loadSprite(":/map_icons/icons/ui_map_marker_selected.png");
    marker_hero = loadSprite(":/map_icons/icons/ui_map_marker_hero.png");
    path = loadSprite(":/map_icons/icons/ui_map_path.png");
    loaded = true;
}

QPixmap ScmapEditorView::get_tinted_node(const QColor& zone_color) {
    m_icons.load();
    if (m_icons.node.isNull()) return QPixmap();

    QRgb key = zone_color.rgb();
    auto it = m_tinted_node_cache.find(key);
    if (it != m_tinted_node_cache.end()) return it.value();

    QImage img = m_icons.node.toImage().convertToFormat(QImage::Format_ARGB32);
    float zr = 0.58f + 0.42f * zone_color.redF();
    float zg = 0.58f + 0.42f * zone_color.greenF();
    float zb = 0.58f + 0.42f * zone_color.blueF();

    for (int y = 0; y < img.height(); ++y) {
        QRgb* line = reinterpret_cast<QRgb*>(img.scanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            QRgb p = line[x];
            int a = qAlpha(p);
            if (a > 0) {
                int r = std::clamp((int)(qRed(p) * zr), 0, 255);
                int g = std::clamp((int)(qGreen(p) * zg), 0, 255);
                int b = std::clamp((int)(qBlue(p) * zb), 0, 255);
                line[x] = qRgba(r, g, b, a);
            }
        }
    }

    QPixmap pix = QPixmap::fromImage(img);
    m_tinted_node_cache.insert(key, pix);
    return pix;
}

ScmapEditorView::ScmapEditorView(QWidget* parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);

    m_zone_colors = {
        QColor(0x3B, 0x82, 0xF6), // Blue
        QColor(0x10, 0xB9, 0x81), // Emerald
        QColor(0xF5, 0x9E, 0x0B), // Amber
        QColor(0x8B, 0x5C, 0xF6), // Purple
        QColor(0xEC, 0x48, 0x99), // Pink
        QColor(0x06, 0xB6, 0xD4), // Cyan
        QColor(0x84, 0xCC, 0x16), // Lime
        QColor(0xF9, 0x73, 0x16), // Orange
    };

    setup_toolbar();
}

void ScmapEditorView::setup_toolbar() {
    m_toolbar = new QWidget(this);
    m_toolbar->setAutoFillBackground(true);
    m_toolbar->setObjectName("scmapToolbar");
    auto* tb_layout = new QHBoxLayout(m_toolbar);
    tb_layout->setContentsMargins(8, 4, 8, 4);
    tb_layout->setSpacing(6);

    const auto tool = [&](const QString& symbol, const QString& description) {
        auto* button = new QToolButton(m_toolbar);
        button->setText(symbol);
        button->setToolTip(description);
        button->setAccessibleName(description);
        button->setAutoRaise(true);
        button->setMinimumSize(28, 28);
        tb_layout->addWidget(button);
        return button;
    };

    m_select_btn = tool(QStringLiteral("↖"), tr("Select levels (V)"));
    m_move_btn = tool(QStringLiteral("✥"), tr("Move levels (M) · linked levels snap to eight directions"));
    m_connect_btn = tool(QStringLiteral("↔"), tr("Link levels by dragging, or Shift-drag from Select"));
    m_select_btn->setCheckable(true);
    m_move_btn->setCheckable(true);
    m_connect_btn->setCheckable(true);
    connect(m_select_btn, &QToolButton::clicked, this, [this] { set_tool(Tool::Select); });
    connect(m_move_btn, &QToolButton::clicked, this, [this] { set_tool(Tool::Move); });
    connect(m_connect_btn, &QToolButton::clicked, this, [this] { set_tool(Tool::Link); });

    m_add_node_btn = tool(QStringLiteral("+"), tr("Add level (A)"));
    connect(m_add_node_btn, &QToolButton::clicked, this, [this] {
        if (!m_selected_node.isEmpty()) add_connected_node_dialog(m_selected_node);
        else add_node_dialog(screen_to_world(view_center()));
    });
    m_add_zone_btn = tool(QStringLiteral("▤"), tr("Add zone"));
    connect(m_add_zone_btn, &QToolButton::clicked, this, &ScmapEditorView::add_zone_dialog);
    m_toggle_interiors_btn = tool(QStringLiteral("⬡"), tr("Show interior levels separately"));
    m_toggle_interiors_btn->setCheckable(true);
    m_toggle_interiors_btn->setChecked(m_show_interiors);
    connect(m_toggle_interiors_btn, &QToolButton::toggled, this, &ScmapEditorView::toggle_interiors);
    m_del_btn = tool(QStringLiteral("×"), tr("Delete selected level (Delete)"));
    connect(m_del_btn, &QToolButton::clicked, this, &ScmapEditorView::delete_selected);

    tb_layout->addSpacing(4);
    m_fit_btn = tool(QStringLiteral("⌗"), tr("Frame visible levels (F)"));
    connect(m_fit_btn, &QToolButton::clicked, this, &ScmapEditorView::fit_view);
    auto* zoomOut = tool(QStringLiteral("−"), tr("Zoom out (−)"));
    connect(zoomOut, &QToolButton::clicked, this, &ScmapEditorView::zoom_out);
    m_zoom_btn = tool(QStringLiteral("100%"), tr("Reset zoom (Ctrl+0)"));
    connect(m_zoom_btn, &QToolButton::clicked, this, &ScmapEditorView::zoom_reset);
    auto* zoomIn = tool(QStringLiteral("+"), tr("Zoom in (+)"));
    connect(zoomIn, &QToolButton::clicked, this, &ScmapEditorView::zoom_in);

#if defined(RUBY_NATIVE_SCMAP)
    m_issues_btn = tool(QStringLiteral("!"), tr("Check map links and placement"));
    connect(m_issues_btn, &QToolButton::clicked, this, &ScmapEditorView::show_issues);
    auto* route = tool(QStringLiteral("⇢"), tr("Test a route from the selected level"));
    connect(route, &QToolButton::clicked, this, &ScmapEditorView::test_route);
#else
    m_layout_btn = tool(QStringLiteral("⟳"), tr("Recompute layout"));
    connect(m_layout_btn, &QToolButton::clicked, this, &ScmapEditorView::auto_layout);
#endif

    m_zone_filter_combo = new QComboBox(m_toolbar);
    m_zone_filter_combo->addItem(tr("All zones"), "");
    m_zone_filter_combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_zone_filter_combo->setMinimumContentsLength(9);
    m_zone_filter_combo->setMaximumWidth(160);
    connect(m_zone_filter_combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        set_zone_filter(m_zone_filter_combo->itemData(idx).toString());
    });
    tb_layout->addWidget(m_zone_filter_combo);

    m_search_input = new QLineEdit(m_toolbar);
    m_search_input->setPlaceholderText(tr("Filter levels…"));
    m_search_input->setClearButtonEnabled(true);
    m_search_input->setMinimumWidth(74);
    m_search_input->setMaximumWidth(160);
    connect(m_search_input, &QLineEdit::textChanged, this, &ScmapEditorView::set_search_filter);
    tb_layout->addWidget(m_search_input);

    tb_layout->addStretch();

    m_stats_label = new QLabel(m_toolbar);
    m_stats_label->setProperty("role", "muted");
    tb_layout->addWidget(m_stats_label);
    set_tool(Tool::Select);
}

void ScmapEditorView::set_tool(Tool tool) {
    m_tool = tool;
    m_select_btn->setChecked(tool == Tool::Select);
    m_move_btn->setChecked(tool == Tool::Move);
    m_connect_btn->setChecked(tool == Tool::Link);
    m_add_node_btn->setEnabled(tool != Tool::Move);
    m_add_zone_btn->setEnabled(tool != Tool::Move);
    m_del_btn->setEnabled(tool != Tool::Move);
    m_dragging_connection = m_dragging_node = m_snap_active = false;
    const auto cursor = tool == Tool::Link ? Qt::CrossCursor
                     : tool == Tool::Move ? Qt::SizeAllCursor : Qt::ArrowCursor;
    setCursor(cursor);
    emit moveModeChanged(tool == Tool::Move);
    update();
}

void ScmapEditorView::update_toolbar_stats() {
    int total_levels = 0;
    int total_treasures = 0;
    for (const auto& z : m_map.zones) {
        total_levels += (int)z.nodes.size();
        for (const auto& n : z.nodes) {
            total_treasures += n.num_treasures;
        }
    }
    m_stats_label->setText(
        tr("%1 levels · %2 zones")
            .arg(total_levels)
            .arg(m_map.zones.size())
    );

    m_stats_label->setToolTip(tr("%1 treasures").arg(total_treasures));

    const QSignalBlocker block(m_zone_filter_combo);
    m_zone_filter_combo->clear();
    m_zone_filter_combo->addItem(tr("All Zones"), "");
    for (const auto& zone : m_map.zones) {
        const auto name = QString::fromStdString(zone.name);
        const auto title = QString::fromStdString(zone.title);
        m_zone_filter_combo->addItem(title.isEmpty() ? name : tr("%1 (%2)").arg(title, name), name);
    }
    const int index = m_zone_filter_combo->findData(m_zone_filter);
    if (index < 0) m_zone_filter.clear();
    m_zone_filter_combo->setCurrentIndex(qMax(0, index));
}

void ScmapEditorView::load_map(const scmap::ScMap& map) {
    m_map = map;
    m_valid_document = true;
    m_toolbar->setEnabled(true);
    m_original_bytes.clear();
    m_clean_map.clear();
    m_node_positions.clear();
    m_minimap_rect = {};
    m_route.clear();
    m_selected_node.clear();
    m_hovered_node.clear();
    m_undo_stack.clear();
    m_redo_stack.clear();
    rebuild_layout();
    mark_clean();
    update_toolbar_stats();
    m_frame_on_show = !isVisible();
    fit_view();
}

bool ScmapEditorView::load_bytes(const QByteArray& data) {
    try {
        load_map(scmap::decode(data));
        m_original_bytes = data;
        return true;
    } catch (const std::exception&) {
        load_map({});
        m_valid_document = false;
        m_toolbar->setEnabled(false);
        update();
        return false;
    }
}

bool ScmapEditorView::open_document(const QString& path, const QByteArray& bytes, bool readable) {
    if (m_document_path == path && m_valid_document &&
        (m_modified || (readable && bytes == m_original_bytes))) return true;

    if (!m_document_path.isEmpty() && m_document_path != path && m_valid_document) {
        m_open_maps.insert(m_document_path, {m_original_bytes, m_clean_map, std::move(m_map),
            std::move(m_undo_stack), std::move(m_redo_stack), m_selected_node, m_zone_filter,
            m_search_filter, m_origin, m_zoom, m_show_interiors, m_modified});
    }

    m_document_path = path;
    if (!readable) {
        load_map({});
        m_valid_document = false;
        m_toolbar->setEnabled(false);
        return false;
    }
    if (!m_open_maps.contains(path)) return load_bytes(bytes);
    auto state = m_open_maps.take(path);
    if (!state.modified && state.bytes != bytes) return load_bytes(bytes);
    load_map(state.map);
    m_original_bytes = state.bytes;
    m_clean_map = state.clean;
    m_undo_stack = std::move(state.undo);
    m_redo_stack = std::move(state.redo);
    m_selected_node = state.selection;
    m_zone_filter = state.zone;
    m_search_input->setText(state.search);
    toggle_interiors(state.showInteriors);
    update_toolbar_stats();
    zoom_at(state.zoom, view_center());
    m_origin = state.origin;
    m_modified = state.modified;
    m_frame_on_show = false;
    update();
    return true;
}

void ScmapEditorView::forget_document(const QString& path) {
    m_open_maps.remove(path);
    if (m_document_path == path) {
        m_document_path.clear();
        load_map({});
    }
}

const scmap::ScMap& ScmapEditorView::get_map() const { return m_map; }
bool ScmapEditorView::is_modified() const { return m_modified; }

QByteArray ScmapEditorView::save_bytes() const {
    const auto data = scmap::encode_bytes(m_map);
    return data == m_clean_map && !m_original_bytes.isNull() ? m_original_bytes : data;
}

void ScmapEditorView::mark_clean() {
    m_original_bytes = save_bytes();
    m_clean_map = scmap::encode_bytes(m_map);
    m_modified = false;
}

void ScmapEditorView::record_change() {
    m_route.clear();
    m_modified = scmap::encode_bytes(m_map) != m_clean_map;
    update();
    emit mapModified();
}

void ScmapEditorView::select_node(const QString& name) {
    m_selected_node = find_node(name) ? name : QString();
    emit nodeSelected(m_selected_node);
    update();
}

void ScmapEditorView::begin_inspector_edit() {
    push_undo();
}

void ScmapEditorView::finish_inspector_edit(const QString& node) {
    if (!node.isEmpty())
        m_selected_node = node;
    rebuild_layout();
    record_change();
}

void ScmapEditorView::set_zone_filter(const QString& zone_name) {
    m_zone_filter = zone_name;
    update();
}

void ScmapEditorView::set_search_filter(const QString& text) {
    m_search_filter = text.trimmed().toLower();
    update();
}

void ScmapEditorView::toggle_interiors(bool show) {
    m_show_interiors = show;
    if (m_toggle_interiors_btn->isChecked() != show)
        m_toggle_interiors_btn->setChecked(show);
    update();
}

void ScmapEditorView::rebuild_layout() {
    m_layout = scmap::compute(m_map);
#if defined(RUBY_NATIVE_SCMAP)
    if (m_issues_btn) {
        m_issues_btn->setText(QString::number(m_layout.issues.size()) + QStringLiteral(" !"));
        m_issues_btn->setToolTip(tr("Map checks · %1 findings").arg(m_layout.issues.size()));
    }
#endif

    // Sync m_node_positions
    QVector<NodePos> next_positions;
    for (const auto& ln : m_layout.nodes) {
#if !defined(RUBY_NATIVE_SCMAP)
        bool preserved = false;
        for (const auto& old : m_node_positions) {
            if (old.id == ln.id) {
                next_positions.push_back(old);
                preserved = true;
                break;
            }
        }
        if (!preserved)
#endif
        {
            double nx = ln.x;
            double ny = ln.y;
            if (ln.hidden && !ln.parent.isEmpty() && ln.hid_idx > 0) {
                int idx = ln.hid_idx;
                double angle = (idx % 2 == 1) ? (M_PI * 0.25 * ((idx + 1) / 2)) : (-M_PI * 0.25 * (idx / 2));
                nx += std::cos(angle) * 0.65;
                ny += std::sin(angle) * 0.65;
            }
            next_positions.push_back(NodePos(ln.id, nx, ny));
        }
    }
    m_node_positions = next_positions;
    recompute_zone_colors();
    update_toolbar_stats();
}

void ScmapEditorView::recompute_zone_colors() {
    m_zone_color_map.clear();
    for (int i = 0; i < (int)m_map.zones.size(); ++i) {
        const QString name = QString::fromStdString(m_map.zones[i].name);
        m_zone_color_map[name] = m_zone_colors[i % m_zone_colors.size()];
    }
}

QPointF ScmapEditorView::world_to_screen(double wx, double wy) const {
    return QPointF(m_origin.x() + wx * m_zoom, m_origin.y() + wy * m_zoom);
}

QPointF ScmapEditorView::screen_to_world(const QPointF& sp) const {
    return QPointF((sp.x() - m_origin.x()) / m_zoom, (sp.y() - m_origin.y()) / m_zoom);
}

QString ScmapEditorView::node_at(const QPointF& sp) const {
#if defined(RUBY_NATIVE_SCMAP)
    const double base_r = 22.0 * m_zoom / 54.0;
#else
    const double scale = std::clamp(m_zoom / 80.0, 0.13, 3.5);
    const double base_r = NODE_RADIUS * scale;
#endif
    const double r2 = (base_r + 4.0) * (base_r + 4.0);

    const auto visible = compute_visibility();
    QString hit;
    double nearest = r2;
    for (int i = m_node_positions.size() - 1; i >= 0; --i) {
        if (!visible[i]) continue;
        const auto& node = m_layout.nodes[i];
        const auto& position = m_node_positions[i];
        const QPointF offset = sp - world_to_screen(position.wx, position.wy);
        const double distance = QPointF::dotProduct(offset, offset);
        if (distance < nearest && distance <= (node.hidden ? r2 * 0.55 : r2)) {
            nearest = distance;
            hit = position.id;
        }
    }
    return hit;
}

bool ScmapEditorView::is_in_minimap(const QPointF& sp) const {
    return m_minimap_rect.contains(sp);
}

QRectF ScmapEditorView::minimap_content() const {
    return m_minimap_rect.adjusted(10, 16, -10, -10);
}

QRectF ScmapEditorView::minimap_world_bounds() const {
    if (m_node_positions.isEmpty()) return {};
    const auto& first = m_node_positions.front();
    double left = first.wx, right = first.wx, top = first.wy, bottom = first.wy;
    for (const auto& node : m_node_positions) {
        left = std::min(left, node.wx);
        right = std::max(right, node.wx);
        top = std::min(top, node.wy);
        bottom = std::max(bottom, node.wy);
    }
    return QRectF(QPointF(left - 2, top - 2), QPointF(right + 2, bottom + 2));
}

void ScmapEditorView::pan_minimap_to(const QPointF& point) {
    const auto world = minimap_world_bounds();
    const auto content = minimap_content();
    if (!world.isValid() || !content.isValid()) return;
    const double x = std::clamp((point.x() - content.left()) / content.width(), 0.0, 1.0);
    const double y = std::clamp((point.y() - content.top()) / content.height(), 0.0, 1.0);
    m_origin = view_center() - QPointF(world.left() + x * world.width(),
                                       world.top() + y * world.height()) * m_zoom;
    update();
}

QVector<bool> ScmapEditorView::compute_visibility() const {
    QVector<bool> visible(m_node_positions.size(), true);
    for (int i = 0; i < visible.size(); ++i) {
        const auto& node = m_layout.nodes[i];
        visible[i] = (m_show_interiors || !node.hidden) &&
            (m_zone_filter.isEmpty() || node.zone == m_zone_filter) &&
            (m_search_filter.isEmpty() || node.id.contains(m_search_filter, Qt::CaseInsensitive) ||
             node.title.contains(m_search_filter, Qt::CaseInsensitive) ||
             node.zone.contains(m_search_filter, Qt::CaseInsensitive));
    }
    return visible;
}

int ScmapEditorView::calculate_direction(double dx, double dy) const {
    // dy is down on screen/canvas, so up is -dy
    double angle = std::atan2(-dy, dx); // [-pi, pi]
    if (angle < 0.0) angle += 2.0 * M_PI;
    int sector = (int)std::round(angle / (M_PI / 4.0));
    sector = (sector % 8) + 1; // 1=E, 2=NE, 3=N, 4=NW, 5=W, 6=SW, 7=S, 8=SE
    return sector;
}

void ScmapEditorView::draw_grid(QPainter& p) {
    if (m_zoom < 30) return;

    p.setPen(QPen(QColor(0x1e, 0x24, 0x33), 1));
    double step = m_zoom;
    double ox = std::fmod(m_origin.x(), step);
    double oy = std::fmod(m_origin.y(), step);

    for (double x = ox; x < width(); x += step) {
        p.drawLine(QPointF(x, TOOLBAR_HEIGHT), QPointF(x, height()));
    }
    for (double y = oy; y < height(); y += step) {
        if (y >= TOOLBAR_HEIGHT) {
            p.drawLine(QPointF(0, y), QPointF(width(), y));
        }
    }

    // Grid dots / crosses at intersections
    p.setPen(QPen(QColor(0x33, 0x41, 0x55), 1.5));
    for (double x = ox; x < width(); x += step) {
        for (double y = oy; y < height(); y += step) {
            if (y >= TOOLBAR_HEIGHT) {
                p.drawLine(QPointF(x - 2, y), QPointF(x + 2, y));
                p.drawLine(QPointF(x, y - 2), QPointF(x, y + 2));
            }
        }
    }
}

void ScmapEditorView::draw_edges(QPainter& p, const QVector<bool>& visible) {
    p.setRenderHint(QPainter::Antialiasing);

#if defined(RUBY_NATIVE_SCMAP)
    const double scale = m_zoom / 54.0;
    const auto& edges = m_show_interiors ? m_layout.edges : m_layout.game_edges;
    for (const auto& edge : edges) {
        const auto from = m_layout.by_name.find(edge.a.toStdString());
        const auto to = m_layout.by_name.find(edge.b.toStdString());
        if (from == m_layout.by_name.end() || to == m_layout.by_name.end()) continue;
        const auto& a = *from->second;
        const auto& b = *to->second;
        if (!m_show_interiors && (a.hidden || b.hidden)) continue;

        const auto fromIndex = from->second - m_layout.nodes.data();
        const auto toIndex = to->second - m_layout.nodes.data();
        const auto& pa = m_node_positions[fromIndex];
        const auto& pb = m_node_positions[toIndex];
        const auto start = world_to_screen(pa.wx, pa.wy);
        const auto end = world_to_screen(pb.wx, pb.wy);
        const QLineF line(start, end);
        const int i = m_route.indexOf(edge.a);
        const int j = m_route.indexOf(edge.b);
        const bool onRoute = i >= 0 && j >= 0 && std::abs(i - j) == 1;
        const bool selected = edge.a == m_selected_node || edge.b == m_selected_node;
        if (!edge.draws_in_game && !m_show_interiors && !onRoute) continue;
        if (!QRectF(start, end).normalized().adjusted(-8, -8, 8, 8).intersects(rect())) continue;
        const auto fromScale = a.hidden ? 0.62f : 1.0f;
        const auto toScale = b.hidden ? 0.62f : 1.0f;
        const auto art = Caver::MapEditorView::ComposePath(line.length() / scale, fromScale, toScale);
        if (art.width == 0) continue;

        p.save();
        p.translate(start);
        p.rotate(-line.angle());
        const double x = art.start * scale;
        const double width = (art.end - art.start) * scale;
        const double cap = art.cap * scale;
        const double height = art.width * scale;
        const bool inFilter = visible[fromIndex] && visible[toIndex];
        if (!inFilter) p.setOpacity(0.18);
        if (edge.draws_in_game && !m_icons.path.isNull()) {
            const auto& pixmap = m_icons.path;
            const double u = pixmap.width() * art.capLeftUV;
            const double v = pixmap.width() * art.capRightUV;
            const double y = -height / 2;
            p.drawPixmap(QRectF(x - cap, y, cap * 2, height), pixmap, QRectF(0, 0, u, pixmap.height()));
            p.drawPixmap(QRectF(x + cap, y, width - cap * 2, height), pixmap, QRectF(u, 0, v - u, pixmap.height()));
            p.drawPixmap(QRectF(x + width - cap, y, cap * 2, height), pixmap, QRectF(v, 0, pixmap.width() - v, pixmap.height()));
        }
        if ((!edge.draws_in_game || onRoute || selected) && (m_show_interiors || onRoute || selected)) {
            const auto color = onRoute || selected ? QColor(236, 193, 112) : QColor(154, 162, 172, 170);
            p.setPen(QPen(color, onRoute ? 2.5 : 1.0, edge.draws_in_game ? Qt::SolidLine : Qt::DashLine));
            p.drawLine(QPointF(x, 0), QPointF(x + width, 0));
        }
        if ((edge.forward != edge.backward) && (m_show_interiors || onRoute || selected) && width > 12) {
            const double center = x + width / 2;
            const double direction = edge.forward ? 1 : -1;
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(246, 222, 170));
            p.drawPolygon(QPolygonF{QPointF(center + direction * 4, 0),
                                    QPointF(center - direction * 4, -3),
                                    QPointF(center - direction * 4, 3)});
        }
        p.restore();
    }
#else
    QHash<QString, int> idx_map;
    for (int i = 0; i < m_node_positions.size(); ++i) {
        idx_map[m_node_positions[i].id] = i;
    }

    QHash<QString, const scmap::LayoutNode*> layout_map;
    for (const auto& ln : m_layout.nodes) layout_map[ln.id] = &ln;

    double scale = std::clamp(m_zoom / 80.0, 0.13, 3.5);

    for (const auto& edge : m_layout.edges) {
        int ia = idx_map.value(edge.a, -1);
        int ib = idx_map.value(edge.b, -1);
        if (ia < 0 || ib < 0) continue;

        const auto* ln_a = layout_map.value(edge.a, nullptr);
        const auto* ln_b = layout_map.value(edge.b, nullptr);
        if ((ln_a && ln_a->hidden && !m_show_interiors) || (ln_b && ln_b->hidden && !m_show_interiors)) {
            continue; // Skip interior links in game-accurate view
        }

        QPointF sa = world_to_screen(m_node_positions[ia].wx, m_node_positions[ia].wy);
        QPointF sb = world_to_screen(m_node_positions[ib].wx, m_node_positions[ib].wy);

        QPointF dir = sb - sa;
        double len = std::hypot(dir.x(), dir.y());
        if (len < 0.01) continue;
        dir /= len;

        double r_a = (ln_a && ln_a->hidden ? 18.0 : 25.0) * scale;
        double r_b = (ln_b && ln_b->hidden ? 18.0 : 25.0) * scale;
        if (len <= r_a + r_b) continue;

        QPointF p_start = sa + dir * r_a;
        QPointF p_end   = sb - dir * r_b;

        bool vis_a = ia < visible.size() ? visible[ia] : true;
        bool vis_b = ib < visible.size() ? visible[ib] : true;
        const int routeIndex = m_route.indexOf(edge.a);
        const int routeOther = m_route.indexOf(edge.b);
        const bool onRoute = routeIndex >= 0 && routeOther >= 0 && std::abs(routeIndex - routeOther) == 1;
        const bool is_sel = onRoute || edge.a == m_selected_node || edge.b == m_selected_node;

        // 1. Dark outer drop shadow
        p.setPen(QPen(QColor(0x0a, 0x0f, 0x1d, 180), 5.5 * scale, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(p_start, p_end);

        // 2. Main stone path line
        QColor edge_color = is_sel ? QColor(0xed, 0xc8, 0x71) : ((vis_a && vis_b) ? QColor(0x64, 0x74, 0x8b) : QColor(0x33, 0x41, 0x55));
        double width_line = is_sel ? 3.5 * scale : 2.6 * scale;
        p.setPen(QPen(edge_color, width_line, edge.draws_in_game ? Qt::SolidLine : Qt::DashLine, Qt::RoundCap));
        p.drawLine(p_start, p_end);

        // 3. Inner stone dotted pavers (authentic texture)
        QColor inner_color = is_sel ? QColor(0xba, 0xe6, 0xfd) : QColor(0x94, 0xa3, 0xb8, 140);
        p.setPen(QPen(inner_color, 1.4 * scale, Qt::DashLine, Qt::FlatCap));
        p.drawLine(p_start, p_end);

        if (edge.forward != edge.backward) {
            const QPointF travel = edge.forward ? dir : -dir;
            const QPointF across(-travel.y(), travel.x());
            const QPointF midpoint = (p_start + p_end) / 2;
            const double size = 6 * scale;
            QPolygonF arrow;
            arrow << midpoint + travel * size
                  << midpoint - travel * size + across * size * 0.7
                  << midpoint - travel * size - across * size * 0.7;
            p.setPen(Qt::NoPen);
            p.setBrush(edge_color);
            p.drawPolygon(arrow);
        }
    }
#endif
}

void ScmapEditorView::draw_nodes(QPainter& p, const QVector<bool>& visible) {
    m_icons.load();
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

#if defined(RUBY_NATIVE_SCMAP)
    using Art = Caver::MapEditorView::Art;
    const auto texture = [&](Art art) -> const QPixmap& {
        switch (art) {
        case Art::Town: return m_icons.icon_town;
        case Art::Boss: return m_icons.icon_boss;
        case Art::Portal: return m_icons.icon_portal;
        case Art::Treasure: return m_icons.icon_treasure;
        case Art::Selection: return m_icons.marker_selected;
        case Art::Hex: return m_icons.node;
        }
        return m_icons.node;
    };
    const double scale = m_zoom / 54.0;
    const auto draw = [&](Art art, const QPointF& center, double size) {
        const auto& image = texture(art);
        if (image.isNull()) return;
        const QSizeF fit(image.width() * size * 0.5, image.height() * size * 0.5);
        p.drawPixmap(QRectF(center - QPointF(fit.width() / 2, fit.height() / 2), fit), image, image.rect());
    };
    p.save();
    p.setClipRect(QRect(0, TOOLBAR_HEIGHT, width(), height() - TOOLBAR_HEIGHT));
    for (bool interiors : {false, true}) {
        for (int i = 0; i < m_node_positions.size(); ++i) {
            const auto& position = m_node_positions[i];
            const auto& node = m_layout.nodes[i];
            if (node.hidden != interiors || (interiors && !m_show_interiors)) continue;
            const auto center = world_to_screen(position.wx, position.wy);
            const bool selected = position.id == m_selected_node;
            const auto art = Caver::MapEditorView::ComposeNode(node.type, node.has_portal,
                node.treasures, interiors, selected, !visible[i]);
            const double radius = art.radius * scale;
            if (!rect().intersects(QRectF(center - QPointF(radius + 70, radius + 25),
                                         QSizeF((radius + 70) * 2, (radius + 25) * 2)).toAlignedRect()))
                continue;
            p.setOpacity(art.opacity);
            draw(Art::Hex, center, art.scale * scale);
            if (art.emblem != Art::Hex)
                draw(art.emblem, center, art.scale * scale);
            for (const auto& badge : art.badges)
                draw(badge.art, center + QPointF(badge.x, badge.y) * scale, art.scale * scale);
            if (art.selected || m_route.contains(node.id)) {
                p.setOpacity(1);
                draw(Art::Selection, center, art.scale * scale);
            } else if (node.id == m_hovered_node) {
                p.setOpacity(0.55);
                draw(Art::Selection, center, art.scale * scale);
            }
            if (m_show_interiors && !interiors && visible[i] && (m_zoom >= 88 || selected)) {
                p.setOpacity(1);
                p.setPen(QColor(233, 221, 191));
                const auto label = p.fontMetrics().elidedText(node.title, Qt::ElideRight, 145);
                p.drawText(QRectF(center.x() - 76, center.y() + radius + 2, 152, 20),
                           Qt::AlignTop | Qt::AlignHCenter, label);
            }
        }
    }
    p.restore();
#else
    double scale = std::clamp(m_zoom / 80.0, 0.13, 3.5);
    const double base_size = NODE_BASE_SIZE; // 57.0 authentic CaverEngine hex dimensions
    const double node_w = base_size * scale;
    const double node_h = base_size * scale;
    const double node_r = node_w * 0.5;

    QHash<QString, const scmap::LayoutNode*> layout_map;
    for (const auto& ln : m_layout.nodes) {
        layout_map[ln.id] = &ln;
    }

    // First pass: Draw dashed leader lines from hidden sub-rooms to parent
    if (m_show_interiors) {
        for (int i = 0; i < m_node_positions.size(); ++i) {
            const auto& np = m_node_positions[i];
            const scmap::LayoutNode* ln = layout_map.value(np.id, nullptr);
            if (!ln || !ln->hidden || ln->parent.isEmpty()) continue;

            QPointF child_sc = world_to_screen(np.wx, np.wy);
            QPointF parent_world = node_world_pos(ln->parent);
            QPointF parent_sc = world_to_screen(parent_world.x(), parent_world.y());

            p.setPen(QPen(QColor(0x94, 0xa3, 0xb8, 120), 1.4, Qt::DashLine));
            p.drawLine(parent_sc, child_sc);
        }
    }

    // Second pass: Draw nodes
    for (int i = 0; i < m_node_positions.size(); ++i) {
        const auto& np = m_node_positions[i];
        const scmap::LayoutNode* ln = layout_map.value(np.id, nullptr);

        bool hidden = ln ? ln->hidden : false;
        if (hidden && !m_show_interiors) {
            continue; // Game view: interior sub-rooms merged into parent hex!
        }

        QPointF sc = world_to_screen(np.wx, np.wy);

        // Frustum culling
        QRectF bounds(sc.x() - node_r - 40, sc.y() - node_r - 40, (node_r + 40) * 2, (node_r + 55) * 2);
        if (!rect().intersects(bounds.toRect())) continue;

        bool vis = i < visible.size() ? visible[i] : true;
        bool sel = (np.id == m_selected_node);
        bool hov = (np.id == m_hovered_node);

        QColor zone_color = QColor(0x3B, 0x82, 0xF6);
        bool has_portal = false;
        int type = 0;
        int treasures = 0;
        int xp_level = -1;
        QString title = np.id;

        if (ln) {
            zone_color = m_zone_color_map.value(ln->zone, zone_color);
            has_portal = ln->has_portal;
            type       = ln->type;
            title      = ln->title.isEmpty() ? ln->id : ln->title;
            treasures  = ln->treasures; // Accurate in-game treasure count (includes extra from hidden children!)
        }

        // XP Level from raw node
        for (const auto& z : m_map.zones) {
            for (const auto& n : z.nodes) {
                if (n.level_name == np.id.toStdString()) {
                    if (n.has_experience_level) xp_level = n.experience_level;
                    break;
                }
            }
        }

        // Hidden child nodes scale down slightly
        double cur_scale = hidden ? scale * 0.72 : scale;
        double cur_w = base_size * cur_scale;
        double cur_h = base_size * cur_scale;
        double cur_r = cur_w * 0.5;
        QRectF node_rect(sc.x() - cur_r, sc.y() - cur_r, cur_w, cur_h);

        // 1. Outer Soft Shadow
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 75));
        p.drawEllipse(sc + QPointF(0, 3 * cur_scale), cur_r * 0.9, cur_r * 0.85);

        // 2. Center Glow / Aura
        if (type == 1) { // Town: Golden warm aura
            p.setBrush(QColor(0xf5, 0x9e, 0x0b, 50));
            p.drawEllipse(sc, cur_r * 1.25, cur_r * 1.25);
        } else if (type == 2) { // Waypoint: Cyan portal glow
            p.setBrush(QColor(0x06, 0xb6, 0xd4, 55));
            p.drawEllipse(sc, cur_r * 1.25, cur_r * 1.25);
        } else if (type == 3) { // Boss: Crimson danger aura
            p.setBrush(QColor(0xef, 0x44, 0x44, 60));
            p.drawEllipse(sc, cur_r * 1.25, cur_r * 1.25);
        } else {
            p.setBrush(QColor(zone_color.red(), zone_color.green(), zone_color.blue(), 30));
            p.drawEllipse(sc, cur_r * 1.15, cur_r * 1.15);
        }

        // 3. Authentic Hexagon Sprite (ui_map_node)
        QPixmap tinted_node = get_tinted_node(zone_color);
        if (!vis) {
            p.setOpacity(0.35);
        } else if (hidden) {
            p.setOpacity(0.85);
        } else {
            p.setOpacity(1.0);
        }

        if (!tinted_node.isNull()) {
            p.drawPixmap(node_rect, tinted_node, tinted_node.rect());
        }

        if (hidden) {
            p.setPen(QPen(QColor(0x94, 0xa3, 0xb8, 200), 1.5, Qt::DashLine));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(sc, cur_r * 0.9, cur_r * 0.9);
        }

        // 4. Center Icon Emblem
        if (type == 1 && !m_icons.icon_town.isNull()) { // Town
            p.drawPixmap(node_rect, m_icons.icon_town, m_icons.icon_town.rect());
        } else if (type == 3 && !m_icons.icon_boss.isNull()) { // Boss
            p.drawPixmap(node_rect, m_icons.icon_boss, m_icons.icon_boss.rect());
        } else if (type == 2 && !m_icons.icon_portal_big.isNull()) { // Waypoint Portal
            double pw = 24.0 * cur_scale;
            double ph = 24.0 * cur_scale;
            QRectF prect(sc.x() - pw * 0.5, sc.y() - ph * 0.5, pw, ph);
            p.drawPixmap(prect, m_icons.icon_portal_big, m_icons.icon_portal_big.rect());
        } else if (hidden) {
            p.setPen(QColor(0xff, 0xff, 0xff, 210));
            QFont f = p.font(); f.setPixelSize((int)(11 * cur_scale)); p.setFont(f);
            p.drawText(node_rect, Qt::AlignCenter, "🚪");
        }

        // 5. Authentic Selection Marker (ui_map_marker_selected)
        if (sel && !m_icons.marker_selected.isNull()) {
            p.setOpacity(1.0);
            p.drawPixmap(node_rect, m_icons.marker_selected, m_icons.marker_selected.rect());
        } else if (hov) {
            p.setPen(QPen(QColor(0x93, 0xc5, 0xfd, 180), 2.0));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(sc, cur_r + 2, cur_r + 2);
        }

        p.setOpacity(1.0);

        // 6. Perimeter Icons (Portal + Treasures) matching CaverEngine MapView.cpp:811
        if (!hidden) {
            const QPointF icon_offsets[3] = {
                QPointF(0.0, 12.0),   // Slot 0: bottom center
                QPointF(-11.0, 6.0),  // Slot 1: bottom left
                QPointF(11.0, 6.0)    // Slot 2: bottom right
            };
            double picon_size = 18.0 * scale;

            if (has_portal) {
                // Slot 0 is portal icon
                if (!m_icons.icon_portal.isNull()) {
                    QPointF c = sc + icon_offsets[0] * scale;
                    QRectF irect(c.x() - picon_size * 0.5, c.y() - picon_size * 0.5, picon_size, picon_size);
                    p.drawPixmap(irect, m_icons.icon_portal, m_icons.icon_portal.rect());
                }
                // Treasures fill slots 1 and 2
                if (treasures >= 1 && !m_icons.icon_treasure.isNull()) {
                    QPointF c1 = sc + icon_offsets[1] * scale;
                    QRectF irect1(c1.x() - picon_size * 0.5, c1.y() - picon_size * 0.5, picon_size, picon_size);
                    p.drawPixmap(irect1, m_icons.icon_treasure, m_icons.icon_treasure.rect());
                }
                if (treasures >= 2 && !m_icons.icon_treasure.isNull()) {
                    QPointF c2 = sc + icon_offsets[2] * scale;
                    QRectF irect2(c2.x() - picon_size * 0.5, c2.y() - picon_size * 0.5, picon_size, picon_size);
                    p.drawPixmap(irect2, m_icons.icon_treasure, m_icons.icon_treasure.rect());
                }
                if (treasures > 2) {
                    QPointF c2 = sc + icon_offsets[2] * scale;
                    QRectF badge_rect(c2.x() + picon_size * 0.4, c2.y() - 5, 20, 13);
                    p.setPen(Qt::NoPen);
                    p.setBrush(QColor(0x06, 0x4e, 0x3b, 230));
                    p.drawRoundedRect(badge_rect, 3, 3);
                    p.setPen(QColor(0x34, 0xd3, 0x99));
                    QFont bf = p.font(); bf.setPixelSize(8); bf.setBold(true); p.setFont(bf);
                    p.drawText(badge_rect, Qt::AlignCenter, QString("x%1").arg(treasures));
                }
            } else {
                // No portal: treasures occupy slots 0, 1, 2
                if (treasures == 1 && !m_icons.icon_treasure.isNull()) {
                    QPointF c0 = sc + icon_offsets[0] * scale;
                    QRectF irect0(c0.x() - picon_size * 0.5, c0.y() - picon_size * 0.5, picon_size, picon_size);
                    p.drawPixmap(irect0, m_icons.icon_treasure, m_icons.icon_treasure.rect());
                } else if (treasures == 2 && !m_icons.icon_treasure.isNull()) {
                    QPointF c1 = sc + icon_offsets[1] * scale;
                    QRectF irect1(c1.x() - picon_size * 0.5, c1.y() - picon_size * 0.5, picon_size, picon_size);
                    p.drawPixmap(irect1, m_icons.icon_treasure, m_icons.icon_treasure.rect());

                    QPointF c2 = sc + icon_offsets[2] * scale;
                    QRectF irect2(c2.x() - picon_size * 0.5, c2.y() - picon_size * 0.5, picon_size, picon_size);
                    p.drawPixmap(irect2, m_icons.icon_treasure, m_icons.icon_treasure.rect());
                } else if (treasures >= 3 && !m_icons.icon_treasure.isNull()) {
                    for (int s = 0; s < 3; ++s) {
                        QPointF cs = sc + icon_offsets[s] * scale;
                        QRectF irects(cs.x() - picon_size * 0.5, cs.y() - picon_size * 0.5, picon_size, picon_size);
                        p.drawPixmap(irects, m_icons.icon_treasure, m_icons.icon_treasure.rect());
                    }
                    if (treasures > 3) {
                        QPointF c2 = sc + icon_offsets[2] * scale;
                        QRectF badge_rect(c2.x() + picon_size * 0.4, c2.y() - 5, 20, 13);
                        p.setPen(Qt::NoPen);
                        p.setBrush(QColor(0x06, 0x4e, 0x3b, 230));
                        p.drawRoundedRect(badge_rect, 3, 3);
                        p.setPen(QColor(0x34, 0xd3, 0x99));
                        QFont bf = p.font(); bf.setPixelSize(8); bf.setBold(true); p.setFont(bf);
                        p.drawText(badge_rect, Qt::AlignCenter, QString("x%1").arg(treasures));
                    }
                }
            }
        } else {
            // Interior room: if it has raw treasures, show a subtle gem
            int raw_treasures = 0;
            for (const auto& z : m_map.zones) {
                for (const auto& n : z.nodes) {
                    if (n.level_name == np.id.toStdString()) {
                        raw_treasures = n.num_treasures;
                        break;
                    }
                }
            }
            if (raw_treasures > 0 && !m_icons.icon_treasure.isNull()) {
                double picon_size = 14.0 * scale;
                QPointF c0 = sc + QPointF(0.0, 10.0) * cur_scale;
                QRectF irect0(c0.x() - picon_size * 0.5, c0.y() - picon_size * 0.5, picon_size, picon_size);
                p.drawPixmap(irect0, m_icons.icon_treasure, m_icons.icon_treasure.rect());
            }
        }

        // 7. Badges (XP Level badge)
        if (xp_level > 0 && m_zoom >= 40) {
            QRectF xp_rect(sc.x() + cur_r - 4, sc.y() + cur_r - 12, 24, 14);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0x1e, 0x29, 0x3b, 230));
            p.drawRoundedRect(xp_rect, 3, 3);
            p.setPen(QColor(0x94, 0xa3, 0xb8));
            QFont xpf = p.font(); xpf.setPixelSize(8); xpf.setBold(true); p.setFont(xpf);
            p.drawText(xp_rect, Qt::AlignCenter, QString("L%1").arg(xp_level));
        }

        // 8. Label below node with semi-transparent rounded pill
        if (m_zoom >= 35) {
            QString label = (m_zoom >= 55) ? title : np.id;
            if (hidden && !label.isEmpty()) label = "(" + label + ")";

            QFont f = p.font();
            f.setPixelSize(hidden ? 10 : 11);
            f.setBold(sel || hov);
            p.setFont(f);

            QFontMetrics fm(f);
            int text_w = fm.horizontalAdvance(label) + 12;
            QRectF pill_rect(sc.x() - text_w / 2.0, sc.y() + cur_r + 4, text_w, 18);

            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0x0f, 0x17, 0x2a, 215));
            p.drawRoundedRect(pill_rect, 4, 4);

            p.setPen(sel ? QColor(0x38, 0xbd, 0xf8) : (vis ? QColor(0xf1, 0xf5, 0xf9) : QColor(0x64, 0x74, 0x8b)));
            p.drawText(pill_rect, Qt::AlignCenter | Qt::TextSingleLine, label);
        }
    }
#endif
}

void ScmapEditorView::draw_connection_preview(QPainter& p) {
    if (!m_dragging_connection || m_connect_src_node.isEmpty()) return;

    QPointF src_world = node_world_pos(m_connect_src_node);
    QPointF sa = world_to_screen(src_world.x(), src_world.y());
    QPointF sb = m_connect_cur_pos;

    p.setRenderHint(QPainter::Antialiasing);
    QPen dash_pen(QColor(0x38, 0xbd, 0xf8), 2.5, Qt::DashLine);
    p.setPen(dash_pen);
    p.drawLine(sa, sb);

    // Glowing tip
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0x38, 0xbd, 0xf8, 180));
    p.drawEllipse(sb, 7, 7);
}

void ScmapEditorView::draw_snap_guide(QPainter& p) {
    if (!m_dragging_node || !m_snap_active) return;

    QPointF sa = world_to_screen(m_snap_guide_p0.x(), m_snap_guide_p0.y());
    QPointF sb = world_to_screen(m_snap_guide_p1.x(), m_snap_guide_p1.y());

    p.setRenderHint(QPainter::Antialiasing);

    // Glowing alignment line between connected neighbor hex and snapped target
    QPen glow_pen(QColor(0x38, 0xbd, 0xf8, 70), 5.0);
    p.setPen(glow_pen);
    p.drawLine(sa, sb);

    // Sharp dashed ray
    QPen guide_pen(QColor(0x38, 0xbd, 0xf8, 240), 2.0, Qt::DashLine);
    p.setPen(guide_pen);
    p.drawLine(sa, sb);

    // Snapped target hex halo
    p.setPen(QPen(QColor(0x38, 0xbd, 0xf8, 255), 2.2));
    p.setBrush(QColor(0x38, 0xbd, 0xf8, 55));
    p.drawEllipse(sb, 14, 14);

    // Direction badge
    if (m_snap_guide_dir >= 1 && m_snap_guide_dir <= 8) {
        static const char* kDirNames[9] = {"", "E →", "NE ↗", "N ↑", "NW ↖", "W ←", "SW ↙", "S ↓", "SE ↘"};
        QString label = QString("Snap: %1").arg(kDirNames[m_snap_guide_dir]);
        QFont f = p.font();
        f.setPixelSize(10);
        f.setBold(true);
        p.setFont(f);
        QFontMetrics fm(f);
        int tw = fm.horizontalAdvance(label) + 14;
        int th = fm.height() + 6;
        QPointF mid = (sa + sb) * 0.5;
        QRectF badge_rect(mid.x() - tw * 0.5, mid.y() - th * 0.5 - 14, tw, th);
        p.setPen(QPen(QColor(0x38, 0xbd, 0xf8), 1.2));
        p.setBrush(QColor(0x0f, 0x17, 0x2a, 230));
        p.drawRoundedRect(badge_rect, 4, 4);
        p.setPen(QColor(0x38, 0xbd, 0xf8));
        p.drawText(badge_rect, Qt::AlignCenter, label);
    } else if (m_snap_guide_dir == 0 && m_snap_guide_p0 == m_snap_guide_p1) {
        QString label = "Snap: Shared Parent Hex";
        QFont f = p.font(); f.setPixelSize(10); f.setBold(true); p.setFont(f);
        QFontMetrics fm(f);
        int tw = fm.horizontalAdvance(label) + 14;
        int th = fm.height() + 6;
        QRectF badge_rect(sb.x() - tw * 0.5, sb.y() - th * 0.5 - 20, tw, th);
        p.setPen(QPen(QColor(0xa8, 0x55, 0xf7), 1.2));
        p.setBrush(QColor(0x0f, 0x17, 0x2a, 230));
        p.drawRoundedRect(badge_rect, 4, 4);
        p.setPen(QColor(0xa8, 0x55, 0xf7));
        p.drawText(badge_rect, Qt::AlignCenter, label);
    }
}

void ScmapEditorView::draw_minimap(QPainter& p) {
    if (m_node_positions.isEmpty()) return;

    if (width() < 350 || height() < 240) return;
    const double mw = 170.0;
    const double mh = 120.0;
    m_minimap_rect = QRectF(width() - mw - 12, height() - mh - 12, mw, mh);

    p.setRenderHint(QPainter::Antialiasing);

    // Dark backdrop
    p.setPen(QPen(QColor(0x33, 0x41, 0x55), 1.2));
    p.setBrush(QColor(0x0f, 0x17, 0x2a, 215));
    p.drawRoundedRect(m_minimap_rect, 6, 6);

    // Header badge
    p.setPen(QColor(0x64, 0x74, 0x8b));
    QFont mf = p.font(); mf.setPixelSize(9); mf.setBold(true); p.setFont(mf);
    p.drawText(m_minimap_rect.adjusted(6, 4, 0, 0), Qt::AlignLeft | Qt::AlignTop, "MINIMAP");

    const auto world = minimap_world_bounds();
    const auto content = minimap_content();
    const auto world_to_mini = [&](double x, double y) {
        return QPointF(content.left() + (x - world.left()) * content.width() / world.width(),
                       content.top() + (y - world.top()) * content.height() / world.height());
    };

    // Draw miniature edges
    p.setPen(QPen(QColor(0x33, 0x41, 0x55), 1));
    QHash<QString, QPointF> mini_pts;
    for (const auto& np : m_node_positions) {
        mini_pts[np.id] = world_to_mini(np.wx, np.wy);
    }
    for (const auto& edge : m_layout.edges) {
        if (mini_pts.contains(edge.a) && mini_pts.contains(edge.b)) {
            p.drawLine(mini_pts[edge.a], mini_pts[edge.b]);
        }
    }

    // Draw miniature dots
    p.setPen(Qt::NoPen);
    for (const auto& np : m_node_positions) {
        QPointF mp = mini_pts.value(np.id);
        QColor dot_color = (np.id == m_selected_node) ? QColor(0x38, 0xbd, 0xf8) : QColor(0x94, 0xa3, 0xb8);
        p.setBrush(dot_color);
        p.drawEllipse(mp, (np.id == m_selected_node) ? 3.5 : 2.0, (np.id == m_selected_node) ? 3.5 : 2.0);
    }

    // Viewport camera rectangle on minimap
    QPointF cam_tl_w = screen_to_world(QPointF(0, TOOLBAR_HEIGHT));
    QPointF cam_br_w = screen_to_world(QPointF(width(), height()));
    QPointF mini_tl = world_to_mini(cam_tl_w.x(), cam_tl_w.y());
    QPointF mini_br = world_to_mini(cam_br_w.x(), cam_br_w.y());

    QRectF frustum(mini_tl, mini_br);
    p.setPen(QPen(QColor(0x38, 0xbd, 0xf8, 200), 1.2));
    p.setBrush(QColor(0x38, 0xbd, 0xf8, 35));
    p.drawRect(frustum.intersected(content));
}

void ScmapEditorView::draw_background(QPainter& painter) {
#if defined(RUBY_NATIVE_SCMAP)
    const int rows = qRound(8.0 * height() / std::max(width(), 1)) * 64;
    const QSize textureSize(512, std::clamp(rows, 160, 512));
    if (!m_background_shader_failed && textureSize != m_background_size) {
        m_background_size = textureSize;
        const auto render = [&]() -> QImage {
            auto* previousContext = QOpenGLContext::currentContext();
            auto* previousSurface = previousContext ? previousContext->surface() : nullptr;
            QSurfaceFormat format;
            format.setRenderableType(QSurfaceFormat::OpenGL);
            format.setVersion(3, 3);
            format.setProfile(QSurfaceFormat::CoreProfile);
            QOpenGLContext context;
            context.setFormat(format);
            if (!context.create()) return {};
            QOffscreenSurface surface;
            surface.setFormat(context.format());
            surface.create();
            if (!surface.isValid() || !context.makeCurrent(&surface)) return {};

            const auto draw = [&]() -> QImage {
                QOpenGLFramebufferObject framebuffer(textureSize);
                QOpenGLVertexArrayObject vao;
                QOpenGLShaderProgram shader;
                static constexpr char vertexSource[] = R"GLSL(#version 330 core
out vec2 uv;
void main() {
    vec2 point = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    uv = point;
    gl_Position = vec4(point * 2.0 - 1.0, 0.0, 1.0);
}
)GLSL";
                if (!framebuffer.isValid() || !framebuffer.bind() || !vao.create() ||
                    !shader.addShaderFromSourceCode(QOpenGLShader::Vertex, vertexSource) ||
                    !shader.addShaderFromSourceCode(QOpenGLShader::Fragment, Caver::MapEditorView::BackgroundFragmentShader()) ||
                    !shader.link() || !shader.bind()) return {};
                QOpenGLVertexArrayObject::Binder binding(&vao);
                shader.setUniformValue("aspectRatio", static_cast<float>(width()) / std::max(1, height()));
                auto* gl = context.functions();
                gl->glViewport(0, 0, textureSize.width(), textureSize.height());
                gl->glDrawArrays(GL_TRIANGLES, 0, 3);
                return framebuffer.toImage();
            };
            const auto image = draw();
            context.doneCurrent();
            if (previousContext && previousSurface) previousContext->makeCurrent(previousSurface);
            return image;
        };
        m_background = render();
        m_background_shader_failed = m_background.isNull();
    }
    if (!m_background.isNull()) {
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawImage(rect(), m_background);
        return;
    }
#endif
    QLinearGradient base(0, 0, width() * 0.25, height());
    base.setColorAt(0, QColor(23, 31, 43));
    base.setColorAt(1, QColor(11, 14, 22));
    painter.fillRect(rect(), base);
    QRadialGradient glow(QPointF(width() * 0.43, height() * 0.41),
                         std::max(width(), height()) * 0.62);
    glow.setColorAt(0, QColor(80, 106, 127, 57));
    glow.setColorAt(1, QColor(0, 0, 0, 0));
    painter.fillRect(rect(), glow);
}

void ScmapEditorView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    draw_background(p);
    m_minimap_rect = {};

    // Draw Blueprint Grid
    if (m_show_interiors) draw_grid(p);

    if (m_layout.nodes.empty()) {
        p.setPen(QColor(0x64, 0x74, 0x8b));
        QFont f = p.font(); f.setPixelSize(14); p.setFont(f);
        p.drawText(rect(), Qt::AlignCenter, m_valid_document
            ? tr("Open a world map or add a level.")
            : tr("This world map could not be read."));
        return;
    }

    auto visible = compute_visibility();
    draw_edges(p, visible);
    draw_snap_guide(p);
    draw_nodes(p, visible);
    draw_connection_preview(p);
    draw_minimap(p);
}

QPointF ScmapEditorView::view_center() const {
    return QPointF(width() / 2.0, (height() + TOOLBAR_HEIGHT) / 2.0);
}

void ScmapEditorView::fit_view() {
    const auto visible = compute_visibility();
    double left = 0, right = 0, top = 0, bottom = 0;
    bool hasBounds = false;
    for (int i = 0; i < m_node_positions.size(); ++i) {
        if (!visible[i]) continue;
        const auto& node = m_node_positions[i];
        left = hasBounds ? std::min(left, node.wx) : node.wx;
        right = hasBounds ? std::max(right, node.wx) : node.wx;
        top = hasBounds ? std::min(top, node.wy) : node.wy;
        bottom = hasBounds ? std::max(bottom, node.wy) : node.wy;
        hasBounds = true;
    }
    if (!hasBounds) return;
    const double zoom = std::min((width() - 64.0) / (right - left + 2),
                                 (height() - TOOLBAR_HEIGHT - 64.0) / (bottom - top + 2));
    zoom_at(std::clamp(zoom, MIN_ZOOM, 140.0), view_center());
    m_origin = view_center() - QPointF((left + right) / 2, (top + bottom) / 2) * m_zoom;
    update();
}

void ScmapEditorView::auto_layout() {
    m_node_positions.clear();
    rebuild_layout();
    fit_view();
}

void ScmapEditorView::zoom_at(double zoom, const QPointF& anchor) {
    const double next = std::clamp(zoom, MIN_ZOOM, MAX_ZOOM);
    m_origin = anchor - (anchor - m_origin) * (next / m_zoom);
    m_zoom = next;
    m_zoom_btn->setText(tr("%1%").arg(qRound(m_zoom * 100 / 80)));
    update();
}

void ScmapEditorView::zoom_in() { zoom_at(m_zoom * 1.2, view_center()); }
void ScmapEditorView::zoom_out() { zoom_at(m_zoom / 1.2, view_center()); }
void ScmapEditorView::zoom_reset() { zoom_at(80.0, view_center()); }

void ScmapEditorView::show_issues() {
#if defined(RUBY_NATIVE_SCMAP)
    if (m_layout.issues.empty()) {
        QMessageBox::information(this, tr("Map Checks"), tr("No link or placement issues found."));
        return;
    }
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Map Checks"));
    dialog.resize(560, 330);
    auto* layout = new QVBoxLayout(&dialog);
    auto* list = new QListWidget(&dialog);
    list->setWordWrap(true);
    for (const auto& issue : m_layout.issues) {
        const auto level = QString::fromStdString(issue.level);
        const auto message = QString::fromStdString(issue.message);
        auto* item = new QListWidgetItem(level.isEmpty() ? message : tr("%1 · %2").arg(level, message), list);
        item->setData(Qt::UserRole, level);
    }
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    auto* locate = buttons->addButton(tr("Locate Level"), QDialogButtonBox::ActionRole);
    locate->setEnabled(false);
    connect(list, &QListWidget::currentItemChanged, &dialog, [locate](QListWidgetItem* item) {
        locate->setEnabled(item && !item->data(Qt::UserRole).toString().isEmpty());
    });
    const auto navigate = [this, &dialog](QListWidgetItem* item) {
        const auto level = item->data(Qt::UserRole).toString();
        if (level.isEmpty()) return;
        m_search_input->clear();
        m_zone_filter_combo->setCurrentIndex(0);
        if (const auto* node = find_node(level); node && node->hidden) toggle_interiors(true);
        select_node(level);
        m_origin = view_center() - node_world_pos(level) * m_zoom;
        dialog.accept();
    };
    connect(locate, &QPushButton::clicked, &dialog, [list, navigate] { navigate(list->currentItem()); });
    connect(list, &QListWidget::itemDoubleClicked, &dialog, navigate);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(list);
    layout->addWidget(buttons);
    dialog.exec();
#endif
}

void ScmapEditorView::test_route() {
#if defined(RUBY_NATIVE_SCMAP)
    if (m_layout.nodes.size() < 2) return;
    QStringList levels;
    for (const auto& node : m_layout.nodes) {
        if (!node.id.isEmpty()) levels.append(node.id);
    }
    levels.removeDuplicates();
    if (levels.size() < 2) return;
    levels.sort();
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Test Map Route"));
    auto* form = new QFormLayout(&dialog);
    auto* from = new QComboBox(&dialog);
    auto* to = new QComboBox(&dialog);
    from->addItems(levels);
    to->addItems(levels);
    from->setCurrentIndex(std::max(0, from->findText(m_selected_node)));
    to->setCurrentIndex((from->currentIndex() + 1) % levels.size());
    from->setEditable(true);
    to->setEditable(true);
    form->addRow(tr("From"), from);
    form->addRow(tr("To"), to);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    form->addRow(buttons);
    if (dialog.exec() != QDialog::Accepted) return;
    m_route.clear();
    const auto route = Caver::MapEditor::FindRoute(m_map, from->currentText().toStdString(),
                                                        to->currentText().toStdString());
    for (const auto& level : route) m_route.append(QString::fromStdString(level));
    if (route.empty())
        QMessageBox::information(this, tr("Test Map Route"), tr("No route between these levels."));
    else {
        m_search_input->clear();
        m_zone_filter_combo->setCurrentIndex(0);
        toggle_interiors(true);
        fit_view();
    }
    update();
#endif
}

class ScmapAddNodeDialog : public QDialog {
public:
    ScmapAddNodeDialog(const scmap::ScMap& map, const QString& default_zone = QString(), QWidget* parent = nullptr)
        : QDialog(parent), m_map(map)
    {
        setWindowTitle("Add Level Node — Swordigo World Map");
        setFixedWidth(460);
        setStyleSheet(
            "QDialog { background: #161a24; color: #f1f5f9; }"
            "QLabel { color: #cbd5e1; font-size: 12px; }"
            "QLineEdit, QSpinBox, QComboBox { background: #131722; color: #f1f5f9; border: 1px solid #334155; border-radius: 4px; padding: 4px 8px; font-size: 12px; }"
            "QLineEdit:focus, QSpinBox:focus, QComboBox:focus { border-color: #3b82f6; }"
            "QCheckBox { color: #e2e8f0; font-size: 12px; spacing: 6px; }"
            "QPushButton { background: #222938; color: #cbd5e1; border: 1px solid #334155; border-radius: 4px; padding: 6px 14px; font-weight: 500; font-size: 12px; }"
            "QPushButton:hover { background: #2d3748; color: #ffffff; }"
            "QPushButton#btnPrimary { background: #2563eb; color: #ffffff; border: 1px solid #3b82f6; font-weight: bold; }"
            "QPushButton#btnPrimary:hover { background: #1d4ed8; }"
        );

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(18, 16, 18, 16);
        root->setSpacing(12);

        auto* form = new QFormLayout;
        form->setSpacing(10);
        form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

        m_id_edit = new QLineEdit(this);
        m_id_edit->setPlaceholderText("e.g. plains_sanctuary (identifier)");
        form->addRow("Level ID *:", m_id_edit);

        m_title_edit = new QLineEdit(this);
        m_title_edit->setPlaceholderText("e.g. Ancient Sanctuary (display title)");
        form->addRow("Title:", m_title_edit);

        m_zone_combo = new QComboBox(this);
        for (const auto& z : m_map.zones) {
            QString zn = QString::fromStdString(z.name);
            QString zt = QString::fromStdString(z.title);
            m_zone_combo->addItem(zt.isEmpty() ? zn : QString("%1 (%2)").arg(zt, zn), zn);
        }
        m_zone_combo->addItem("➕ [Create New Zone...]", "__new_zone__");
        if (!default_zone.isEmpty()) {
            int idx = m_zone_combo->findData(default_zone);
            if (idx >= 0) m_zone_combo->setCurrentIndex(idx);
        }
        form->addRow(tr("Zone"), m_zone_combo);

        m_new_zone_edit = new QLineEdit(this);
        m_new_zone_edit->setPlaceholderText("Enter new zone name...");
        m_new_zone_edit->setVisible(false);
        form->addRow("New Zone Name:", m_new_zone_edit);

        connect(m_zone_combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
            bool is_new = (m_zone_combo->itemData(idx).toString() == "__new_zone__");
            m_new_zone_edit->setVisible(is_new);
            if (is_new) m_new_zone_edit->setFocus();
        });

        m_type_combo = new QComboBox(this);
        m_type_combo->addItem("0 — Default Level (Normal Hex)", 0);
        m_type_combo->addItem("1 — Town / Village (House ⌂)", 1);
        m_type_combo->addItem("2 — Waypoint Portal (Portal ◎)", 2);
        m_type_combo->addItem("3 — Boss Arena (Skull 💀)", 3);
        form->addRow("Node Type:", m_type_combo);

        m_treasures_spin = new QSpinBox(this);
        m_treasures_spin->setRange(0, 99);
        m_treasures_spin->setValue(0);
        form->addRow("Treasures 💎:", m_treasures_spin);

        m_xp_spin = new QSpinBox(this);
        m_xp_spin->setRange(-1, 99);
        m_xp_spin->setValue(-1);
        m_xp_spin->setSpecialValueText("(unset)");
        form->addRow("XP Level:", m_xp_spin);

        m_portal_chk = new QCheckBox("Has Portal Beacon Icon (Slot 0)", this);
        form->addRow("", m_portal_chk);

        m_interior_chk = new QCheckBox("Interior / Sub-Room (Shares parent's hex in game)", this);
        form->addRow("", m_interior_chk);

        m_parent_combo = new QComboBox(this);
        m_parent_combo->setEnabled(false);
        for (const auto& z : m_map.zones) {
            for (const auto& n : z.nodes) {
                if (!n.hidden) {
                    QString nid = QString::fromStdString(n.level_name);
                    m_parent_combo->addItem(nid, nid);
                }
            }
        }
        form->addRow("Parent Node:", m_parent_combo);

        connect(m_interior_chk, &QCheckBox::toggled, m_parent_combo, &QComboBox::setEnabled);

        m_dir_combo = new QComboBox(this);
        m_dir_combo->addItem("1: East →", 1);
        m_dir_combo->addItem("2: North-East ↗", 2);
        m_dir_combo->addItem("3: North ↑", 3);
        m_dir_combo->addItem("4: North-West ↖", 4);
        m_dir_combo->addItem("5: West ←", 5);
        m_dir_combo->addItem("6: South-West ↙", 6);
        m_dir_combo->addItem("7: South ↓", 7);
        m_dir_combo->addItem("8: South-East ↘", 8);
        m_dir_combo->setVisible(false);
        m_dir_label = new QLabel("Connect Dir:", this);
        m_dir_label->setVisible(false);
        form->addRow(m_dir_label, m_dir_combo);

        root->addLayout(form);

        auto* btn_layout = new QHBoxLayout;
        btn_layout->addStretch();

        auto* cancel_btn = new QPushButton("Cancel", this);
        connect(cancel_btn, &QPushButton::clicked, this, &QDialog::reject);
        btn_layout->addWidget(cancel_btn);

        auto* ok_btn = new QPushButton("Add Node", this);
        ok_btn->setObjectName("btnPrimary");
        connect(ok_btn, &QPushButton::clicked, this, &ScmapAddNodeDialog::on_accept);
        btn_layout->addWidget(ok_btn);

        root->addLayout(btn_layout);
    }

    void setConnectedMode(const QString& src_node, int default_dir = 1) {
        m_connected_src = src_node;
        m_dir_combo->setVisible(true);
        m_dir_label->setVisible(true);
        int idx = m_dir_combo->findData(default_dir);
        if (idx >= 0) m_dir_combo->setCurrentIndex(idx);
    }

    void setInteriorMode(const QString& parent_node) {
        m_interior_chk->setChecked(true);
        m_interior_chk->setEnabled(false);
        int idx = m_parent_combo->findData(parent_node);
        if (idx >= 0) m_parent_combo->setCurrentIndex(idx);
        m_parent_combo->setEnabled(false);
    }

    void setType(int type_idx) {
        int idx = m_type_combo->findData(type_idx);
        if (idx >= 0) m_type_combo->setCurrentIndex(idx);
    }

    QString id() const { return m_id_edit->text().trimmed(); }
    QString title() const { return m_title_edit->text().trimmed(); }
    QString zone() const {
        if (m_zone_combo->currentData().toString() == "__new_zone__") {
            return m_new_zone_edit->text().trimmed();
        }
        return m_zone_combo->currentData().toString();
    }
    int nodeType() const { return m_type_combo->currentData().toInt(); }
    int treasures() const { return m_treasures_spin->value(); }
    int xpLevel() const { return m_xp_spin->value(); }
    bool hasPortal() const { return m_portal_chk->isChecked(); }
    bool isInterior() const { return m_interior_chk->isChecked(); }
    QString parentNode() const { return m_parent_combo->currentData().toString(); }
    QString connectedSrc() const { return m_connected_src; }
    int connectDir() const { return m_dir_combo->currentData().toInt(); }

private:
    void on_accept() {
        QString node_id = id();
        if (node_id.isEmpty()) {
            QMessageBox::warning(this, "Invalid ID", "Please enter a valid Level Identifier.");
            m_id_edit->setFocus();
            return;
        }
        for (const auto& z : m_map.zones) {
            for (const auto& n : z.nodes) {
                if (n.level_name == node_id.toStdString()) {
                    QMessageBox::warning(this, "Duplicate ID", QString("A level node with ID '%1' already exists!").arg(node_id));
                    m_id_edit->setFocus();
                    return;
                }
            }
        }
        if (zone().isEmpty()) {
            QMessageBox::warning(this, "Missing Zone", "Please select or enter a valid Zone.");
            return;
        }
        accept();
    }

    const scmap::ScMap& m_map;
    QString    m_connected_src;
    QLineEdit* m_id_edit = nullptr;
    QLineEdit* m_title_edit = nullptr;
    QComboBox* m_zone_combo = nullptr;
    QLineEdit* m_new_zone_edit = nullptr;
    QComboBox* m_type_combo = nullptr;
    QSpinBox*  m_treasures_spin = nullptr;
    QSpinBox*  m_xp_spin = nullptr;
    QCheckBox* m_portal_chk = nullptr;
    QCheckBox* m_interior_chk = nullptr;
    QComboBox* m_parent_combo = nullptr;
    QComboBox* m_dir_combo = nullptr;
    QLabel*    m_dir_label = nullptr;
};

void ScmapEditorView::add_node_dialog(const QPointF& world_pos) {
    QString def_zone;
    if (!m_zone_filter.isEmpty()) def_zone = m_zone_filter;
    else if (!m_map.zones.empty()) def_zone = QString::fromStdString(m_map.zones[0].name);

    ScmapAddNodeDialog dlg(m_map, def_zone, this);
    if (dlg.exec() != QDialog::Accepted) return;

    push_undo();

    QString zname = dlg.zone();
    scmap::Zone* target_zone = nullptr;
    for (auto& z : m_map.zones) {
        if (z.name == zname.toStdString()) {
            target_zone = &z;
            break;
        }
    }
    if (!target_zone) {
        scmap::Zone nz;
        nz.name = zname.toStdString();
        m_map.zones.push_back(nz);
        target_zone = &m_map.zones.back();
    }

    scmap::Node n;
    n.level_name = dlg.id().toStdString();
    n.title = dlg.title().toStdString();
    n.has_title = !n.title.empty();
    n.type = dlg.nodeType();
    n.has_type = (n.type > 0);
    n.num_treasures = dlg.treasures();
    n.has_num_treasures = (n.num_treasures > 0);
    n.experience_level = dlg.xpLevel();
    n.has_experience_level = (n.experience_level > 0);
    n.has_portal = dlg.hasPortal();
    n.has_has_portal = n.has_portal;
    n.hidden = dlg.isInterior();
    n.has_hidden = n.hidden;

    if (n.hidden && !dlg.parentNode().isEmpty()) {
        QString parent = dlg.parentNode();
        for (auto& z : m_map.zones) {
            for (auto& sn : z.nodes) {
                if (sn.level_name == parent.toStdString()) {
                    scmap::Portal p1;
                    p1.destination_name = n.level_name;
                    p1.direction = 1;
                    p1.has_direction = true;
                    p1.pass_direction = 0;
                    p1.has_pass_direction = true;
                    sn.portals.push_back(p1);
                    break;
                }
            }
        }
        scmap::Portal p2;
        p2.destination_name = parent.toStdString();
        p2.direction = 5;
        p2.has_direction = true;
        p2.pass_direction = 0;
        p2.has_pass_direction = true;
        n.portals.push_back(p2);
    }

#if defined(RUBY_NATIVE_SCMAP)
    if (!n.hidden && !m_layout.nodes.empty()) {
        const auto& root = m_layout.nodes.front();
        n.has_position = n.has_position_x = n.has_position_y = true;
        n.position_x = static_cast<float>((world_pos.x() - root.x) * 54);
        n.position_y = static_cast<float>((root.y - world_pos.y()) * 54);
    }
#endif
    target_zone->nodes.push_back(n);

    rebuild_layout();

#if !defined(RUBY_NATIVE_SCMAP)
    if (!world_pos.isNull()) {
        for (auto& np : m_node_positions) {
            if (np.id == dlg.id()) {
                np.wx = world_pos.x();
                np.wy = world_pos.y();
                break;
            }
        }
    }
#endif

    m_selected_node = dlg.id();
    emit nodeSelected(m_selected_node);
    record_change();
}

void ScmapEditorView::add_connected_node_dialog(const QString& src_node) {
    if (src_node.isEmpty()) return;

    QString default_zone;
#if !defined(RUBY_NATIVE_SCMAP)
    QPointF src_pos = node_world_pos(src_node);
#endif
    for (const auto& z : m_map.zones) {
        for (const auto& n : z.nodes) {
            if (n.level_name == src_node.toStdString()) {
                default_zone = QString::fromStdString(z.name);
                break;
            }
        }
    }

    ScmapAddNodeDialog dlg(m_map, default_zone, this);
    dlg.setConnectedMode(src_node, 1);
    if (dlg.exec() != QDialog::Accepted) return;

    push_undo();

    QString zname = dlg.zone();
    scmap::Zone* target_zone = nullptr;
    for (auto& z : m_map.zones) {
        if (z.name == zname.toStdString()) {
            target_zone = &z;
            break;
        }
    }
    if (!target_zone) {
        scmap::Zone nz;
        nz.name = zname.toStdString();
        m_map.zones.push_back(nz);
        target_zone = &m_map.zones.back();
    }

    scmap::Node n;
    n.level_name = dlg.id().toStdString();
    n.title = dlg.title().toStdString();
    n.has_title = !n.title.empty();
    n.type = dlg.nodeType();
    n.has_type = (n.type > 0);
    n.num_treasures = dlg.treasures();
    n.has_num_treasures = (n.num_treasures > 0);
    n.experience_level = dlg.xpLevel();
    n.has_experience_level = (n.experience_level > 0);
    n.has_portal = dlg.hasPortal();
    n.has_has_portal = n.has_portal;
    n.hidden = dlg.isInterior();
    n.has_hidden = n.hidden;

    int dir = dlg.connectDir();
    for (auto& z : m_map.zones) {
        for (auto& sn : z.nodes) {
            if (sn.level_name == src_node.toStdString()) {
                scmap::Portal p1;
                p1.destination_name = n.level_name;
                p1.direction = dir;
                p1.has_direction = true;
                p1.pass_direction = 0;
                p1.has_pass_direction = true;
                sn.portals.push_back(p1);
                break;
            }
        }
    }

    int opp_dir = ((dir + 3) % 8) + 1;
    scmap::Portal p2;
    p2.destination_name = src_node.toStdString();
    p2.direction = opp_dir;
    p2.has_direction = true;
    p2.pass_direction = 0;
    p2.has_pass_direction = true;
    n.portals.push_back(p2);

    target_zone->nodes.push_back(n);

    rebuild_layout();

#if !defined(RUBY_NATIVE_SCMAP)
    double dx = DIR_VEC[dir].first * 1.6;
    double dy = DIR_VEC[dir].second * 1.6;
    for (auto& np : m_node_positions) {
        if (np.id == dlg.id()) {
            np.wx = src_pos.x() + dx;
            np.wy = src_pos.y() + dy;
            break;
        }
    }

#endif
    m_selected_node = dlg.id();
    emit nodeSelected(m_selected_node);
    record_change();
}

void ScmapEditorView::add_interior_node_dialog(const QString& parent_node) {
    if (parent_node.isEmpty()) return;

    QString default_zone;
    for (const auto& z : m_map.zones) {
        for (const auto& n : z.nodes) {
            if (n.level_name == parent_node.toStdString()) {
                default_zone = QString::fromStdString(z.name);
                break;
            }
        }
    }

    ScmapAddNodeDialog dlg(m_map, default_zone, this);
    dlg.setInteriorMode(parent_node);
    if (dlg.exec() != QDialog::Accepted) return;

    push_undo();

    QString zname = dlg.zone();
    scmap::Zone* target_zone = nullptr;
    for (auto& z : m_map.zones) {
        if (z.name == zname.toStdString()) {
            target_zone = &z;
            break;
        }
    }
    if (!target_zone) {
        scmap::Zone nz;
        nz.name = zname.toStdString();
        m_map.zones.push_back(nz);
        target_zone = &m_map.zones.back();
    }

    scmap::Node n;
    n.level_name = dlg.id().toStdString();
    n.title = dlg.title().toStdString();
    n.has_title = !n.title.empty();
    n.type = dlg.nodeType();
    n.has_type = (n.type > 0);
    n.num_treasures = dlg.treasures();
    n.has_num_treasures = (n.num_treasures > 0);
    n.experience_level = dlg.xpLevel();
    n.has_experience_level = (n.experience_level > 0);
    n.has_portal = dlg.hasPortal();
    n.has_has_portal = n.has_portal;
    n.hidden = true;
    n.has_hidden = true;

    for (auto& z : m_map.zones) {
        for (auto& sn : z.nodes) {
            if (sn.level_name == parent_node.toStdString()) {
                scmap::Portal p1;
                p1.destination_name = n.level_name;
                p1.direction = 1;
                p1.has_direction = true;
                p1.pass_direction = 0;
                p1.has_pass_direction = true;
                sn.portals.push_back(p1);
                break;
            }
        }
    }

    scmap::Portal p2;
    p2.destination_name = parent_node.toStdString();
    p2.direction = 5;
    p2.has_direction = true;
    p2.pass_direction = 0;
    p2.has_pass_direction = true;
    n.portals.push_back(p2);

    target_zone->nodes.push_back(n);

    rebuild_layout();

    m_selected_node = dlg.id();
    emit nodeSelected(m_selected_node);
    record_change();
}

void ScmapEditorView::duplicate_node(const QString& level_name) {
    if (level_name.isEmpty()) return;

    scmap::Node* orig = nullptr;
    scmap::Zone* orig_z = nullptr;
    for (auto& z : m_map.zones) {
        for (auto& n : z.nodes) {
            if (n.level_name == level_name.toStdString()) {
                orig = &n;
                orig_z = &z;
                break;
            }
        }
    }
    if (!orig || !orig_z) return;

    push_undo();

    QString base_copy = QString::fromStdString(orig->level_name) + "_copy";
    QString copy_name = base_copy;
    int suffix = 1;
    bool exists = true;
    while (exists) {
        exists = false;
        for (const auto& z : m_map.zones) {
            for (const auto& n : z.nodes) {
                if (n.level_name == copy_name.toStdString()) {
                    exists = true;
                    copy_name = QString("%1%2").arg(base_copy).arg(++suffix);
                    break;
                }
            }
        }
    }

    scmap::Node dup = *orig;
    dup.level_name = copy_name.toStdString();
    if (!dup.title.empty()) dup.title += " (Copy)";
    dup.portals.clear();

    const QPointF old_pos = node_world_pos(level_name);
#if defined(RUBY_NATIVE_SCMAP)
    const auto& root = m_layout.nodes.front();
    dup.has_position = dup.has_position_x = dup.has_position_y = true;
    dup.position_x = static_cast<float>((old_pos.x() + 1.2 - root.x) * 54);
    dup.position_y = static_cast<float>((root.y - old_pos.y() - 0.5) * 54);
#endif
    orig_z->nodes.push_back(dup);
    rebuild_layout();
#if !defined(RUBY_NATIVE_SCMAP)
    for (auto& np : m_node_positions) {
        if (np.id == copy_name) {
            np.wx = old_pos.x() + 1.2;
            np.wy = old_pos.y() + 0.5;
            break;
        }
    }
#endif

    m_selected_node = copy_name;
    emit nodeSelected(copy_name);
    record_change();
}

void ScmapEditorView::refresh() {
    rebuild_layout();
    update();
}

void ScmapEditorView::add_zone_dialog() {
    bool ok;
    QString name = QInputDialog::getText(this, "Add Map Zone", "Zone Name:", QLineEdit::Normal, QString(), &ok);
    if (!ok || name.trimmed().isEmpty()) return;
    name = name.trimmed();
    if (std::any_of(m_map.zones.begin(), m_map.zones.end(),
                    [&](const auto& zone) { return zone.name == name.toStdString(); })) {
        QMessageBox::warning(this, tr("Add Zone"), tr("A zone with this name already exists."));
        return;
    }

    push_undo();
    scmap::Zone z;
    z.name = name.toStdString();
    m_map.zones.push_back(z);
    rebuild_layout();
    emit zoneSelected(name);
    record_change();
}

void ScmapEditorView::connect_nodes(const QString& src, const QString& dst, int dir) {
    if (src.isEmpty() || dst.isEmpty() || src == dst) return;

    auto* node = find_node(src);
    if (!node || !find_node(dst) || dir < 1 || dir > 8) return;
    auto to = dst.toStdString();
    const auto existing = std::find_if(node->portals.begin(), node->portals.end(),
        [&](const auto& portal) { return portal.destination_name == to; });
    if (existing != node->portals.end() && existing->direction == dir) return;
    push_undo();
    if (existing != node->portals.end()) {
        existing->direction = dir;
        existing->has_direction = true;
    } else {
        scmap::Portal portal;
        portal.destination_name = to;
        portal.direction = dir;
        portal.has_direction = true;
        node->portals.push_back(std::move(portal));
    }
    rebuild_layout();
    record_change();
}

void ScmapEditorView::push_undo() {
    UndoState st;
    st.map       = m_map;
    st.positions = m_node_positions;
    m_undo_stack.push(st);
    if (m_undo_stack.size() > 100) m_undo_stack.remove(0);
    m_redo_stack.clear();
}

void ScmapEditorView::undo() {
    if (m_undo_stack.isEmpty()) return;
    UndoState cur;
    cur.map = m_map;
    cur.positions = m_node_positions;
    m_redo_stack.push(cur);

    auto st = m_undo_stack.pop();
    m_map             = st.map;
    m_node_positions  = st.positions;
    rebuild_layout();
    select_node(m_selected_node);
    record_change();
}

void ScmapEditorView::redo() {
    if (m_redo_stack.isEmpty()) return;
    UndoState cur;
    cur.map = m_map;
    cur.positions = m_node_positions;
    m_undo_stack.push(cur);

    auto st = m_redo_stack.pop();
    m_map             = st.map;
    m_node_positions  = st.positions;
    rebuild_layout();
    select_node(m_selected_node);
    record_change();
}

void ScmapEditorView::delete_selected() {
    if (m_selected_node.isEmpty() || m_tool == Tool::Move) return;
    push_undo();
    std::string sel = m_selected_node.toStdString();
    for (auto& zone : m_map.zones) {
        zone.nodes.erase(
            std::remove_if(zone.nodes.begin(), zone.nodes.end(),
                           [&](const scmap::Node& n) { return n.level_name == sel; }),
            zone.nodes.end()
        );
        for (auto& node : zone.nodes) {
            node.portals.erase(
                std::remove_if(node.portals.begin(), node.portals.end(),
                               [&](const scmap::Portal& p) { return p.destination_name == sel; }),
                node.portals.end()
            );
        }
    }
    select_node({});
    rebuild_layout();
    record_change();
}

void ScmapEditorView::delete_zone(const QString& name) {
    const auto key = name.toStdString();
    const auto zone = std::find_if(m_map.zones.begin(), m_map.zones.end(),
                                   [&](const auto& entry) { return entry.name == key; });
    if (zone == m_map.zones.end()) return;
    QSet<QString> removed;
    for (const auto& node : zone->nodes)
        removed.insert(QString::fromStdString(node.level_name));
    push_undo();
    m_map.zones.erase(zone);
    for (auto& entry : m_map.zones) {
        for (auto& node : entry.nodes) {
            auto& portals = node.portals;
            portals.erase(std::remove_if(portals.begin(), portals.end(), [&](const auto& portal) {
                return removed.contains(QString::fromStdString(portal.destination_name));
            }), portals.end());
        }
    }
    rebuild_layout();
    select_node({});
    record_change();
}

void ScmapEditorView::mousePressEvent(QMouseEvent* ev) {
    if (ev->position().y() <= TOOLBAR_HEIGHT || !m_valid_document) {
        QWidget::mousePressEvent(ev);
        return;
    }

    // Minimap click / pan
    if (ev->button() == Qt::LeftButton && is_in_minimap(ev->position())) {
        m_dragging_minimap = true;
        pan_minimap_to(ev->position());
        return;
    }

    if (ev->button() == Qt::MiddleButton ||
        (ev->button() == Qt::LeftButton && m_space_held))
    {
        m_panning        = true;
        m_pan_start      = ev->pos();
        m_pan_origin_start = m_origin;
        setCursor(Qt::ClosedHandCursor);
        return;
    }

    if (ev->button() == Qt::LeftButton) {
        QString hit = node_at(ev->pos());

        // Connect mode or Shift+Click -> start connection drag
        if (!hit.isEmpty() && (m_tool == Tool::Link || (m_tool == Tool::Select && (ev->modifiers() & Qt::ShiftModifier)))) {
            m_dragging_connection = true;
            m_connect_src_node = hit;
            m_connect_cur_pos = ev->pos();
            update();
            return;
        }

        if (!hit.isEmpty()) {
            m_selected_node = hit;
            m_dragging_node = m_tool == Tool::Move;
            m_drag_start_world = screen_to_world(ev->pos());
#if !defined(RUBY_NATIVE_SCMAP)
            m_drag_pre_map       = m_map;
            m_drag_pre_positions = m_node_positions;
#endif
            for (const auto& np : m_node_positions) {
                if (np.id == hit) {
                    m_drag_node_start = QPointF(np.wx, np.wy);
                    break;
                }
            }
            emit nodeSelected(hit);
        } else {
            m_panning = true;
            m_pan_start = ev->position();
            m_pan_origin_start = m_origin;
            setCursor(Qt::ClosedHandCursor);
        }
        update();
    }
}

scmap::Node* ScmapEditorView::find_node(const QString& name) {
    std::string s = name.toStdString();
    for (auto& z : m_map.zones) {
        for (auto& n : z.nodes) {
            if (n.level_name == s) return &n;
        }
    }
    return nullptr;
}

void ScmapEditorView::mouseReleaseEvent(QMouseEvent* ev) {
    if (m_dragging_minimap) {
        m_dragging_minimap = false;
        return;
    }

    if (ev->button() == Qt::MiddleButton || m_panning) {
        m_panning = false;
        setCursor(m_space_held ? Qt::OpenHandCursor : (m_tool == Tool::Link ? Qt::CrossCursor : m_tool == Tool::Move ? Qt::SizeAllCursor : Qt::ArrowCursor));
    }

    // Connection drop
    if (m_dragging_connection) {
        m_dragging_connection = false;
        QString hit = node_at(ev->pos());
        if (!hit.isEmpty() && hit != m_connect_src_node) {
            QPointF p_src = node_world_pos(m_connect_src_node);
            QPointF p_dst = node_world_pos(hit);
            int dir = calculate_direction(p_dst.x() - p_src.x(), p_dst.y() - p_src.y());
            connect_nodes(m_connect_src_node, hit, dir);
        }
        m_connect_src_node.clear();
        update();
        return;
    }

    if (ev->button() == Qt::LeftButton && m_dragging_node) {
        m_snap_active = false;
#if defined(RUBY_NATIVE_SCMAP)
        const QPointF delta = screen_to_world(ev->position()) - m_drag_start_world;
        if (QLineF(delta, {}).length() * m_zoom >= QApplication::startDragDistance()) {
            auto changed = m_map;
            constexpr float units = Caver::MapEditor::UnitsPerLink;
            if (Caver::MapEditor::MoveNode(changed, m_selected_node.toStdString(),
                                          delta.x() * units, -delta.y() * units)) {
                push_undo();
                m_map = std::move(changed);
                rebuild_layout();
                emit nodeSelected(m_selected_node);
                record_change();
            }
        }
        update();
#else
        m_snap_active = false;
        bool moved = false;
        if (!m_selected_node.isEmpty() && !m_drag_pre_positions.isEmpty()) {
            for (const auto& np : m_node_positions) {
                if (np.id == m_selected_node) {
                    for (const auto& pre : m_drag_pre_positions) {
                        if (pre.id == np.id) {
                            const double dx = np.wx - pre.wx;
                            const double dy = np.wy - pre.wy;
                            if (dx*dx + dy*dy > 0.01) moved = true;
                            break;
                        }
                    }
                    break;
                }
            }
        }
        if (moved) {
            UndoState st;
            st.map       = m_drag_pre_map;
            st.positions = m_drag_pre_positions;
            m_undo_stack.push(st);
            if (m_undo_stack.size() > 100) m_undo_stack.remove(0);
            m_redo_stack.clear();
        }
#endif
        m_drag_pre_positions.clear();
        m_dragging_node = false;
    }
}

void ScmapEditorView::mouseMoveEvent(QMouseEvent* ev) {
    if (m_dragging_minimap) {
        pan_minimap_to(ev->position());
        return;
    }

    if (m_panning) {
        QPointF delta = QPointF(ev->pos()) - m_pan_start;
        m_origin = m_pan_origin_start + delta;
        update();
        return;
    }

    if (m_dragging_connection) {
        m_connect_cur_pos = ev->pos();
        update();
        return;
    }

    if (m_dragging_node && !m_selected_node.isEmpty()) {
        QPointF world_now = screen_to_world(ev->pos());
        QPointF delta_w = world_now - m_drag_start_world;
        QPointF raw_pos = m_drag_node_start + delta_w;
#if !defined(RUBY_NATIVE_SCMAP)
        QPointF new_pos = raw_pos;
#endif
        m_snap_active = false;

#if defined(RUBY_NATIVE_SCMAP)
        const auto entry = m_layout.by_name.find(m_selected_node.toStdString());
        if (entry != m_layout.by_name.end() &&
            QLineF(raw_pos, m_drag_node_start).length() * m_zoom >= QApplication::startDragDistance()) {
            const auto& node = *entry->second;
            if (!node.hidden && !node.positioned_from.isEmpty()) {
                const auto source = node_world_pos(node.positioned_from);
                m_snap_guide_dir = calculate_direction(raw_pos.x() - source.x(), raw_pos.y() - source.y());
                const auto direction = DIR_VEC[m_snap_guide_dir];
                m_snap_guide_p0 = source;
                m_snap_guide_p1 = source + QPointF(std::round(direction.first * 54) / 54,
                                                  std::round(direction.second * 54) / 54);
                m_snap_active = true;
            }
        }
        update();
        return;
    }
#else
        const bool free_move = ev->modifiers().testFlag(Qt::AltModifier);

        if (!free_move) {
            // 1. Check if node is an interior / sub-room node (n.hidden)
            scmap::Node* cur_node = find_node(m_selected_node);
            if (cur_node && cur_node->hidden) {
                // In vanilla Swordigo, an interior node sits directly on top of its parent's hex
                QString parent_name;
                for (const auto& z : m_map.zones) {
                    for (const auto& n : z.nodes) {
                        for (const auto& pt : n.portals) {
                            if (QString::fromStdString(pt.destination_name) == m_selected_node) {
                                parent_name = QString::fromStdString(n.level_name);
                                break;
                            }
                        }
                        if (!parent_name.isEmpty()) break;
                    }
                    if (!parent_name.isEmpty()) break;
                }
                if (!parent_name.isEmpty()) {
                    QPointF pw = node_world_pos(parent_name);
                    new_pos = pw;
                    m_snap_active = true;
                    m_snap_guide_p0 = pw;
                    m_snap_guide_p1 = pw;
                    m_snap_guide_dir = 0;
                }
            } else {
                // 2. Authentic 8-way directional snapping relative to connected neighbors
                static constexpr double R2 = 0.7071067811865476;
                static const std::pair<double,double> s_dir_vec[9] = {
                    {0,0}, {1,0}, {R2,-R2}, {0,-1}, {-R2,-R2}, {-1,0}, {-R2,R2}, {0,1}, {R2,R2}
                };

                struct Neighbor {
                    QString id;
                    QPointF pos;
                    int portal_idx;
                };
                QVector<Neighbor> neighbors;
                if (cur_node) {
                    for (int pi = 0; pi < (int)cur_node->portals.size(); ++pi) {
                        QString dest = QString::fromStdString(cur_node->portals[pi].destination_name);
                        for (const auto& np : m_node_positions) {
                            if (np.id == dest) {
                                neighbors.push_back({dest, QPointF(np.wx, np.wy), pi});
                                break;
                            }
                        }
                    }
                }
                // Reverse connections
                for (const auto& z : m_map.zones) {
                    for (const auto& n : z.nodes) {
                        if (QString::fromStdString(n.level_name) == m_selected_node) continue;
                        for (const auto& pt : n.portals) {
                            if (QString::fromStdString(pt.destination_name) == m_selected_node) {
                                QString nid = QString::fromStdString(n.level_name);
                                bool already = false;
                                for (const auto& nb : neighbors) { if (nb.id == nid) { already = true; break; } }
                                if (!already) {
                                    for (const auto& np : m_node_positions) {
                                        if (np.id == nid) {
                                            neighbors.push_back({nid, QPointF(np.wx, np.wy), -1});
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                double best_dist = 1e9;
                QPointF best_cand = raw_pos;
                QPointF best_neighbor_pos;
                int best_dir = 0;
                int best_portal_idx = -1;
                QString best_neighbor_id;

                for (const auto& nb : neighbors) {
                    QPointF diff = raw_pos - nb.pos;
                    for (int d = 1; d <= 8; ++d) {
                        double proj = diff.x() * s_dir_vec[d].first + diff.y() * s_dir_vec[d].second;
                        if (proj > 0.15) {
                            int step = std::max(1, static_cast<int>(std::round(proj / 1.0)));
                            QPointF cand = nb.pos + QPointF(s_dir_vec[d].first * step, s_dir_vec[d].second * step);
                            double dsq = (raw_pos.x() - cand.x())*(raw_pos.x() - cand.x()) +
                                         (raw_pos.y() - cand.y())*(raw_pos.y() - cand.y());
                            if (dsq < best_dist) {
                                best_dist = dsq;
                                best_cand = cand;
                                best_neighbor_pos = nb.pos;
                                best_dir = d;
                                best_portal_idx = nb.portal_idx;
                                best_neighbor_id = nb.id;
                            }
                        }
                    }
                }

                if (best_dir > 0 && best_dist < (1.2 * 1.2)) {
                    new_pos = best_cand;
                    m_snap_active = true;
                    m_snap_guide_p0 = best_neighbor_pos;
                    m_snap_guide_p1 = best_cand;
                    m_snap_guide_dir = best_dir;

                    // Update portal direction to reflect authentic 8-way compass alignment
                    if (cur_node && best_portal_idx >= 0 && best_portal_idx < (int)cur_node->portals.size()) {
                        cur_node->portals[best_portal_idx].direction = best_dir;
                        cur_node->portals[best_portal_idx].has_direction = true;
                    }
                    if (!best_neighbor_id.isEmpty()) {
                        scmap::Node* rev_node = find_node(best_neighbor_id);
                        if (rev_node) {
                            int opp = ((best_dir + 3) % 8) + 1;
                            for (auto& pt : rev_node->portals) {
                                if (QString::fromStdString(pt.destination_name) == m_selected_node) {
                                    pt.direction = opp;
                                    pt.has_direction = true;
                                    break;
                                }
                            }
                        }
                    }
                } else {
                    // Discrete 0.5 unit grid snapping
                    new_pos = QPointF(std::round(raw_pos.x() * 2.0) / 2.0, std::round(raw_pos.y() * 2.0) / 2.0);
                    m_snap_active = false;
                }
            }
        }

        for (auto& np : m_node_positions) {
            if (np.id == m_selected_node) {
                np.wx = new_pos.x();
                np.wy = new_pos.y();
                break;
            }
        }
        m_modified = true;
        update();
        return;
    }

#endif
    // Hover detection
    QString hit = node_at(ev->pos());
    if (hit != m_hovered_node) {
        m_hovered_node = hit;
        update();
    }
}

void ScmapEditorView::mouseDoubleClickEvent(QMouseEvent* ev) {
    if (ev->button() != Qt::LeftButton || m_tool != Tool::Select) return;
    QString hit = node_at(ev->pos());
    if (!hit.isEmpty()) {
        emit nodeDoubleClicked(hit);
    }
}

void ScmapEditorView::wheelEvent(QWheelEvent* ev) {
    if (ev->position().y() <= TOOLBAR_HEIGHT) {
        ev->ignore();
        return;
    }
    const QPoint pixels = ev->pixelDelta();
    const QPoint angle = ev->angleDelta();
    if (ev->modifiers().testFlag(Qt::ShiftModifier)) {
        m_origin.rx() += !pixels.isNull() ? (pixels.x() ? pixels.x() : pixels.y())
                                        : (angle.x() ? angle.x() : angle.y()) / 2.0;
        update();
    } else if (angle.y() || pixels.y()) {
        const double steps = !pixels.isNull() ? pixels.y() / 60.0 : angle.y() / 120.0;
        zoom_at(m_zoom * std::pow(1.2, steps), ev->position());
    } else {
        m_origin.rx() += !pixels.isNull() ? pixels.x() : angle.x() / 2.0;
        update();
    }
    ev->accept();
}

void ScmapEditorView::contextMenuEvent(QContextMenuEvent* event) {
    if (!m_valid_document || event->pos().y() <= TOOLBAR_HEIGHT || is_in_minimap(event->pos())) return;
    if (m_tool == Tool::Move) return;
    const auto level = node_at(event->pos());
    QMenu menu(this);
    if (!level.isEmpty()) {
        select_node(level);
        menu.addAction(tr("Open Scene"), this, [this, level] { emit nodeDoubleClicked(level); });
        menu.addSeparator();
        menu.addAction(tr("Add Connected Level…"), this, [this, level] { add_connected_node_dialog(level); });
        menu.addAction(tr("Add Interior…"), this, [this, level] { add_interior_node_dialog(level); });
        menu.addAction(tr("Duplicate Level"), this, [this, level] { duplicate_node(level); });
#if defined(RUBY_NATIVE_SCMAP)
        menu.addAction(tr("Test Route…"), this, &ScmapEditorView::test_route);
#endif
        menu.addSeparator();
        menu.addAction(tr("Delete Level"), this, &ScmapEditorView::delete_selected);
    } else {
        const auto position = screen_to_world(event->pos());
        menu.addAction(tr("Add Level Here…"), this, [this, position] { add_node_dialog(position); });
        menu.addAction(tr("Add Zone…"), this, &ScmapEditorView::add_zone_dialog);
        auto* zones = menu.addMenu(tr("Inspect Zone"));
        for (const auto& zone : m_map.zones) {
            const auto name = QString::fromStdString(zone.name);
            zones->addAction(name, this, [this, name] { emit zoneSelected(name); });
        }
        zones->setEnabled(!m_map.zones.empty());
        menu.addSeparator();
        menu.addAction(tr("Frame Visible Levels"), this, &ScmapEditorView::fit_view);
        menu.addAction(m_show_interiors ? tr("Hide Interiors") : tr("Show Interiors"),
                       this, [this] { toggle_interiors(!m_show_interiors); });
    }
    menu.exec(event->globalPos());
}

void ScmapEditorView::keyPressEvent(QKeyEvent* ev) {
    if (!m_valid_document) {
        QWidget::keyPressEvent(ev);
        return;
    }
    switch (ev->key()) {
    case Qt::Key_Space:
        m_space_held = true;
        setCursor(Qt::OpenHandCursor);
        break;

    case Qt::Key_V:
        if (ev->modifiers() == Qt::NoModifier) set_tool(Tool::Select);
        break;

    case Qt::Key_M:
        if (ev->modifiers() == Qt::NoModifier) set_tool(Tool::Move);
        break;

    case Qt::Key_Escape:
        set_tool(Tool::Select);
        break;

    case Qt::Key_F:
        fit_view();
        break;

    case Qt::Key_Plus:
    case Qt::Key_Equal:
        zoom_in();
        break;

    case Qt::Key_Minus:
        zoom_out();
        break;

    case Qt::Key_0:
        if (ev->modifiers() & Qt::ControlModifier) zoom_reset();
        break;

    case Qt::Key_Y:
        if (ev->modifiers() & Qt::ControlModifier) redo();
        break;

    case Qt::Key_Z:
        if (ev->modifiers() & Qt::ControlModifier) {
            if (ev->modifiers() & Qt::ShiftModifier) redo();
            else undo();
        }
        break;

    case Qt::Key_Delete:
    case Qt::Key_Backspace:
        delete_selected();
        break;

    case Qt::Key_A:
        if (m_tool != Tool::Move && ev->modifiers() == Qt::NoModifier) add_node_dialog(screen_to_world(view_center()));
        break;

    default:
        QWidget::keyPressEvent(ev);
    }
}

void ScmapEditorView::keyReleaseEvent(QKeyEvent* ev) {
    if (ev->key() == Qt::Key_Space) {
        m_space_held = false;
        m_panning    = false;
        setCursor(m_tool == Tool::Link ? Qt::CrossCursor : m_tool == Tool::Move ? Qt::SizeAllCursor : Qt::ArrowCursor);
    }
    QWidget::keyReleaseEvent(ev);
}

void ScmapEditorView::resizeEvent(QResizeEvent*) {
    if (m_toolbar) {
        m_toolbar->setGeometry(0, 0, width(), TOOLBAR_HEIGHT);
    }
    if (m_layout.nodes.empty()) {
        m_origin = QPointF(width() / 2.0, (height() + TOOLBAR_HEIGHT) / 2.0);
    }
}

void ScmapEditorView::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (m_frame_on_show) {
        m_frame_on_show = false;
        fit_view();
    }
}

QPointF ScmapEditorView::node_world_pos(const QString& level_name) const {
    for (const auto& np : m_node_positions) {
        if (np.id == level_name)
            return QPointF(np.wx, np.wy);
    }
    return QPointF();
}
