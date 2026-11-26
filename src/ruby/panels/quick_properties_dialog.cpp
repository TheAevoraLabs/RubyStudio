// ============================================================================
// quick_properties_dialog.cpp — Floating In-Place Property & Component Editor
// ============================================================================

#include "quick_properties_dialog.h"
#include "ruby/panels/inspector_panel.h"
#include "ruby/viewport/viewport_3d_widget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

namespace ruby::panels {

QuickPropertiesDialog::QuickPropertiesDialog(QWidget* parent,
                                             ruby::viewport::Viewport3DWidget* viewport,
                                             int object_index,
                                             int focus_component)
    : QDialog(parent)
    , m_viewport(viewport)
    , m_object_index(object_index)
{
    setWindowFlags(Qt::Dialog | Qt::WindowCloseButtonHint);
    resize(460, 620);
    setStyleSheet("QDialog { background: #16181d; color: #d7dae0; }");

    auto* lay = new QVBoxLayout(this);
    lay->setContentsMargins(8, 8, 8, 8);
    lay->setSpacing(6);

    // Title banner
    auto* header = new QWidget(this);
    auto* hl = new QHBoxLayout(header);
    hl->setContentsMargins(4, 2, 4, 4);
    hl->setSpacing(8);

    std::string disp_name = "Object #" + std::to_string(object_index);
    if (m_viewport && m_viewport->has_scene()) {
        const auto& sc = m_viewport->scene();
        if (object_index >= 0 && object_index < static_cast<int>(sc.objects.size())) {
            const auto& obj = sc.objects[object_index];
            disp_name = obj.name.empty() ? obj.template_name : obj.name;
            if (disp_name.empty()) disp_name = "Object #" + std::to_string(object_index);
        }
    }
    setWindowTitle(QString("⚙️ Object Properties — %1").arg(QString::fromStdString(disp_name)));

    auto* title_lbl = new QLabel(QString("⚙️ <b>%1</b> (Quick Properties)").arg(QString::fromStdString(disp_name)), header);
    title_lbl->setStyleSheet("font-size: 12px; color: #4d9de0;");
    hl->addWidget(title_lbl);
    hl->addStretch();

    lay->addWidget(header);

    m_inspector = new InspectorPanel(this);
    if (m_viewport) {
        m_inspector->set_asset_roots(m_viewport->scene_asset_roots_strings());
    }
    lay->addWidget(m_inspector, 1);

    // Connect Inspector signals to Viewport
    connect(m_inspector, &InspectorPanel::objectTransformChanged,
            this, [this](int idx, float px, float py, float pz,
                                float rx, float rz, float ry,
                                float sx, float sy, float sz) {
                if (!m_viewport || !m_viewport->has_scene()) return;
                auto& sc = m_viewport->editable_scene();
                if (idx < 0 || idx >= static_cast<int>(sc.objects.size())) return;
                auto& o = sc.objects[idx];
                o.pos_x = px; o.pos_y = py; o.pos_z = pz;
                o.rot_x = rx; o.rot_z = rz; o.rot_y = ry;
                o.scale_x = sx; o.scale_y = sx; o.scale_z = sx;
                m_viewport->refresh_edited_object();
                emit m_viewport->sceneEdited();
            });

    connect(m_inspector, &InspectorPanel::objectIdentityChanged,
            this, [this](int idx, const QString& name, const QString& tmpl) {
                if (!m_viewport || !m_viewport->has_scene()) return;
                auto& sc = m_viewport->editable_scene();
                if (idx < 0 || idx >= static_cast<int>(sc.objects.size())) return;
                sc.objects[idx].name = name.toStdString();
                if (sc.objects[idx].template_name != tmpl.toStdString()) {
                    m_viewport->set_scene_object_template(idx, tmpl);
                }
                m_viewport->refresh_edited_object();
                emit m_viewport->sceneEdited();
            });

    connect(m_inspector, &InspectorPanel::objectHiddenChanged,
            this, [this](int idx, bool hidden) {
                if (m_viewport) m_viewport->set_scene_object_visibility(idx, hidden);
            });

    connect(m_inspector, &InspectorPanel::componentAdded,
            this, [this](int idx, const QString& comp_type) {
                if (!m_viewport || !m_viewport->has_scene()) return;
                auto& sc = m_viewport->editable_scene();
                const std::string before = m_viewport->capture_scene_snapshot();
                if (av::scene_add_component(sc, static_cast<size_t>(idx), comp_type.toStdString())) {
                    m_viewport->refresh_edited_object();
                    m_inspector->inspect_scene_object(sc, idx);
                    m_viewport->push_scene_snapshot_undo(before, QString("Add Component %1").arg(comp_type));
                    emit m_viewport->sceneEdited();
                }
            });

    connect(m_inspector, &InspectorPanel::componentRemoved,
            this, [this](int idx, int comp_idx) {
                if (!m_viewport || !m_viewport->has_scene()) return;
                auto& sc = m_viewport->editable_scene();
                const std::string before = m_viewport->capture_scene_snapshot();
                if (av::scene_remove_component(sc, static_cast<size_t>(idx), static_cast<size_t>(comp_idx))) {
                    m_viewport->refresh_edited_object();
                    m_inspector->inspect_scene_object(sc, idx);
                    m_viewport->push_scene_snapshot_undo(before, "Remove Component");
                    emit m_viewport->sceneEdited();
                }
            });

    connect(m_inspector, &InspectorPanel::componentFieldChanged,
            this, [this](int idx, int comp_idx, const av::SceneComponentField& field) {
                if (!m_viewport || !m_viewport->has_scene()) return;
                auto& sc = m_viewport->editable_scene();
                if (idx < 0 || idx >= static_cast<int>(sc.objects.size())) return;
                auto& comps = sc.objects[idx].components;
                if (comp_idx < 0 || comp_idx >= static_cast<int>(comps.size())) return;
                const std::string before = m_viewport->capture_scene_snapshot();
                if (av::scene_set_component_field(comps[comp_idx], field)) {
                    m_viewport->refresh_edited_object();
                    m_viewport->push_scene_snapshot_undo(before, "Edit Component Field");
                    emit m_viewport->sceneEdited();
                }
            });

    connect(m_inspector, &InspectorPanel::unlinkTemplateRequested,
            this, [this](int idx) {
                if (!m_viewport || !m_viewport->has_scene()) return;
                const std::string before = m_viewport->capture_scene_snapshot();
                m_viewport->materialize_scene_object_template(idx);
                m_viewport->refresh_edited_object();
                m_inspector->inspect_scene_object(m_viewport->scene(), idx);
                m_viewport->push_scene_snapshot_undo(before, "Unlink Template");
                emit m_viewport->sceneEdited();
            });

    // Close button
    auto* btn_box = new QWidget(this);
    auto* bbl = new QHBoxLayout(btn_box);
    bbl->setContentsMargins(0, 4, 0, 0);
    bbl->addStretch();
    auto* close_btn = new QPushButton("Close", btn_box);
    close_btn->setStyleSheet(
        "QPushButton { background: #2f343f; color: #d7dae0; border: 1px solid #3a404d; padding: 4px 16px; border-radius: 3px; font-size: 11px; }"
        "QPushButton:hover { background: #3a404d; color: #ffffff; border-color: #4d9de0; }"
    );
    connect(close_btn, &QPushButton::clicked, this, &QDialog::accept);
    bbl->addWidget(close_btn);
    lay->addWidget(btn_box);

    // Initial inspection
    if (m_viewport && m_viewport->has_scene()) {
        const auto& sc = m_viewport->scene();
        if (focus_component >= 0) {
            m_inspector->inspect_component(sc, object_index, focus_component);
        } else {
            m_inspector->inspect_scene_object(sc, object_index);
        }
    }
}

} // namespace ruby::panels
