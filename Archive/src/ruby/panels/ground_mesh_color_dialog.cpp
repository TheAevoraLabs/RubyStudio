// ============================================================================
// ground_mesh_color_dialog.cpp — Quick RGBA Color Editor & Palette for GroundMeshes
// ============================================================================

#include "ground_mesh_color_dialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QDoubleSpinBox>
#include <QSlider>
#include <QLineEdit>
#include <QPushButton>
#include <QColorDialog>
#include <QGroupBox>
#include <algorithm>
#include <cmath>

namespace ruby::panels {

GroundMeshColorDialog::GroundMeshColorDialog(QWidget* parent,
                                             av::SceneObject& obj,
                                             const std::string& object_display_name,
                                             std::function<void(float, float, float, float)> on_preview)
    : QDialog(parent)
    , m_obj(obj)
    , m_name(object_display_name)
    , m_preview_cb(std::move(on_preview))
{
    if (m_obj.has_ground_mesh_color) {
        m_initial_r = m_obj.ground_mesh_color[0];
        m_initial_g = m_obj.ground_mesh_color[1];
        m_initial_b = m_obj.ground_mesh_color[2];
        m_initial_a = m_obj.ground_mesh_color[3];
    }

    setWindowTitle(QString("GroundMesh RGBA Color — %1").arg(QString::fromStdString(m_name)));
    resize(420, 480);
    setStyleSheet(
        "QDialog { background: #16181d; color: #d7dae0; font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif; }"
        "QGroupBox { font-size: 11px; font-weight: 600; color: #8a909c; border: 1px solid #2f343f; border-radius: 4px; margin-top: 14px; padding-top: 10px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 8px; padding: 0 4px; }"
        "QLabel { font-size: 11px; color: #a0a6b2; }"
        "QDoubleSpinBox { background: #1e2128; color: #ffffff; border: 1px solid #3a404d; border-radius: 3px; padding: 2px 4px; font-family: monospace; font-size: 11px; }"
        "QDoubleSpinBox:focus { border-color: #4d9de0; }"
        "QLineEdit { background: #1e2128; color: #ffffff; border: 1px solid #3a404d; border-radius: 3px; padding: 3px 6px; font-family: monospace; font-size: 12px; }"
        "QLineEdit:focus { border-color: #4d9de0; }"
        "QSlider::groove:horizontal { height: 4px; background: #262a33; border-radius: 2px; }"
        "QSlider::sub-page:horizontal { background: #4d9de0; border-radius: 2px; }"
        "QSlider::handle:horizontal { width: 14px; margin: -5px 0; border-radius: 7px; background: #ffffff; border: 1px solid #3a404d; }"
        "QPushButton { background: #262a33; color: #ffffff; border: 1px solid #3a404d; border-radius: 3px; padding: 4px 10px; font-size: 11px; font-weight: 500; }"
        "QPushButton:hover { background: #2f343f; border-color: #4d9de0; }"
        "QPushButton:pressed { background: #1a1c23; }"
    );

    auto* main_lay = new QVBoxLayout(this);
    main_lay->setContentsMargins(14, 14, 14, 14);
    main_lay->setSpacing(12);

    // Title & Object badge
    auto* top_row = new QHBoxLayout();
    auto* title_lbl = new QLabel(QString("🎨 <b>GroundMesh Tint:</b> %1").arg(QString::fromStdString(m_name)), this);
    title_lbl->setStyleSheet("font-size: 13px; color: #ffffff;");
    top_row->addWidget(title_lbl);
    top_row->addStretch();
    main_lay->addLayout(top_row);

    // ── Swatch & Pick Button Row ──
    auto* preview_box = new QWidget(this);
    preview_box->setStyleSheet("background: #1e2128; border: 1px solid #2f343f; border-radius: 4px;");
    auto* pb_lay = new QHBoxLayout(preview_box);
    pb_lay->setContentsMargins(8, 8, 8, 8);
    pb_lay->setSpacing(10);

    m_swatch = new QLabel(preview_box);
    m_swatch->setFixedSize(54, 40);
    m_swatch->setStyleSheet("border: 1px solid #3a404d; border-radius: 3px; background-color: #ffffff;");
    pb_lay->addWidget(m_swatch);

    auto* hex_vbox = new QVBoxLayout();
    hex_vbox->setSpacing(2);
    auto* hex_title = new QLabel("Hex Color (#RRGGBBAA):", preview_box);
    hex_title->setStyleSheet("font-size: 10px; color: #8a909c; border: none; background: transparent;");
    hex_vbox->addWidget(hex_title);

    m_hex_edit = new QLineEdit("#FFFFFFFF", preview_box);
    m_hex_edit->setFixedHeight(24);
    hex_vbox->addWidget(m_hex_edit);
    pb_lay->addLayout(hex_vbox, 1);

    auto* pick_btn = new QPushButton("Pick Color...", preview_box);
    pick_btn->setFixedHeight(32);
    pb_lay->addWidget(pick_btn);

    main_lay->addWidget(preview_box);

    // ── Sliders Group ──
    auto* channels_group = new QGroupBox("RGBA CHANNELS", this);
    auto* cg_lay = new QGridLayout(channels_group);
    cg_lay->setContentsMargins(10, 14, 10, 10);
    cg_lay->setHorizontalSpacing(8);
    cg_lay->setVerticalSpacing(6);

    auto setup_channel = [this, cg_lay](int row, const QString& name, const QString& color_code,
                                        QDoubleSpinBox*& sb, QSlider*& sl, float initial_val) {
        auto* lbl = new QLabel(name, this);
        lbl->setStyleSheet(QString("font-weight: 600; color: %1; width: 45px;").arg(color_code));
        cg_lay->addWidget(lbl, row, 0);

        sl = new QSlider(Qt::Horizontal, this);
        sl->setRange(0, 255);
        sl->setValue(std::clamp(static_cast<int>(std::round(initial_val * 255.0f)), 0, 255));
        cg_lay->addWidget(sl, row, 1);

        sb = new QDoubleSpinBox(this);
        sb->setRange(0.0, 1.0);
        sb->setSingleStep(0.02);
        sb->setDecimals(2);
        sb->setFixedWidth(64);
        sb->setValue(initial_val);
        cg_lay->addWidget(sb, row, 2);

        connect(sb, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &GroundMeshColorDialog::on_spinbox_changed);
        connect(sl, &QSlider::valueChanged, this, &GroundMeshColorDialog::on_slider_changed);
    };

    setup_channel(0, "Red (R)",   "#f87171", m_sb_r, m_sl_r, m_initial_r);
    setup_channel(1, "Green (G)", "#4ade80", m_sb_g, m_sl_g, m_initial_g);
    setup_channel(2, "Blue (B)",  "#60a5fa", m_sb_b, m_sl_b, m_initial_b);
    setup_channel(3, "Alpha (A)", "#e2e8f0", m_sb_a, m_sl_a, m_initial_a);

    main_lay->addWidget(channels_group);

    // ── Presets Group ──
    auto* presets_group = new QGroupBox("SWORDIGO PRESET PALETTES", this);
    auto* pg_lay = new QGridLayout(presets_group);
    pg_lay->setContentsMargins(8, 12, 8, 8);
    pg_lay->setSpacing(6);

    struct PresetInfo {
        const char* label;
        float r, g, b, a;
    };
    static const PresetInfo presets[] = {
        { "🌿 Meadow Green",  0.40f, 0.85f, 0.40f, 1.0f },
        { "🌲 Forest Moss",   0.25f, 0.58f, 0.30f, 1.0f },
        { "🪨 Cave Stone",    0.70f, 0.70f, 0.75f, 1.0f },
        { "🍂 Dirt / Soil",   0.62f, 0.45f, 0.32f, 1.0f },
        { "❄️ Snowy Peak",    0.95f, 0.98f, 1.00f, 1.0f },
        { "🌋 Crimson Rock",  0.88f, 0.35f, 0.25f, 1.0f },
        { "☀️ Desert Gold",   0.90f, 0.80f, 0.48f, 1.0f },
        { "⚪ Pure White",    1.00f, 1.00f, 1.00f, 1.0f },
    };

    for (int i = 0; i < 8; ++i) {
        auto* btn = new QPushButton(presets[i].label, presets_group);
        btn->setFixedHeight(24);
        float pr = presets[i].r, pg = presets[i].g, pb = presets[i].b, pa = presets[i].a;
        connect(btn, &QPushButton::clicked, this, [this, pr, pg, pb, pa]() {
            set_color_internal(pr, pg, pb, pa);
        });
        pg_lay->addWidget(btn, i / 2, i % 2);
    }
    main_lay->addWidget(presets_group);

    // ── Bottom Action Buttons ──
    auto* bot_row = new QHBoxLayout();
    bot_row->setSpacing(8);

    auto* reset_btn = new QPushButton("Reset to Original", this);
    reset_btn->setFixedHeight(28);
    connect(reset_btn, &QPushButton::clicked, this, [this]() {
        set_color_internal(m_initial_r, m_initial_g, m_initial_b, m_initial_a);
    });
    bot_row->addWidget(reset_btn);

    bot_row->addStretch();

    auto* cancel_btn = new QPushButton("Cancel", this);
    cancel_btn->setFixedHeight(28);
    connect(cancel_btn, &QPushButton::clicked, this, [this]() {
        // Restore initial color on cancel
        if (m_preview_cb) m_preview_cb(m_initial_r, m_initial_g, m_initial_b, m_initial_a);
        reject();
    });
    bot_row->addWidget(cancel_btn);

    auto* ok_btn = new QPushButton("Apply Color", this);
    ok_btn->setFixedHeight(28);
    ok_btn->setStyleSheet(
        "QPushButton { background: #2563eb; color: #ffffff; border: 1px solid #1d4ed8; border-radius: 3px; font-weight: 600; padding: 4px 16px; }"
        "QPushButton:hover { background: #3b82f6; }"
    );
    connect(ok_btn, &QPushButton::clicked, this, &QDialog::accept);
    bot_row->addWidget(ok_btn);

    main_lay->addLayout(bot_row);

    connect(m_hex_edit, &QLineEdit::textChanged, this, &GroundMeshColorDialog::on_hex_changed);
    connect(pick_btn, &QPushButton::clicked, this, &GroundMeshColorDialog::on_pick_color_clicked);

    // Initial update
    set_color_internal(m_initial_r, m_initial_g, m_initial_b, m_initial_a);
}

float GroundMeshColorDialog::red() const   { return static_cast<float>(m_sb_r->value()); }
float GroundMeshColorDialog::green() const { return static_cast<float>(m_sb_g->value()); }
float GroundMeshColorDialog::blue() const  { return static_cast<float>(m_sb_b->value()); }
float GroundMeshColorDialog::alpha() const { return static_cast<float>(m_sb_a->value()); }

void GroundMeshColorDialog::on_spinbox_changed() {
    if (m_updating) return;
    m_updating = true;
    m_sl_r->setValue(std::clamp(static_cast<int>(std::round(m_sb_r->value() * 255.0)), 0, 255));
    m_sl_g->setValue(std::clamp(static_cast<int>(std::round(m_sb_g->value() * 255.0)), 0, 255));
    m_sl_b->setValue(std::clamp(static_cast<int>(std::round(m_sb_b->value() * 255.0)), 0, 255));
    m_sl_a->setValue(std::clamp(static_cast<int>(std::round(m_sb_a->value() * 255.0)), 0, 255));
    m_updating = false;
    update_preview_and_notify();
}

void GroundMeshColorDialog::on_slider_changed() {
    if (m_updating) return;
    m_updating = true;
    m_sb_r->setValue(m_sl_r->value() / 255.0);
    m_sb_g->setValue(m_sl_g->value() / 255.0);
    m_sb_b->setValue(m_sl_b->value() / 255.0);
    m_sb_a->setValue(m_sl_a->value() / 255.0);
    m_updating = false;
    update_preview_and_notify();
}

void GroundMeshColorDialog::on_hex_changed(const QString& text) {
    if (m_updating) return;
    QString clean = text.trimmed();
    if (clean.startsWith('#')) clean.remove(0, 1);
    if (clean.length() != 6 && clean.length() != 8) return;

    bool ok_r = false, ok_g = false, ok_b = false, ok_a = true;
    int r = clean.mid(0, 2).toInt(&ok_r, 16);
    int g = clean.mid(2, 2).toInt(&ok_g, 16);
    int b = clean.mid(4, 2).toInt(&ok_b, 16);
    int a = 255;
    if (clean.length() == 8) a = clean.mid(6, 2).toInt(&ok_a, 16);

    if (ok_r && ok_g && ok_b && ok_a) {
        set_color_internal(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f, false);
    }
}

void GroundMeshColorDialog::on_pick_color_clicked() {
    QColor cur(std::clamp(static_cast<int>(red() * 255.0f), 0, 255),
               std::clamp(static_cast<int>(green() * 255.0f), 0, 255),
               std::clamp(static_cast<int>(blue() * 255.0f), 0, 255),
               std::clamp(static_cast<int>(alpha() * 255.0f), 0, 255));
    QColor chosen = QColorDialog::getColor(cur, this, "Select GroundMesh Color", QColorDialog::ShowAlphaChannel);
    if (chosen.isValid()) {
        set_color_internal(chosen.redF(), chosen.greenF(), chosen.blueF(), chosen.alphaF());
    }
}

void GroundMeshColorDialog::set_color_internal(float r, float g, float b, float a, bool update_hex) {
    m_updating = true;
    m_sb_r->setValue(std::clamp(r, 0.0f, 1.0f));
    m_sb_g->setValue(std::clamp(g, 0.0f, 1.0f));
    m_sb_b->setValue(std::clamp(b, 0.0f, 1.0f));
    m_sb_a->setValue(std::clamp(a, 0.0f, 1.0f));

    m_sl_r->setValue(std::clamp(static_cast<int>(std::round(r * 255.0f)), 0, 255));
    m_sl_g->setValue(std::clamp(static_cast<int>(std::round(g * 255.0f)), 0, 255));
    m_sl_b->setValue(std::clamp(static_cast<int>(std::round(b * 255.0f)), 0, 255));
    m_sl_a->setValue(std::clamp(static_cast<int>(std::round(a * 255.0f)), 0, 255));

    if (update_hex && m_hex_edit) {
        int ir = std::clamp(static_cast<int>(std::round(r * 255.0f)), 0, 255);
        int ig = std::clamp(static_cast<int>(std::round(g * 255.0f)), 0, 255);
        int ib = std::clamp(static_cast<int>(std::round(b * 255.0f)), 0, 255);
        int ia = std::clamp(static_cast<int>(std::round(a * 255.0f)), 0, 255);
        m_hex_edit->setText(QString("#%1%2%3%4")
                                .arg(ir, 2, 16, QChar('0'))
                                .arg(ig, 2, 16, QChar('0'))
                                .arg(ib, 2, 16, QChar('0'))
                                .arg(ia, 2, 16, QChar('0')).toUpper());
    }

    m_updating = false;
    update_preview_and_notify();
}

void GroundMeshColorDialog::update_preview_and_notify() {
    float r = red(), g = green(), b = blue(), a = alpha();
    if (m_swatch) {
        int ir = std::clamp(static_cast<int>(std::round(r * 255.0f)), 0, 255);
        int ig = std::clamp(static_cast<int>(std::round(g * 255.0f)), 0, 255);
        int ib = std::clamp(static_cast<int>(std::round(b * 255.0f)), 0, 255);
        m_swatch->setStyleSheet(QString("border: 1px solid #3a404d; border-radius: 3px; background-color: rgb(%1, %2, %3);")
                                   .arg(ir).arg(ig).arg(ib));
    }
    if (m_preview_cb) {
        m_preview_cb(r, g, b, a);
    }
}

} // namespace ruby::panels
