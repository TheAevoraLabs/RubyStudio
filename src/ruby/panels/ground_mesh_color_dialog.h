#pragma once
// ============================================================================
// ground_mesh_color_dialog.h — Quick RGBA Color Editor & Palette for GroundMeshes
// ============================================================================

#include <QDialog>
#include <functional>
#include <string>
#include "tools/scene_loader.h"

class QDoubleSpinBox;
class QSlider;
class QLineEdit;
class QLabel;

namespace ruby::panels {

class GroundMeshColorDialog : public QDialog {
    Q_OBJECT
public:
    explicit GroundMeshColorDialog(QWidget* parent,
                                   av::SceneObject& obj,
                                   const std::string& object_display_name,
                                   std::function<void(float, float, float, float)> on_preview = nullptr);
    ~GroundMeshColorDialog() override = default;

    float red() const;
    float green() const;
    float blue() const;
    float alpha() const;

private slots:
    void on_spinbox_changed();
    void on_slider_changed();
    void on_hex_changed(const QString& text);
    void on_pick_color_clicked();

private:
    void update_preview_and_notify();
    void set_color_internal(float r, float g, float b, float a, bool update_hex = true);

    av::SceneObject& m_obj;
    std::string m_name;
    std::function<void(float, float, float, float)> m_preview_cb;

    float m_initial_r = 1.0f;
    float m_initial_g = 1.0f;
    float m_initial_b = 1.0f;
    float m_initial_a = 1.0f;

    bool m_updating = false;

    QDoubleSpinBox* m_sb_r = nullptr;
    QDoubleSpinBox* m_sb_g = nullptr;
    QDoubleSpinBox* m_sb_b = nullptr;
    QDoubleSpinBox* m_sb_a = nullptr;

    QSlider* m_sl_r = nullptr;
    QSlider* m_sl_g = nullptr;
    QSlider* m_sl_b = nullptr;
    QSlider* m_sl_a = nullptr;

    QLineEdit* m_hex_edit = nullptr;
    QLabel* m_swatch = nullptr;
};

} // namespace ruby::panels
