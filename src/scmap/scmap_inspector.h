#pragma once
// ============================================================================
// scmap_inspector.h — Inspector panel for scmap node/zone properties
// ============================================================================

#include <QWidget>
#include <QScrollArea>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include "scmap_codec.h"

class QGroupBox;
class QDoubleSpinBox;

class ScmapInspector : public QWidget {
    Q_OBJECT

public:
    explicit ScmapInspector(QWidget* parent = nullptr);

    void set_map(scmap::ScMap* map);
    void show_node(const QString& level_name);
    void show_zone(const QString& zone_name);
    void clear();
    void set_move_mode(bool enabled);

signals:
    void aboutToEdit();
    void nodeChanged(const QString& level_name);
    void nodeSelected(const QString& level_name);
    void zoneChanged(const QString& zone_name);
    void deleteNodeRequested(const QString& level_name);
    void deleteZoneRequested(const QString& zone_name);
    void addInteriorRequested(const QString& parent_node);

private slots:
    void apply_node_changes();
    void apply_zone_changes();
    void add_portal();
    void remove_portal(int index);
    void on_delete_node();
    void on_delete_zone();

private:
    void rebuild_portal_list();
    void rebuild_zone_combo();
    scmap::Node*  find_node(const QString& name) const;
    scmap::Zone*  find_zone(const QString& name) const;
    scmap::Zone*  node_zone(const QString& name) const;

    scmap::ScMap* m_map = nullptr;
    QString m_current_node;
    QString m_current_zone;

    QScrollArea* m_scroll = nullptr;
    QWidget*     m_content = nullptr;
    QVBoxLayout* m_content_layout = nullptr;

    // Node form
    QGroupBox*  m_node_group = nullptr;
#if defined(RUBY_NATIVE_SCMAP)
    QLabel* m_placement = nullptr;
    QWidget* m_coordinates = nullptr;
    QCheckBox* m_use_coordinates = nullptr;
    QDoubleSpinBox* m_position_x = nullptr;
    QDoubleSpinBox* m_position_y = nullptr;
#endif
    QLineEdit*  m_level_name = nullptr;
    QLineEdit*  m_title_edit = nullptr;
    QComboBox*  m_zone_combo = nullptr;
    QComboBox*  m_type_combo = nullptr;
    QSpinBox*   m_treasures  = nullptr;
    QSpinBox*   m_xp_level   = nullptr;
    QLineEdit*  m_music_edit = nullptr;
    QCheckBox*  m_has_portal = nullptr;
    QCheckBox*  m_hidden     = nullptr;
    QCheckBox*  m_ignore_stats = nullptr;
    QLabel*      m_treasures_summary = nullptr;
    QWidget*     m_parent_widget     = nullptr;
    QLabel*      m_parent_info       = nullptr;
    QPushButton* m_jump_parent_btn   = nullptr;
    QGroupBox*   m_subrooms_group    = nullptr;
    QVBoxLayout* m_subrooms_layout   = nullptr;
    QPushButton* m_add_subroom_btn   = nullptr;
    QPushButton* m_delete_node = nullptr;

    // Portals group
    QGroupBox*  m_portals_group = nullptr;
    QVBoxLayout* m_portals_layout = nullptr;
    QPushButton* m_add_portal_btn = nullptr;

    // Zone form
    QGroupBox*  m_zone_group = nullptr;
    QLineEdit*  m_zone_name  = nullptr;
    QLineEdit*  m_zone_title = nullptr;
    QSpinBox*   m_zone_xp    = nullptr;
    QLineEdit*  m_zone_music = nullptr;
    QPushButton* m_delete_zone = nullptr;

    // Empty label
    QLabel* m_empty_label = nullptr;

    bool m_updating = false;
    bool m_move_mode = false;
};
