#pragma once
// ============================================================================
// inspector_panel.h — Professional Object & Asset Properties Inspector for Ruby GG
// Adapted with 1:1 scale, proportions, and CSS from SwordigoEditor
// ============================================================================

#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QScrollArea>
#include <QComboBox>
#include <QPushButton>
#include <QToolButton>
#include "tools/scene_loader.h"

namespace ruby::panels {

class InspectorPanel : public QWidget {
    Q_OBJECT

public:
    explicit InspectorPanel(QWidget* parent = nullptr);
    ~InspectorPanel() override = default;

    void inspect_file(const QString& path);
    void inspect_model_info(const QString& name, int meshCount, int vertCount);
    void inspect_scene(const av::SceneData& scene);
    void inspect_scene_object(const av::SceneData& scene, int object_index);
    void inspect_component(const av::SceneData& scene, int object_index, int component_index);
    void update_transform(float px, float py, float pz,
                          float rx, float rz, float ry,
                          float sx, float sy, float sz);
    void update_camera_bounds(const av::CameraBounds& cb);
    void append_component(const av::SceneComponent& comp);
    void clear_inspection();
    void set_object_hidden(bool hidden);
    int current_object_index() const { return m_inspected_object_idx; }
    int inspected_component_index() const { return m_inspected_component_idx; }

    static bool has_component_clipboard();
    static const av::SceneComponent& component_clipboard();
    static void set_component_clipboard(const av::SceneComponent& comp);

signals:
    void objectTransformChanged(int object_index,
                                float px, float py, float pz,
                                float rx, float rz, float ry,
                                float sx, float sy, float sz);
    void objectIdentityChanged(int object_index, const QString& name, const QString& tmpl);
    void objectHiddenChanged(int object_index, bool hidden);
    void unlinkTemplateRequested(int object_index);
    void unlinkComponentRequested(int object_index, int component_index);
    void componentAdded(int object_index, const QString& comp_type);
    void componentRemoved(int object_index, int comp_index);
    void componentFieldChanged(int object_index, int comp_index, const av::SceneComponentField& field);
    void componentFieldRemoved(int object_index, int comp_index, uint32_t field_number);
    void componentPasted(int object_index, const av::SceneComponent& component);
    void groundMeshRegenNormals(int object_index);
    void groundMeshRenameTextureRequested(int object_index, bool is_top, const QString& new_texture);
    void cameraBoundsChanged(const av::CameraBounds& cb);
    void cameraBoundsFitRequested();
    void cameraBoundsFrameRequested();
    void cameraBoundsCaverDefaultRequested();
    void cameraBoundsRemoveRequested();
    void sceneManageImportsRequested();
    void sceneImportLibraryRequested(const QString& library_stem);

public:
    void set_asset_roots(const std::vector<std::string>& roots) { m_asset_roots = roots; }

private slots:
    void on_transform_spinbox_changed();
    void on_bounds_spinbox_changed();
    void on_identity_changed();
    void on_hidden_toggled(bool checked);
    void filter_properties(const QString& text);
    void show_template_picker();

private:
    void rebuild_components_ui(const av::SceneObject& obj);
    void rebuild_ground_meshes_ui(const av::SceneObject& obj);
    QWidget* make_component_widget(const av::SceneComponent& c, int component_index);

    // Swordigo-style widget builders
    QWidget* create_prop_row(const QString& key, QWidget* val_widget, const QString& tooltip = "");
    QWidget* create_group_header(const QString& title, QWidget* target_container);

    int m_inspected_object_idx = -1;
    int m_inspected_component_idx = -1;
    bool m_block_signals = false;
    av::SceneData m_last_scene;
    bool m_has_cached_scene = false;

    // Header bar (.panel-title)
    QWidget* m_header_bar = nullptr;
    QPushButton* m_back_btn = nullptr;
    QLabel* m_title_label = nullptr;
    QLineEdit* m_prop_search = nullptr;

    // Scroll container
    QScrollArea* m_scroll_area = nullptr;
    QWidget* m_container = nullptr;
    QVBoxLayout* m_container_layout = nullptr;

    // Focused Component Container (active in component inspection mode)
    QWidget* m_component_focus_widget = nullptr;
    QVBoxLayout* m_component_focus_layout = nullptr;

    // Asset Stats
    QWidget* m_stats_group = nullptr;
    QWidget* m_stats_container = nullptr;
    QLabel* m_mesh_count_label = nullptr;
    QLabel* m_vert_count_label = nullptr;

    // Object Identity
    QWidget* m_identity_group = nullptr;
    QWidget* m_identity_container = nullptr;
    QLineEdit* m_name_edit = nullptr;
    QLineEdit* m_template_edit = nullptr;
    QLabel* m_template_unregistered_label = nullptr;
    QPushButton* m_unlink_template_btn = nullptr;
    QPushButton* m_manage_imports_btn = nullptr;
    QCheckBox* m_hidden_check = nullptr;
    std::vector<std::string> m_asset_roots;

    // Transform
    QWidget* m_transform_group = nullptr;
    QWidget* m_transform_container = nullptr;
    QDoubleSpinBox* m_pos_x = nullptr;
    QDoubleSpinBox* m_pos_y = nullptr;
    QDoubleSpinBox* m_pos_z = nullptr;
    QDoubleSpinBox* m_rot_x = nullptr;
    QDoubleSpinBox* m_rot_z = nullptr;
    QDoubleSpinBox* m_rot_y = nullptr;
    QDoubleSpinBox* m_scale_x = nullptr;
    QDoubleSpinBox* m_scale_y = nullptr;
    QDoubleSpinBox* m_scale_z = nullptr;
    QCheckBox* m_uniform_scale = nullptr;

    // Asset References
    QWidget* m_refs_group = nullptr;
    QWidget* m_refs_container = nullptr;
    QLabel* m_mesh_name_label = nullptr;
    QLabel* m_texture_name_label = nullptr;
    QLabel* m_bg_name_label = nullptr;

    // Components
    QWidget* m_components_group = nullptr;
    QWidget* m_components_container = nullptr;
    QVBoxLayout* m_components_layout = nullptr;
    QComboBox* m_add_comp_combo = nullptr;
    QPushButton* m_add_comp_btn = nullptr;
    QPushButton* m_paste_comp_btn = nullptr;

    // Ground Meshes
    QWidget* m_ground_mesh_group = nullptr;
    QWidget* m_ground_mesh_container = nullptr;
    QVBoxLayout* m_ground_mesh_layout = nullptr;

    // Camera Bounds
    QWidget* m_bounds_group = nullptr;
    QWidget* m_bounds_container = nullptr;
    QDoubleSpinBox* m_bounds_x = nullptr;
    QDoubleSpinBox* m_bounds_y = nullptr;
    QDoubleSpinBox* m_bounds_w = nullptr;
    QDoubleSpinBox* m_bounds_h = nullptr;
    QLabel* m_bounds_max_x_label = nullptr;
    QLabel* m_bounds_max_y_label = nullptr;
    QLabel* m_bounds_center_label = nullptr;
    QPushButton* m_bounds_fit_btn = nullptr;
    QPushButton* m_bounds_frame_btn = nullptr;
    QPushButton* m_bounds_caver_default_btn = nullptr;
    QPushButton* m_bounds_remove_btn = nullptr;
    QLabel* m_bounds_abyss_label = nullptr;
};

} // namespace ruby::panels
