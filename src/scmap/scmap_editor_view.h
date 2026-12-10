#pragma once
// ============================================================================
// scmap_editor_view.h — Visual scmap canvas editor
// ============================================================================

#include <QWidget>
#include <QPointF>
#include <QVector>
#include <QStack>
#include <QHash>
#include <QImage>
#include <QTimer>
#include "scmap_codec.h"
#include "scmap_layout.h"

class QLineEdit;
class QComboBox;
class QPushButton;
class QLabel;
class QToolButton;

class ScmapEditorView : public QWidget {
    Q_OBJECT

public:
    explicit ScmapEditorView(QWidget* parent = nullptr);

    void load_map(const scmap::ScMap& map);
    bool load_bytes(const QByteArray& data);
    bool open_document(const QString& path, const QByteArray& bytes, bool readable = true);
    void forget_document(const QString& path);
    QString selected_level() const { return m_selected_node; }
    QByteArray save_bytes() const;
    bool has_valid_document() const { return m_valid_document; }
    void select_node(const QString& name);
    void delete_zone(const QString& name);
    void begin_inspector_edit();
    void finish_inspector_edit(const QString& node = QString());
    const scmap::ScMap& get_map() const;
    scmap::ScMap& map() { return m_map; }
    const scmap::ScMap& map() const { return m_map; }
    bool is_modified() const;
    void mark_clean();

    void set_zone_filter(const QString& zone_name); // empty = all
    void set_search_filter(const QString& text);

    // Find node position in world space
    QPointF node_world_pos(const QString& level_name) const;

    void fit_view();
    void undo();
    void redo();
    void delete_selected();
    void auto_layout();
    void zoom_in();
    void zoom_out();
    void zoom_reset();
    void refresh();
    void show_issues();
    void test_route();

    void toggle_interiors(bool show);
    bool show_interiors() const { return m_show_interiors; }

    void add_node_dialog(const QPointF& world_pos = QPointF());
    void add_connected_node_dialog(const QString& src_node);
    void add_interior_node_dialog(const QString& parent_node);
    void duplicate_node(const QString& level_name);
    void add_zone_dialog();
    void connect_nodes(const QString& src, const QString& dst, int dir = 1);

signals:
    void nodeSelected(const QString& level_name);
    void nodeDoubleClicked(const QString& level_name);
    void zoneSelected(const QString& zone_name);
    void mapModified();
    void openSceneRequested(const QString& level_name);
    void moveModeChanged(bool enabled);

protected:
    void paintEvent(QPaintEvent* ev) override;
    void mousePressEvent(QMouseEvent* ev) override;
    void mouseReleaseEvent(QMouseEvent* ev) override;
    void mouseMoveEvent(QMouseEvent* ev) override;
    void mouseDoubleClickEvent(QMouseEvent* ev) override;
    void wheelEvent(QWheelEvent* ev) override;
    void keyPressEvent(QKeyEvent* ev) override;
    void keyReleaseEvent(QKeyEvent* ev) override;
    void resizeEvent(QResizeEvent* ev) override;
    void showEvent(QShowEvent* ev) override;
    void contextMenuEvent(QContextMenuEvent* ev) override;

private:
    struct NodePos {
        QString id;
        double wx = 0.0;
        double wy = 0.0;
        NodePos() = default;
        NodePos(const QString& _id, double _x, double _y) : id(_id), wx(_x), wy(_y) {}
    };

    // Canvas state
    scmap::ScMap   m_map;
    scmap::Layout  m_layout;
    QVector<NodePos> m_node_positions; // mirrors layout.nodes, overrideable

    QString m_selected_node;
    QString m_hovered_node;
    QString m_zone_filter;
    QString m_search_filter;
    bool    m_modified = false;
    bool    m_valid_document = true;
    QByteArray m_original_bytes;
    QByteArray m_clean_map;
    QStringList m_route;

    // View transform
    double  m_zoom   = 80.0;   // pixels per world unit
    QPointF m_origin;           // screen pixels of world (0,0)

    // Pan
    bool    m_panning   = false;
    QPointF m_pan_start;
    QPointF m_pan_origin_start;
    bool    m_space_held = false;

    // Drag node
    bool    m_dragging_node = false;
    QPointF m_drag_start_world;
    QPointF m_drag_node_start;
    scmap::ScMap       m_drag_pre_map;
    QVector<NodePos>   m_drag_pre_positions;

    // Authentic snap guide state
    bool    m_snap_active = false;
    QPointF m_snap_guide_p0;
    QPointF m_snap_guide_p1;
    int     m_snap_guide_dir = 0;

    // Connect mode (drag-to-connect)
    enum class Tool { Select, Move, Link };
    Tool m_tool = Tool::Select;
    void set_tool(Tool tool);
    bool    m_dragging_connection = false;
    QString m_connect_src_node;
    QPointF m_connect_cur_pos;

    // Minimap state
    QRectF  m_minimap_rect;
    bool    m_dragging_minimap = false;

    // Undo/Redo stack
    struct UndoState { scmap::ScMap map; QVector<NodePos> positions; };
    QStack<UndoState> m_undo_stack;
    QStack<UndoState> m_redo_stack;
    struct OpenMap {
        QByteArray bytes;
        QByteArray clean;
        scmap::ScMap map;
        QStack<UndoState> undo;
        QStack<UndoState> redo;
        QString selection;
        QString zone;
        QString search;
        QPointF origin;
        double zoom = 80;
        bool showInteriors = false;
        bool modified = false;
    };
    QHash<QString, OpenMap> m_open_maps;
    QString m_document_path;
    bool m_frame_on_show = false;
    bool m_background_shader_failed = false;
    QImage m_background;
    QSize m_background_size;

    // Zone colors
    QVector<QColor> m_zone_colors;
    QMap<QString, QColor> m_zone_color_map;

    // Top control bar
    QWidget*     m_toolbar = nullptr;
    QToolButton* m_add_node_btn = nullptr;
    QToolButton* m_select_btn = nullptr;
    QToolButton* m_move_btn = nullptr;
    QToolButton* m_connect_btn = nullptr;
    QToolButton* m_add_zone_btn = nullptr;
    QToolButton* m_toggle_interiors_btn = nullptr;
    QToolButton* m_fit_btn = nullptr;
    QToolButton* m_layout_btn = nullptr;
    QToolButton* m_del_btn = nullptr;
    QComboBox*   m_zone_filter_combo = nullptr;
    QLineEdit*   m_search_input = nullptr;
    QToolButton* m_zoom_btn = nullptr;
    QToolButton* m_issues_btn = nullptr;
    QLabel*      m_stats_label = nullptr;

    // Authentic game map sprites
    struct MapIcons {
        QPixmap node;
        QPixmap icon_town;
        QPixmap icon_boss;
        QPixmap icon_portal;
        QPixmap icon_portal_big;
        QPixmap icon_treasure;
        QPixmap icon_locked;
        QPixmap icon_checkmark;
        QPixmap icon_quest;
        QPixmap marker_selected;
        QPixmap marker_hero;
        QPixmap path;
        bool loaded = false;
        void load();
    } m_icons;

    mutable QMap<QRgb, QPixmap> m_tinted_node_cache;
    QPixmap get_tinted_node(const QColor& zone_color);

    bool m_show_interiors = false;

    void setup_toolbar();
    void update_toolbar_stats();
    void rebuild_layout();
    void recompute_zone_colors();
    void push_undo();
    void record_change();
    void zoom_at(double zoom, const QPointF& anchor);
    QPointF view_center() const;
    QRectF minimap_world_bounds() const;
    QRectF minimap_content() const;

    // Coordinate transforms
    QPointF world_to_screen(double wx, double wy) const;
    QPointF screen_to_world(const QPointF& sp) const;

    // Hit testing
    QString node_at(const QPointF& screen_pos) const;
    bool is_in_minimap(const QPointF& sp) const;
    void pan_minimap_to(const QPointF& sp);

    // Draw helpers
    void draw_background(QPainter& p);
    void draw_grid(QPainter& p);
    void draw_edges(QPainter& p, const QVector<bool>& visible);
    void draw_nodes(QPainter& p, const QVector<bool>& visible);
    void draw_snap_guide(QPainter& p);
    void draw_connection_preview(QPainter& p);
    void draw_minimap(QPainter& p);

    QVector<bool> compute_visibility() const;
    int calculate_direction(double dx, double dy) const;
    scmap::Node* find_node(const QString& name);

    static constexpr double NODE_BASE_SIZE = 57.0;
    static constexpr double NODE_RADIUS    = 28.5;
    static constexpr double MIN_ZOOM    = 6.0;
    static constexpr double MAX_ZOOM    = 480.0;
    static constexpr int    TOOLBAR_HEIGHT = 42;
};
