#include "inspector_panel.h"
#include <QScrollArea>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QComboBox>
#include <QToolButton>
#include <QDialog>
#include <QDialogButtonBox>
#include <QColorDialog>
#include <QFileDialog>
#include <QMessageBox>
#include <QTimer>
#include <cmath>
#include <iomanip>
#include <set>
#include <sstream>
#include "ruby/editor/script_ide_widget.h"
#include "tools/scene_loader.h"
#include "platform/protobuf_reader.h"
#include <QEvent>
#include <QMenu>
#include <QDir>

namespace ruby::panels {

namespace {
constexpr float kRadToDeg = 180.0f / 3.14159265358979323846f;
constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
}

// Event filter to prevent mouse wheel from altering spinbox and combobox values while scrolling
class NoWheelEventFilter : public QObject {
public:
    explicit NoWheelEventFilter(QObject* parent = nullptr) : QObject(parent) {}
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (event->type() == QEvent::Wheel) {
            event->ignore();
            return true;
        }
        return QObject::eventFilter(watched, event);
    }
};

static NoWheelEventFilter* get_wheel_filter() {
    static NoWheelEventFilter s_filter;
    return &s_filter;
}

// Clipboard for copied components across inspect sessions.
static bool s_has_component_clipboard = false;
static av::SceneComponent s_component_clipboard;

bool InspectorPanel::has_component_clipboard() { return s_has_component_clipboard; }
const av::SceneComponent& InspectorPanel::component_clipboard() { return s_component_clipboard; }
void InspectorPanel::set_component_clipboard(const av::SceneComponent& comp) {
    s_component_clipboard = comp;
    s_has_component_clipboard = true;
}

static QString hex_encode(const std::string& bytes) {
    QString out;
    out.reserve(static_cast<int>(bytes.size() * 2));
    for (unsigned char b : bytes) {
        char buf[3];
        std::snprintf(buf, sizeof(buf), "%02X", b);
        out.append(buf);
    }
    return out;
}

static std::optional<std::string> hex_decode(const QString& hex_in) {
    QString t = hex_in;
    t.remove(' ');
    t.remove('\t');
    if ((t.size() % 2) != 0) return std::nullopt;
    std::string out;
    out.reserve(static_cast<size_t>(t.size() / 2));
    for (int i = 0; i < t.size(); i += 2) {
        bool hi_ok = false, lo_ok = false;
        const int hi = t.mid(i, 1).toInt(&hi_ok, 16);
        const int lo = t.mid(i + 1, 1).toInt(&lo_ok, 16);
        if (!hi_ok || !lo_ok) return std::nullopt;
        out.push_back(static_cast<char>((hi << 4) | lo));
    }
    return out;
}

static bool is_bool_field(const av::SceneComponentField& f) {
    static const char* kBoolNames[] = {
        "Hidden", "Locked", "Closed", "IsGround", "Collides",
        "ReceivesDamage", "InflictsDamage", "Enabled", "UnsafeGround",
        "ExecuteOnce", "StandAlone"
    };
    for (const char* n : kBoolNames)
        if (f.name == n) return true;
    return false;
}

static bool is_special_type(const av::SceneComponentField& f) {
    return f.name == "SpecialType";
}

static bool parse_rectangle_message(const std::string& bytes, float& x, float& y, float& w, float& h) {
    x = y = w = h = 0.0f;
    if (bytes.empty()) return false;
    try {
        proto::Reader r(bytes);
        proto::Field f;
        bool has_any = false;
        while (r.read_field(f)) {
            if (f.field_number == 1 && f.wire_type == proto::WIRE_I32) { x = f.float_val; has_any = true; }
            else if (f.field_number == 2 && f.wire_type == proto::WIRE_I32) { y = f.float_val; has_any = true; }
            else if (f.field_number == 3 && f.wire_type == proto::WIRE_I32) { w = f.float_val; has_any = true; }
            else if (f.field_number == 4 && f.wire_type == proto::WIRE_I32) { h = f.float_val; has_any = true; }
        }
        return has_any;
    } catch (...) {
        return false;
    }
}

static std::string build_rectangle_message(float x, float y, float w, float h) {
    proto::Writer wr;
    wr.write_float_field(1, x);
    wr.write_float_field(2, y);
    wr.write_float_field(3, w);
    wr.write_float_field(4, h);
    return wr.to_string();
}

static bool parse_vector2_message(const std::string& bytes, float& x, float& y) {
    x = y = 0.0f;
    if (bytes.empty()) return false;
    try {
        proto::Reader r(bytes);
        proto::Field f;
        bool has_any = false;
        while (r.read_field(f)) {
            if (f.field_number == 1 && f.wire_type == proto::WIRE_I32) { x = f.float_val; has_any = true; }
            else if (f.field_number == 2 && f.wire_type == proto::WIRE_I32) { y = f.float_val; has_any = true; }
        }
        return has_any;
    } catch (...) { return false; }
}

static std::string build_vector2_message(float x, float y) {
    proto::Writer wr;
    wr.write_float_field(1, x);
    wr.write_float_field(2, y);
    return wr.to_string();
}

static bool parse_vector3_message(const std::string& bytes, float& x, float& y, float& z) {
    x = y = z = 0.0f;
    if (bytes.empty()) return false;
    try {
        proto::Reader r(bytes);
        proto::Field f;
        bool has_any = false;
        while (r.read_field(f)) {
            if (f.field_number == 1 && f.wire_type == proto::WIRE_I32) { x = f.float_val; has_any = true; }
            else if (f.field_number == 2 && f.wire_type == proto::WIRE_I32) { y = f.float_val; has_any = true; }
            else if (f.field_number == 3 && f.wire_type == proto::WIRE_I32) { z = f.float_val; has_any = true; }
        }
        return has_any;
    } catch (...) { return false; }
}

static std::string build_vector3_message(float x, float y, float z) {
    proto::Writer wr;
    wr.write_float_field(1, x);
    wr.write_float_field(2, y);
    wr.write_float_field(3, z);
    return wr.to_string();
}

static bool parse_float_color_message(const std::string& bytes, float& r, float& g, float& b, float& a) {
    r = g = b = a = 1.0f;
    if (bytes.empty()) return false;
    try {
        proto::Reader rd(bytes);
        proto::Field f;
        bool has_any = false;
        while (rd.read_field(f)) {
            if (f.field_number == 1 && f.wire_type == proto::WIRE_I32) { r = f.float_val; has_any = true; }
            else if (f.field_number == 2 && f.wire_type == proto::WIRE_I32) { g = f.float_val; has_any = true; }
            else if (f.field_number == 3 && f.wire_type == proto::WIRE_I32) { b = f.float_val; has_any = true; }
            else if (f.field_number == 4 && f.wire_type == proto::WIRE_I32) { a = f.float_val; has_any = true; }
        }
        return has_any;
    } catch (...) { return false; }
}

static std::string build_float_color_message(float r, float g, float b, float a) {
    proto::Writer wr;
    wr.write_float_field(1, r);
    wr.write_float_field(2, g);
    wr.write_float_field(3, b);
    wr.write_float_field(4, a);
    return wr.to_string();
}

static bool open_lua_editor_dialog(QWidget* parent, const QString& title, std::string& in_out_source, std::string& out_error) {
    QDialog dlg(parent);
    dlg.setWindowTitle(title);
    dlg.resize(750, 520);
    dlg.setStyleSheet("QDialog { background: #16181d; color: #d7dae0; }");

    auto* lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(8, 8, 8, 8);
    lay->setSpacing(6);

    auto* ide = new ruby::editor::ScriptIDEWidget(&dlg);
    ide->load_buffer(QString::fromStdString(in_out_source), "trigger.lua", "lua");
    lay->addWidget(ide);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    btns->setStyleSheet(
        "QPushButton { background: #2f343f; color: #d7dae0; border: 1px solid #3a404d; padding: 4px 14px; border-radius: 2px; font-size: 11px; }"
        "QPushButton:hover { background: #3a404d; color: #ffffff; border-color: #4d9de0; }"
    );
    QObject::connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addWidget(btns);

    if (dlg.exec() == QDialog::Accepted) {
        in_out_source = ide->toPlainText().toStdString();
        return true;
    }
    return false;
}

static QWidget* make_field_editor(ruby::panels::InspectorPanel* panel, QWidget* parent,
                                  int object_index, int component_index,
                                  av::SceneComponentField f) {
    // Program scripts → "Edit Lua" button opening Lua IDE
    const bool is_program = (f.is_message && f.class_name == "Program") ||
                            !av::scene_program_source(f.bytes_value).empty() ||
                            (f.wire_type == proto::WIRE_LEN && (f.field_number == 9 || f.field_number == 10 || f.field_number == 12));
    if (is_program) {
        auto* row = new QWidget(parent);
        auto* hl = new QHBoxLayout(row);
        hl->setContentsMargins(0, 0, 0, 0);
        hl->setSpacing(4);

        QString btn_title = "Edit Lua…";
        if (!f.name.empty() && f.name.rfind("Field", 0) != 0) {
            btn_title = QString("Edit %1…").arg(QString::fromStdString(f.name));
        }

        auto* btn = new QPushButton(btn_title, row);
        btn->setToolTip("Open the embedded Lua program in editor");
        btn->setFixedHeight(20);
        btn->setStyleSheet(
            "QPushButton { background: #2f343f; color: #4d9de0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 6px; font-size: 11px; font-weight: 600; }"
            "QPushButton:hover { background: #3a404d; color: #ffffff; border-color: #4d9de0; }"
        );
        hl->addWidget(btn);

        auto* del_btn = new QPushButton("✕", row);
        del_btn->setFixedWidth(20);
        del_btn->setFixedHeight(20);
        del_btn->setToolTip("Remove this Lua trigger/chunk");
        del_btn->setStyleSheet(
            "QPushButton { background: #2f343f; color: #e05d5d; border: 1px solid #3a404d; border-radius: 2px; font-size: 10px; }"
            "QPushButton:hover { background: #7f1d1d; border-color: #ef4444; color: #ffffff; }"
        );
        hl->addWidget(del_btn);

        QObject::connect(del_btn, &QPushButton::clicked, panel, [panel, object_index, component_index, f]() {
            emit panel->componentFieldRemoved(object_index, component_index, f.field_number);
        });

        QObject::connect(btn, &QPushButton::clicked, panel, [panel, object_index, component_index, f]() mutable {
            std::string src = av::scene_program_source(f.bytes_value);
            std::string err;
            QString dlg_title = "Edit Program — " + QString::fromStdString(f.name.empty() ? ("Field " + std::to_string(f.field_number)) : f.name);
            if (open_lua_editor_dialog(panel, dlg_title, src, err)) {
                std::string new_bytes = f.bytes_value;
                std::string lua_error;
                const bool ok = av::scene_set_program_source(new_bytes, src, &lua_error);
                f.bytes_value = std::move(new_bytes);
                emit panel->componentFieldChanged(object_index, component_index, f);
                if (!ok && !lua_error.empty())
                    QMessageBox::warning(panel, "Lua compile error", QString::fromStdString(lua_error));
            }
        });
        return row;
    }

    // FloatColor / Color structured message (R, G, B, A) with interactive swatch
    const bool is_color = (f.is_message && (f.class_name == "FloatColor" || f.class_name == "Color" ||
                                            f.name.find("Color") != std::string::npos || f.name.find("color") != std::string::npos));
    if (is_color) {
        float r = 1.0f, g = 1.0f, b = 1.0f, a = 1.0f;
        parse_float_color_message(f.bytes_value, r, g, b, a);

        auto* c_widget = new QWidget(parent);
        auto* hl = new QHBoxLayout(c_widget);
        hl->setContentsMargins(0, 0, 0, 0);
        hl->setSpacing(4);

        auto* swatch = new QPushButton(c_widget);
        swatch->setFixedSize(30, 20);
        swatch->setCursor(Qt::PointingHandCursor);
        swatch->setToolTip("Click to choose color from palette");

        auto update_swatch_css = [swatch](float cr, float cg, float cb, float ca) {
            int ir = std::clamp(static_cast<int>(cr * 255.0f), 0, 255);
            int ig = std::clamp(static_cast<int>(cg * 255.0f), 0, 255);
            int ib = std::clamp(static_cast<int>(cb * 255.0f), 0, 255);
            double da = std::clamp(static_cast<double>(ca), 0.0, 1.0);
            swatch->setStyleSheet(QString(
                "QPushButton { background-color: rgba(%1, %2, %3, %4); border: 1px solid #4a5260; border-radius: 3px; }"
                "QPushButton:hover { border: 1px solid #4d9de0; }"
            ).arg(ir).arg(ig).arg(ib).arg(da));
        };
        update_swatch_css(r, g, b, a);
        hl->addWidget(swatch);

        const QString spin_style =
            "QDoubleSpinBox { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 2px; font-family: monospace; font-size: 11px; }"
            "QDoubleSpinBox:focus { border-color: #4d9de0; }";

        auto make_cbox = [&](const char* prefix, float val) {
            auto* box = new QDoubleSpinBox(c_widget);
            box->setRange(0.0, 1.0);
            box->setDecimals(2);
            box->setSingleStep(0.05);
            box->setValue(val);
            box->setPrefix(prefix);
            box->setStyleSheet(spin_style);
            return box;
        };

        auto* sr = make_cbox("R: ", r);
        auto* sg = make_cbox("G: ", g);
        auto* sb = make_cbox("B: ", b);
        auto* sa = make_cbox("A: ", a);

        hl->addWidget(sr);
        hl->addWidget(sg);
        hl->addWidget(sb);
        hl->addWidget(sa);

        auto update_color = [panel, object_index, component_index, f, sr, sg, sb, sa, update_swatch_css]() mutable {
            float nr = static_cast<float>(sr->value());
            float ng = static_cast<float>(sg->value());
            float nb = static_cast<float>(sb->value());
            float na = static_cast<float>(sa->value());
            update_swatch_css(nr, ng, nb, na);
            f.bytes_value = build_float_color_message(nr, ng, nb, na);
            emit panel->componentFieldChanged(object_index, component_index, f);
        };

        QObject::connect(sr, QOverload<double>::of(&QDoubleSpinBox::valueChanged), panel, update_color);
        QObject::connect(sg, QOverload<double>::of(&QDoubleSpinBox::valueChanged), panel, update_color);
        QObject::connect(sb, QOverload<double>::of(&QDoubleSpinBox::valueChanged), panel, update_color);
        QObject::connect(sa, QOverload<double>::of(&QDoubleSpinBox::valueChanged), panel, update_color);

        QObject::connect(swatch, &QPushButton::clicked, panel, [panel, sr, sg, sb, sa, f]() {
            QColor current_col = QColor::fromRgbF(sr->value(), sg->value(), sb->value(), sa->value());
            QColor picked = QColorDialog::getColor(current_col, panel, "Pick " + QString::fromStdString(f.name),
                                                   QColorDialog::ShowAlphaChannel | QColorDialog::DontUseNativeDialog);
            if (picked.isValid()) {
                sr->setValue(picked.redF());
                sg->setValue(picked.greenF());
                sb->setValue(picked.blueF());
                sa->setValue(picked.alphaF());
            }
        });

        return c_widget;
    }

    // Rectangle structured message (X, Y, Width, Height)
    if (f.class_name == "Rectangle" || f.name == "Rectangle" || f.name == "LocalAabb" || f.name == "DrawBounds" || f.name == "BoundingBox") {
        float rx = 0.0f, ry = 0.0f, rw = 0.0f, rh = 0.0f;
        parse_rectangle_message(f.bytes_value, rx, ry, rw, rh);
        auto* rw_widget = new QWidget(parent);
        auto* hl = new QHBoxLayout(rw_widget);
        hl->setContentsMargins(0, 0, 0, 0);
        hl->setSpacing(4);

        const QString spin_style =
            "QDoubleSpinBox { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 3px; font-family: monospace; font-size: 11px; }"
            "QDoubleSpinBox:focus { border-color: #4d9de0; }";

        auto make_box = [&](const char* prefix, float val) {
            auto* box = new QDoubleSpinBox(rw_widget);
            box->setRange(-1e6, 1e6);
            box->setDecimals(2);
            box->setSingleStep(1.0);
            box->setValue(val);
            box->setPrefix(prefix);
            box->setStyleSheet(spin_style);
            return box;
        };

        auto* sx = make_box("X: ", rx);
        auto* sy = make_box("Y: ", ry);
        auto* sw = make_box("W: ", rw);
        auto* sh = make_box("H: ", rh);
        hl->addWidget(sx);
        hl->addWidget(sy);
        hl->addWidget(sw);
        hl->addWidget(sh);

        auto update_rect = [panel, object_index, component_index, f, sx, sy, sw, sh]() mutable {
            f.bytes_value = build_rectangle_message(sx->value(), sy->value(), sw->value(), sh->value());
            emit panel->componentFieldChanged(object_index, component_index, f);
        };
        QObject::connect(sx, QOverload<double>::of(&QDoubleSpinBox::valueChanged), panel, update_rect);
        QObject::connect(sy, QOverload<double>::of(&QDoubleSpinBox::valueChanged), panel, update_rect);
        QObject::connect(sw, QOverload<double>::of(&QDoubleSpinBox::valueChanged), panel, update_rect);
        QObject::connect(sh, QOverload<double>::of(&QDoubleSpinBox::valueChanged), panel, update_rect);
        return rw_widget;
    }

    // Vector3 structured message (X, Y, Z) - Priority before Vector2 so 3D origins/offsets get all 3 coordinates
    if (f.class_name == "Vector3" || f.name == "Vector3" || f.name == "Offset" || f.name == "Origin" ||
        f.name == "RotationAxis" || f.name == "ParticleSpread") {
        float vx = 0.0f, vy = 0.0f, vz = 0.0f;
        parse_vector3_message(f.bytes_value, vx, vy, vz);
        auto* v_widget = new QWidget(parent);
        auto* hl = new QHBoxLayout(v_widget);
        hl->setContentsMargins(0, 0, 0, 0);
        hl->setSpacing(4);
        const QString spin_style =
            "QDoubleSpinBox { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 3px; font-family: monospace; font-size: 11px; }"
            "QDoubleSpinBox:focus { border-color: #4d9de0; }";
        auto* sx = new QDoubleSpinBox(v_widget); sx->setRange(-1e6, 1e6); sx->setDecimals(2); sx->setValue(vx); sx->setPrefix("X: "); sx->setStyleSheet(spin_style);
        auto* sy = new QDoubleSpinBox(v_widget); sy->setRange(-1e6, 1e6); sy->setDecimals(2); sy->setValue(vy); sy->setPrefix("Y: "); sy->setStyleSheet(spin_style);
        auto* sz = new QDoubleSpinBox(v_widget); sz->setRange(-1e6, 1e6); sz->setDecimals(2); sz->setValue(vz); sz->setPrefix("Z: "); sz->setStyleSheet(spin_style);
        hl->addWidget(sx); hl->addWidget(sy); hl->addWidget(sz);
        auto update_v3 = [panel, object_index, component_index, f, sx, sy, sz]() mutable {
            f.bytes_value = build_vector3_message(sx->value(), sy->value(), sz->value());
            emit panel->componentFieldChanged(object_index, component_index, f);
        };
        QObject::connect(sx, QOverload<double>::of(&QDoubleSpinBox::valueChanged), panel, update_v3);
        QObject::connect(sy, QOverload<double>::of(&QDoubleSpinBox::valueChanged), panel, update_v3);
        QObject::connect(sz, QOverload<double>::of(&QDoubleSpinBox::valueChanged), panel, update_v3);
        return v_widget;
    }

    // Vector2 structured message (X, Y)
    if (f.class_name == "Vector2" || f.name == "Vector2" || f.name == "Center") {
        float vx = 0.0f, vy = 0.0f;
        parse_vector2_message(f.bytes_value, vx, vy);
        auto* v_widget = new QWidget(parent);
        auto* hl = new QHBoxLayout(v_widget);
        hl->setContentsMargins(0, 0, 0, 0);
        hl->setSpacing(4);
        const QString spin_style =
            "QDoubleSpinBox { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 3px; font-family: monospace; font-size: 11px; }"
            "QDoubleSpinBox:focus { border-color: #4d9de0; }";
        auto* sx = new QDoubleSpinBox(v_widget); sx->setRange(-1e6, 1e6); sx->setDecimals(2); sx->setValue(vx); sx->setPrefix("X: "); sx->setStyleSheet(spin_style);
        auto* sy = new QDoubleSpinBox(v_widget); sy->setRange(-1e6, 1e6); sy->setDecimals(2); sy->setValue(vy); sy->setPrefix("Y: "); sy->setStyleSheet(spin_style);
        hl->addWidget(sx); hl->addWidget(sy);
        auto update_v2 = [panel, object_index, component_index, f, sx, sy]() mutable {
            f.bytes_value = build_vector2_message(sx->value(), sy->value());
            emit panel->componentFieldChanged(object_index, component_index, f);
        };
        QObject::connect(sx, QOverload<double>::of(&QDoubleSpinBox::valueChanged), panel, update_v2);
        QObject::connect(sy, QOverload<double>::of(&QDoubleSpinBox::valueChanged), panel, update_v2);
        return v_widget;
    }

    if (f.is_message) {
        auto* hex = new QLineEdit(hex_encode(f.bytes_value), parent);
        hex->setFixedHeight(20);
        hex->setStyleSheet(
            "QLineEdit { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; font-family: monospace; font-size: 11px; }"
            "QLineEdit:focus { border-color: #4d9de0; }"
        );
        hex->setToolTip("Raw nested message bytes (hex)");
        QObject::connect(hex, &QLineEdit::editingFinished, panel,
                         [panel, object_index, component_index, f, hex]() mutable {
            auto decoded = hex_decode(hex->text());
            if (decoded) {
                f.bytes_value = std::move(*decoded);
                emit panel->componentFieldChanged(object_index, component_index, f);
            } else {
                hex->setText(hex_encode(f.bytes_value));
            }
        });
        return hex;
    }

    if (f.wire_type == proto::WIRE_VARINT) {
        if (is_special_type(f)) {
            auto* combo = new QComboBox(parent);
            combo->setFixedHeight(20);
            combo->setStyleSheet(
                "QComboBox { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; font-size: 11px; }"
                "QComboBox QAbstractItemView { background: #1e2128; color: #d7dae0; selection-background-color: #31465e; }"
            );
            combo->addItem("0: None", 0);
            combo->addItem("1: Pickup", 1);
            combo->addItem("2: Portal", 2);
            combo->addItem("3: Collectable", 3);
            combo->addItem("4: Use", 4);
            combo->addItem("5: Blocks Damage", 5);
            combo->addItem("6: Grabbable", 6);
            combo->addItem("7: Pushable", 7);
            const int idx = combo->findData(static_cast<int>(f.varint_value));
            if (idx >= 0) combo->setCurrentIndex(idx);
            QObject::connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged), panel,
                             [panel, object_index, component_index, f, combo](int i) mutable {
                f.varint_value = static_cast<uint64_t>(combo->itemData(i).toInt());
                emit panel->componentFieldChanged(object_index, component_index, f);
            });
            return combo;
        }

        if (is_bool_field(f)) {
            auto* cb = new QCheckBox(parent);
            cb->setChecked(f.varint_value != 0);
            cb->setStyleSheet(
                "QCheckBox { spacing: 0px; }"
                "QCheckBox::indicator { width: 14px; height: 14px; border: 1px solid #3a404d; border-radius: 2px; background: #16181d; }"
                "QCheckBox::indicator:hover { border-color: #4d9de0; }"
                "QCheckBox::indicator:checked { background: #4d9de0; border-color: #4d9de0; }"
            );
            QObject::connect(cb, &QCheckBox::toggled, panel,
                             [panel, object_index, component_index, f](bool checked) mutable {
                f.varint_value = checked ? 1 : 0;
                emit panel->componentFieldChanged(object_index, component_index, f);
            });
            return cb;
        }

        auto* spin = new QSpinBox(parent);
        spin->setFixedHeight(20);
        spin->setStyleSheet(
            "QSpinBox { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; font-family: monospace; font-size: 11px; }"
            "QSpinBox:focus { border-color: #4d9de0; }"
        );
        spin->setRange(-2147483647, 2147483647);
        spin->setValue(static_cast<int>(f.varint_value));
        QObject::connect(spin, QOverload<int>::of(&QSpinBox::valueChanged), panel,
                         [panel, object_index, component_index, f](int v) mutable {
            f.varint_value = static_cast<uint64_t>(v);
            emit panel->componentFieldChanged(object_index, component_index, f);
        });
        return spin;
    }

    if (f.wire_type == proto::WIRE_I32) {
        auto* dspin = new QDoubleSpinBox(parent);
        dspin->setFixedHeight(20);
        dspin->setStyleSheet(
            "QDoubleSpinBox { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; font-family: monospace; font-size: 11px; }"
            "QDoubleSpinBox:focus { border-color: #4d9de0; }"
        );
        dspin->setRange(-1e6, 1e6);
        dspin->setDecimals(3);
        dspin->setSingleStep(0.1);
        dspin->setValue(f.float_value);
        QObject::connect(dspin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), panel,
                         [panel, object_index, component_index, f](double v) mutable {
            f.float_value = static_cast<float>(v);
            emit panel->componentFieldChanged(object_index, component_index, f);
        });
        return dspin;
    }

    if (f.wire_type == proto::WIRE_I64) {
        auto* dspin = new QDoubleSpinBox(parent);
        dspin->setFixedHeight(20);
        dspin->setStyleSheet(
            "QDoubleSpinBox { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; font-family: monospace; font-size: 11px; }"
            "QDoubleSpinBox:focus { border-color: #4d9de0; }"
        );
        dspin->setRange(-1e9, 1e9);
        dspin->setDecimals(4);
        dspin->setSingleStep(0.1);
        dspin->setValue(f.double_value);
        QObject::connect(dspin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), panel,
                         [panel, object_index, component_index, f](double v) mutable {
            f.double_value = v;
            emit panel->componentFieldChanged(object_index, component_index, f);
        });
        return dspin;
    }

    if (f.wire_type == proto::WIRE_LEN) {
        bool printable = true;
        for (unsigned char c : f.bytes_value) {
            if (c < 0x20 && c != '\t' && c != '\r' && c != '\n') {
                printable = false;
                break;
            }
        }
        if (printable) {
            auto* le = new QLineEdit(QString::fromStdString(f.bytes_value), parent);
            le->setFixedHeight(20);
            le->setStyleSheet(
                "QLineEdit { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; font-family: monospace; font-size: 11px; }"
                "QLineEdit:focus { border-color: #4d9de0; }"
            );
            QObject::connect(le, &QLineEdit::editingFinished, panel,
                             [panel, object_index, component_index, f, le]() mutable {
                f.bytes_value = le->text().toStdString();
                emit panel->componentFieldChanged(object_index, component_index, f);
            });
            return le;
        }
        if (f.bytes_value.size() <= 64) {
            auto* hex = new QLineEdit(hex_encode(f.bytes_value), parent);
            hex->setFixedHeight(20);
            hex->setStyleSheet(
                "QLineEdit { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; font-family: monospace; font-size: 11px; }"
                "QLineEdit:focus { border-color: #4d9de0; }"
            );
            QObject::connect(hex, &QLineEdit::editingFinished, panel,
                             [panel, object_index, component_index, f, hex]() mutable {
                auto decoded = hex_decode(hex->text());
                if (decoded) {
                    f.bytes_value = std::move(*decoded);
                    emit panel->componentFieldChanged(object_index, component_index, f);
                } else {
                    hex->setText(hex_encode(f.bytes_value));
                }
            });
            return hex;
        }
    }

    auto* lbl = new QLabel(QString("<%1 bytes>").arg(f.bytes_value.size()), parent);
    lbl->setStyleSheet("color: #8a909c; font-family: monospace; font-size: 11px;");
    return lbl;
}

InspectorPanel::InspectorPanel(QWidget* parent) : QWidget(parent) {
    auto* root_layout = new QVBoxLayout(this);
    root_layout->setContentsMargins(0, 0, 0, 0);
    root_layout->setSpacing(0);

    // ── SwordigoEditor 1:1 Panel Title Bar (.panel-title) ──
    m_header_bar = new QWidget(this);
    m_header_bar->setObjectName("propertiesHeader");
    m_header_bar->setFixedHeight(26);
    m_header_bar->setStyleSheet(
        "QWidget#propertiesHeader { background: #262a33; border-bottom: 1px solid #3a404d; }"
    );

    auto* header_layout = new QHBoxLayout(m_header_bar);
    header_layout->setContentsMargins(8, 2, 8, 2);
    header_layout->setSpacing(6);

    m_back_btn = new QPushButton("← Back to Object", m_header_bar);
    m_back_btn->setFixedHeight(20);
    m_back_btn->setStyleSheet(
        "QPushButton { background: #2f343f; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 6px; color: #4d9de0; font-size: 10px; font-weight: 600; }"
        "QPushButton:hover { background: #3a404d; color: #ffffff; border-color: #4d9de0; }"
    );
    m_back_btn->hide();
    connect(m_back_btn, &QPushButton::clicked, this, [this]() {
        if (m_has_cached_scene && m_inspected_object_idx >= 0) {
            inspect_scene_object(m_last_scene, m_inspected_object_idx);
        }
    });
    header_layout->addWidget(m_back_btn);

    m_title_label = new QLabel("PROPERTIES", m_header_bar);
    m_title_label->setStyleSheet("font-weight: 600; color: #8a909c; font-size: 11px; letter-spacing: 0.5px;");
    header_layout->addWidget(m_title_label);

    header_layout->addStretch();

    // Embedded Search filter (.panel-search)
    m_prop_search = new QLineEdit(m_header_bar);
    m_prop_search->setPlaceholderText("Filter properties...");
    m_prop_search->setClearButtonEnabled(true);
    m_prop_search->setFixedWidth(115);
    m_prop_search->setFixedHeight(20);
    m_prop_search->setStyleSheet(
        "QLineEdit { background: #16181d; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; color: #d7dae0; font-size: 11px; }"
        "QLineEdit:focus { border-color: #4d9de0; outline: none; }"
        "QLineEdit::placeholder { color: #8a909c; }"
    );
    connect(m_prop_search, &QLineEdit::textChanged, this, &InspectorPanel::filter_properties);
    header_layout->addWidget(m_prop_search);

    root_layout->addWidget(m_header_bar);

    // ── Single Scroll Container (.panel-body) ──
    m_scroll_area = new QScrollArea(this);
    m_scroll_area->setWidgetResizable(true);
    m_scroll_area->setFrameShape(QFrame::NoFrame);
    m_scroll_area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll_area->setStyleSheet(
        "QScrollArea { background: #1e2128; border: none; }"
        "QScrollBar:vertical { background: #16181d; width: 8px; border: none; }"
        "QScrollBar::handle:vertical { background: #2f343f; border-radius: 4px; min-height: 20px; }"
        "QScrollBar::handle:vertical:hover { background: #3a404d; }"
    );
    root_layout->addWidget(m_scroll_area, 1);

    m_container = new QWidget(m_scroll_area);
    m_container->setStyleSheet("background: #1e2128; color: #d7dae0; font-size: 11px;");
    m_container_layout = new QVBoxLayout(m_container);
    m_container_layout->setContentsMargins(4, 4, 4, 4);
    m_container_layout->setSpacing(2);
    m_scroll_area->setWidget(m_container);

    // Focused Component Container (active when a component child row is clicked)
    m_component_focus_widget = new QWidget(m_container);
    m_component_focus_layout = new QVBoxLayout(m_component_focus_widget);
    m_component_focus_layout->setContentsMargins(0, 0, 0, 0);
    m_component_focus_layout->setSpacing(2);
    m_container_layout->addWidget(m_component_focus_widget);
    m_component_focus_widget->hide();

    // ── 1. Asset Properties Group ──
    m_stats_container = new QWidget(m_container);
    auto* stats_lay = new QVBoxLayout(m_stats_container);
    stats_lay->setContentsMargins(0, 0, 0, 0);
    stats_lay->setSpacing(1);
    m_mesh_count_label = new QLabel("-", m_stats_container);
    m_mesh_count_label->setStyleSheet("color: #d7dae0; font-family: monospace; font-size: 11px;");
    m_vert_count_label = new QLabel("-", m_stats_container);
    m_vert_count_label->setStyleSheet("color: #d7dae0; font-family: monospace; font-size: 11px;");
    stats_lay->addWidget(create_prop_row("Meshes", m_mesh_count_label));
    stats_lay->addWidget(create_prop_row("Vertices", m_vert_count_label));

    m_stats_group = new QWidget(m_container);
    auto* s_grp_lay = new QVBoxLayout(m_stats_group);
    s_grp_lay->setContentsMargins(0, 0, 0, 0);
    s_grp_lay->setSpacing(0);
    s_grp_lay->addWidget(create_group_header("Asset Properties", m_stats_container));
    s_grp_lay->addWidget(m_stats_container);
    m_container_layout->addWidget(m_stats_group);
    m_stats_group->hide();

    // ── 2. Object Identity Group ──
    m_identity_container = new QWidget(m_container);
    auto* ident_lay = new QVBoxLayout(m_identity_container);
    ident_lay->setContentsMargins(0, 0, 0, 0);
    ident_lay->setSpacing(1);

    auto* tmpl_box = new QWidget(m_identity_container);
    auto* tmpl_lay = new QHBoxLayout(tmpl_box);
    tmpl_lay->setContentsMargins(0, 0, 0, 0);
    tmpl_lay->setSpacing(4);

    m_template_edit = new QLineEdit(tmpl_box);
    m_template_edit->setFixedHeight(20);
    m_template_edit->setStyleSheet(
        "QLineEdit { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; font-family: monospace; font-size: 11px; }"
        "QLineEdit:focus { border-color: #4d9de0; }"
    );
    m_template_edit->setPlaceholderText("(none)");
    tmpl_lay->addWidget(m_template_edit, 1);

    m_template_unregistered_label = new QLabel("(unregistered)", tmpl_box);
    m_template_unregistered_label->setStyleSheet("QLabel { color: #f59e0b; font-weight: bold; font-size: 10px; margin-left: 2px; }");
    m_template_unregistered_label->hide();
    tmpl_lay->addWidget(m_template_unregistered_label);

    auto* tmpl_pick_btn = new QPushButton("…", tmpl_box);
    tmpl_pick_btn->setFixedWidth(22);
    tmpl_pick_btn->setFixedHeight(20);
    tmpl_pick_btn->setToolTip("Pick template from project libraries");
    tmpl_pick_btn->setStyleSheet(
        "QPushButton { background: #2f343f; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; font-weight: bold; font-size: 11px; }"
        "QPushButton:hover { background: #3a404d; color: #ffffff; border-color: #4d9de0; }"
    );
    connect(tmpl_pick_btn, &QPushButton::clicked, this, &InspectorPanel::show_template_picker);
    tmpl_lay->addWidget(tmpl_pick_btn);

    m_unlink_template_btn = new QPushButton("Unlink", tmpl_box);
    m_unlink_template_btn->setFixedHeight(20);
    m_unlink_template_btn->setToolTip("Unlink template: convert all inherited components to editable local components");
    m_unlink_template_btn->setStyleSheet(
        "QPushButton { background: #2f343f; color: #4d9de0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 6px; font-size: 10px; font-weight: 600; }"
        "QPushButton:hover { background: #3a404d; color: #ffffff; border-color: #4d9de0; }"
    );
    connect(m_unlink_template_btn, &QPushButton::clicked, this, [this]() {
        if (m_inspected_object_idx >= 0) emit unlinkTemplateRequested(m_inspected_object_idx);
    });
    tmpl_lay->addWidget(m_unlink_template_btn);

    m_manage_imports_btn = new QPushButton("Imports…", tmpl_box);
    m_manage_imports_btn->setFixedHeight(20);
    m_manage_imports_btn->setToolTip("View and edit .scl libraries imported by this scene");
    m_manage_imports_btn->setStyleSheet(
        "QPushButton { background: #2f343f; color: #9da5b4; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 6px; font-size: 10px; }"
        "QPushButton:hover { background: #3a404d; color: #ffffff; border-color: #4d9de0; }"
    );
    connect(m_manage_imports_btn, &QPushButton::clicked, this, &InspectorPanel::sceneManageImportsRequested);
    tmpl_lay->addWidget(m_manage_imports_btn);

    m_name_edit = new QLineEdit(m_identity_container);
    m_name_edit->setFixedHeight(20);
    m_name_edit->setStyleSheet(
        "QLineEdit { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; font-family: monospace; font-size: 11px; }"
        "QLineEdit:focus { border-color: #4d9de0; }"
    );
    m_name_edit->setPlaceholderText("(unnamed object)");

    m_hidden_check = new QCheckBox(m_identity_container);
    m_hidden_check->setChecked(true);
    m_hidden_check->setToolTip("Toggle object rendering in viewport");
    m_hidden_check->setStyleSheet(
        "QCheckBox { spacing: 0px; }"
        "QCheckBox::indicator { width: 14px; height: 14px; border: 1px solid #3a404d; border-radius: 2px; background: #16181d; }"
        "QCheckBox::indicator:hover { border-color: #4d9de0; }"
        "QCheckBox::indicator:checked { background: #4d9de0; border-color: #4d9de0; }"
    );

    ident_lay->addWidget(create_prop_row("Template", tmpl_box, "ObjectTemplate this object instantiates"));
    ident_lay->addWidget(create_prop_row("Name", m_name_edit, "Object unique identifier or scene name"));
    ident_lay->addWidget(create_prop_row("Visibility", m_hidden_check, "Toggle object rendering in viewport"));

    connect(m_name_edit, &QLineEdit::editingFinished, this, &InspectorPanel::on_identity_changed);
    connect(m_template_edit, &QLineEdit::editingFinished, this, &InspectorPanel::on_identity_changed);
    connect(m_hidden_check, &QCheckBox::toggled, this, &InspectorPanel::on_hidden_toggled);

    m_identity_group = new QWidget(m_container);
    auto* id_grp_lay = new QVBoxLayout(m_identity_group);
    id_grp_lay->setContentsMargins(0, 0, 0, 0);
    id_grp_lay->setSpacing(0);
    id_grp_lay->addWidget(create_group_header("Identity", m_identity_container));
    id_grp_lay->addWidget(m_identity_container);
    m_container_layout->addWidget(m_identity_group);

    // ── 3. Transform Group ──
    m_transform_container = new QWidget(m_container);
    auto* tf_lay = new QVBoxLayout(m_transform_container);
    tf_lay->setContentsMargins(0, 0, 0, 0);
    tf_lay->setSpacing(1);

    auto make_sb = [this](QDoubleSpinBox*& sb, double min_v, double max_v, double step, int dec, double def_v) {
        sb = new QDoubleSpinBox(m_transform_container);
        sb->setFixedHeight(20);
        sb->setStyleSheet(
            "QDoubleSpinBox { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; font-family: monospace; font-size: 11px; }"
            "QDoubleSpinBox:focus { border-color: #4d9de0; }"
        );
        sb->setRange(min_v, max_v);
        sb->setSingleStep(step);
        sb->setDecimals(dec);
        sb->setValue(def_v);
        sb->setButtonSymbols(QAbstractSpinBox::NoButtons);
        connect(sb, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                this, &InspectorPanel::on_transform_spinbox_changed);
    };

    make_sb(m_pos_x, -99999.0, 99999.0, 1.0, 2, 0.0);
    make_sb(m_pos_y, -99999.0, 99999.0, 1.0, 2, 0.0);
    make_sb(m_pos_z, -99999.0, 99999.0, 0.5, 3, 0.0);
    tf_lay->addWidget(create_prop_row("Position X", m_pos_x));
    tf_lay->addWidget(create_prop_row("Position Y", m_pos_y));
    tf_lay->addWidget(create_prop_row("Position Z", m_pos_z));

    make_sb(m_rot_x, -360.0, 360.0, 15.0, 1, 0.0);
    make_sb(m_rot_z, -360.0, 360.0, 15.0, 1, 0.0);
    make_sb(m_rot_y, -360.0, 360.0, 15.0, 1, 0.0);
    tf_lay->addWidget(create_prop_row("Rotation X", m_rot_x));
    tf_lay->addWidget(create_prop_row("Rotation Z", m_rot_z));
    tf_lay->addWidget(create_prop_row("Rotation Y", m_rot_y));

    // Preset buttons 0/90/180/270
    auto* preset_box = new QWidget(m_transform_container);
    auto* preset_lay = new QHBoxLayout(preset_box);
    preset_lay->setContentsMargins(0, 0, 0, 0);
    preset_lay->setSpacing(2);
    for (double a : {0.0, 90.0, 180.0, 270.0}) {
        auto* b = new QPushButton(QString("%1°").arg(static_cast<int>(a)), preset_box);
        b->setFixedHeight(20);
        b->setStyleSheet(
            "QPushButton { background: #2f343f; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; font-size: 10px; padding: 1px 4px; }"
            "QPushButton:hover { background: #3a404d; color: #ffffff; border-color: #4d9de0; }"
        );
        connect(b, &QPushButton::clicked, this, [this, a]() {
            if (m_block_signals || m_inspected_object_idx < 0) return;
            m_rot_y->setValue(a);
        });
        preset_lay->addWidget(b);
    }
    tf_lay->addWidget(create_prop_row("Angle Presets", preset_box));

    make_sb(m_scale_x, 0.001, 1000.0, 0.1, 3, 1.0);
    make_sb(m_scale_y, 0.001, 1000.0, 0.1, 3, 1.0);
    make_sb(m_scale_z, 0.001, 1000.0, 0.1, 3, 1.0);
    tf_lay->addWidget(create_prop_row("Scale", m_scale_x));

    m_uniform_scale = new QCheckBox(m_transform_container);
    m_uniform_scale->setChecked(true);
    m_uniform_scale->setVisible(false);

    m_transform_group = new QWidget(m_container);
    auto* tf_grp_lay = new QVBoxLayout(m_transform_group);
    tf_grp_lay->setContentsMargins(0, 0, 0, 0);
    tf_grp_lay->setSpacing(0);
    tf_grp_lay->addWidget(create_group_header("Transform", m_transform_container));
    tf_grp_lay->addWidget(m_transform_container);
    m_container_layout->addWidget(m_transform_group);

    // ── 4. Asset References Group ──
    m_refs_container = new QWidget(m_container);
    auto* refs_lay = new QVBoxLayout(m_refs_container);
    refs_lay->setContentsMargins(0, 0, 0, 0);
    refs_lay->setSpacing(1);
    m_mesh_name_label = new QLabel("-", m_refs_container);
    m_mesh_name_label->setStyleSheet("color: #8a909c; font-family: monospace; font-size: 11px;");
    m_texture_name_label = new QLabel("-", m_refs_container);
    m_texture_name_label->setStyleSheet("color: #8a909c; font-family: monospace; font-size: 11px;");
    m_bg_name_label = new QLabel("-", m_refs_container);
    m_bg_name_label->setStyleSheet("color: #8a909c; font-family: monospace; font-size: 11px;");

    refs_lay->addWidget(create_prop_row("Mesh", m_mesh_name_label));
    refs_lay->addWidget(create_prop_row("Texture", m_texture_name_label));
    refs_lay->addWidget(create_prop_row("Background", m_bg_name_label));

    m_refs_group = new QWidget(m_container);
    auto* refs_grp_lay = new QVBoxLayout(m_refs_group);
    refs_grp_lay->setContentsMargins(0, 0, 0, 0);
    refs_grp_lay->setSpacing(0);
    refs_grp_lay->addWidget(create_group_header("Asset References", m_refs_container));
    refs_grp_lay->addWidget(m_refs_container);
    m_container_layout->addWidget(m_refs_group);

    // ── 5. Ground Meshes Group ──
    m_ground_mesh_container = new QWidget(m_container);
    m_ground_mesh_layout = new QVBoxLayout(m_ground_mesh_container);
    m_ground_mesh_layout->setContentsMargins(0, 0, 0, 0);
    m_ground_mesh_layout->setSpacing(1);

    m_ground_mesh_group = new QWidget(m_container);
    auto* gm_grp_lay = new QVBoxLayout(m_ground_mesh_group);
    gm_grp_lay->setContentsMargins(0, 0, 0, 0);
    gm_grp_lay->setSpacing(0);
    gm_grp_lay->addWidget(create_group_header("Ground Meshes", m_ground_mesh_container));
    gm_grp_lay->addWidget(m_ground_mesh_container);
    m_container_layout->addWidget(m_ground_mesh_group);
    m_ground_mesh_group->hide();

    // ── 6. Camera Bounds Group ──
    m_bounds_container = new QWidget(m_container);
    auto* b_lay = new QVBoxLayout(m_bounds_container);
    b_lay->setContentsMargins(0, 0, 0, 0);
    b_lay->setSpacing(1);

    auto make_bounds_sb = [this](QDoubleSpinBox*& sb) {
        sb = new QDoubleSpinBox(m_bounds_container);
        sb->setFixedHeight(20);
        sb->setStyleSheet(
            "QDoubleSpinBox { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; font-family: monospace; font-size: 11px; }"
            "QDoubleSpinBox:focus { border-color: #4d9de0; }"
        );
        sb->setRange(-99999.0, 99999.0);
        sb->setSingleStep(10.0);
        sb->setDecimals(1);
        sb->setButtonSymbols(QAbstractSpinBox::NoButtons);
        connect(sb, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                this, &InspectorPanel::on_bounds_spinbox_changed);
    };

    make_bounds_sb(m_bounds_x);
    make_bounds_sb(m_bounds_y);
    make_bounds_sb(m_bounds_w);
    make_bounds_sb(m_bounds_h);

    b_lay->addWidget(create_prop_row("Bounds X (Left)", m_bounds_x));
    b_lay->addWidget(create_prop_row("Bounds Y (Abyss)", m_bounds_y));
    b_lay->addWidget(create_prop_row("Bounds Width", m_bounds_w));
    b_lay->addWidget(create_prop_row("Bounds Height", m_bounds_h));

    m_bounds_max_x_label = new QLabel("-", m_bounds_container);
    m_bounds_max_x_label->setStyleSheet("color: #8a909c; font-family: monospace; font-size: 11px;");
    b_lay->addWidget(create_prop_row("Right (X+W)", m_bounds_max_x_label));

    m_bounds_max_y_label = new QLabel("-", m_bounds_container);
    m_bounds_max_y_label->setStyleSheet("color: #8a909c; font-family: monospace; font-size: 11px;");
    b_lay->addWidget(create_prop_row("Ceiling (Y+H)", m_bounds_max_y_label));

    m_bounds_abyss_label = new QLabel("⚠️ Bottom Y is the Abyss. Hero takes fall damage if Y < Bottom.", m_bounds_container);
    m_bounds_abyss_label->setStyleSheet("color: #ef4444; font-size: 10px; font-weight: 500; padding: 2px 4px; background: rgba(239,68,68,0.1); border-radius: 2px;");
    b_lay->addWidget(m_bounds_abyss_label);

    auto* b_actions = new QWidget(m_bounds_container);
    auto* b_act_lay = new QHBoxLayout(b_actions);
    b_act_lay->setContentsMargins(0, 0, 0, 0);
    b_act_lay->setSpacing(4);
    m_bounds_caver_default_btn = new QPushButton("Caver Default", b_actions);
    m_bounds_caver_default_btn->setFixedHeight(20);
    m_bounds_caver_default_btn->setStyleSheet("QPushButton { background: #2f343f; color: #4d9de0; border: 1px solid #3a404d; border-radius: 2px; font-size: 10px; padding: 1px 4px; font-weight: 600; }");
    m_bounds_caver_default_btn->setToolTip("Reset bounds to original CaverEngine dimensions: {-2000, -1000, 4000, 2000}");
    m_bounds_fit_btn = new QPushButton("Fit Level", b_actions);
    m_bounds_fit_btn->setFixedHeight(20);
    m_bounds_fit_btn->setStyleSheet("QPushButton { background: #2f343f; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; font-size: 10px; padding: 1px 4px; }");
    m_bounds_frame_btn = new QPushButton("Frame View", b_actions);
    m_bounds_frame_btn->setFixedHeight(20);
    m_bounds_frame_btn->setStyleSheet("QPushButton { background: #2f343f; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; font-size: 10px; padding: 1px 4px; }");
    m_bounds_remove_btn = new QPushButton("Remove", b_actions);
    m_bounds_remove_btn->setFixedHeight(20);
    m_bounds_remove_btn->setStyleSheet("QPushButton { background: #2f343f; color: #e05d5d; border: 1px solid #3a404d; border-radius: 2px; font-size: 10px; padding: 1px 4px; }");
    b_act_lay->addWidget(m_bounds_caver_default_btn);
    b_act_lay->addWidget(m_bounds_fit_btn);
    b_act_lay->addWidget(m_bounds_frame_btn);
    b_act_lay->addWidget(m_bounds_remove_btn);
    b_lay->addWidget(create_prop_row("Bounds Actions", b_actions));

    connect(m_bounds_caver_default_btn, &QPushButton::clicked, this, &InspectorPanel::cameraBoundsCaverDefaultRequested);
    connect(m_bounds_fit_btn, &QPushButton::clicked, this, &InspectorPanel::cameraBoundsFitRequested);
    connect(m_bounds_frame_btn, &QPushButton::clicked, this, &InspectorPanel::cameraBoundsFrameRequested);
    connect(m_bounds_remove_btn, &QPushButton::clicked, this, &InspectorPanel::cameraBoundsRemoveRequested);

    m_bounds_group = new QWidget(m_container);
    auto* b_grp_lay = new QVBoxLayout(m_bounds_group);
    b_grp_lay->setContentsMargins(0, 0, 0, 0);
    b_grp_lay->setSpacing(0);
    b_grp_lay->addWidget(create_group_header("Camera Bounds", m_bounds_container));
    b_grp_lay->addWidget(m_bounds_container);
    m_container_layout->addWidget(m_bounds_group);
    m_bounds_group->hide();

    // ── 7. Components Group ──
    m_components_container = new QWidget(m_container);
    m_components_layout = new QVBoxLayout(m_components_container);
    m_components_layout->setContentsMargins(0, 0, 0, 0);
    m_components_layout->setSpacing(4);

    // Toolbar for Add / Paste
    auto* comp_bar = new QWidget(m_components_container);
    auto* comp_bar_lay = new QHBoxLayout(comp_bar);
    comp_bar_lay->setContentsMargins(0, 2, 0, 2);
    comp_bar_lay->setSpacing(4);

    m_add_comp_combo = new QComboBox(comp_bar);
    m_add_comp_combo->setFixedHeight(20);
    m_add_comp_combo->setStyleSheet(
        "QComboBox { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; font-size: 11px; }"
        "QComboBox QAbstractItemView { background: #1e2128; color: #d7dae0; selection-background-color: #31465e; }"
    );
    const auto comp_types = av::scene_component_types();
    for (const auto& t : comp_types) m_add_comp_combo->addItem(QString::fromStdString(t));
    comp_bar_lay->addWidget(m_add_comp_combo, 1);

    m_add_comp_btn = new QPushButton("+ Add", comp_bar);
    m_add_comp_btn->setFixedHeight(20);
    m_add_comp_btn->setStyleSheet(
        "QPushButton { background: #2f343f; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 6px; font-size: 11px; }"
        "QPushButton:hover { background: #3a404d; color: #ffffff; border-color: #4d9de0; }"
    );
    comp_bar_lay->addWidget(m_add_comp_btn);

    m_paste_comp_btn = new QPushButton("Paste", comp_bar);
    m_paste_comp_btn->setFixedHeight(20);
    m_paste_comp_btn->setEnabled(s_has_component_clipboard);
    m_paste_comp_btn->setStyleSheet(
        "QPushButton { background: #2f343f; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 6px; font-size: 11px; }"
        "QPushButton:hover { background: #3a404d; color: #ffffff; border-color: #4d9de0; }"
        "QPushButton:disabled { color: #8a909c; opacity: 0.5; }"
    );
    comp_bar_lay->addWidget(m_paste_comp_btn);

    connect(m_add_comp_btn, &QPushButton::clicked, this, [this]() {
        if (m_inspected_object_idx < 0) return;
        emit componentAdded(m_inspected_object_idx, m_add_comp_combo->currentText());
    });
    connect(m_paste_comp_btn, &QPushButton::clicked, this, [this]() {
        if (m_inspected_object_idx < 0 || !s_has_component_clipboard) return;
        emit componentPasted(m_inspected_object_idx, s_component_clipboard);
    });

    m_components_layout->addWidget(comp_bar);

    m_components_group = new QWidget(m_container);
    auto* comps_grp_lay = new QVBoxLayout(m_components_group);
    comps_grp_lay->setContentsMargins(0, 0, 0, 0);
    comps_grp_lay->setSpacing(0);
    comps_grp_lay->addWidget(create_group_header("Components", m_components_container));
    comps_grp_lay->addWidget(m_components_container);
    m_container_layout->addWidget(m_components_group);

    m_container_layout->addStretch();
}

QWidget* InspectorPanel::create_prop_row(const QString& key, QWidget* val_widget, const QString& tooltip) {
    auto* row = new QWidget(m_container);
    row->setObjectName("propRow");
    row->setFixedHeight(22);
    row->setStyleSheet(
        "QWidget#propRow { padding: 1px 6px; }"
        "QWidget#propRow:hover { background: #2a3040; border-radius: 2px; }"
    );
    if (!tooltip.isEmpty()) row->setToolTip(tooltip);

    auto* lay = new QHBoxLayout(row);
    lay->setContentsMargins(6, 1, 6, 1);
    lay->setSpacing(6);

    auto* lbl = new QLabel(key, row);
    lbl->setStyleSheet("color: #a0a6b2; font-size: 11px; font-weight: 500;");
    lbl->setFixedWidth(115);
    lbl->setTextInteractionFlags(Qt::NoTextInteraction);
    lay->addWidget(lbl);

    if (val_widget) {
        val_widget->setParent(row);
        val_widget->installEventFilter(get_wheel_filter());
        for (auto* sb : val_widget->findChildren<QAbstractSpinBox*>()) {
            sb->installEventFilter(get_wheel_filter());
            sb->setFocusPolicy(Qt::StrongFocus);
        }
        for (auto* cb : val_widget->findChildren<QComboBox*>()) {
            cb->installEventFilter(get_wheel_filter());
            cb->setFocusPolicy(Qt::StrongFocus);
        }
        lay->addWidget(val_widget, 1);
    }
    return row;
}

QWidget* InspectorPanel::create_group_header(const QString& title, QWidget* target_container) {
    auto* header_btn = new QPushButton(QString("▼ %1").arg(title), m_container);
    header_btn->setFixedHeight(22);
    header_btn->setCheckable(true);
    header_btn->setChecked(true);
    header_btn->setStyleSheet(
        "QPushButton { text-align: left; padding: 2px 6px; background: #262a33; border: 1px solid #3a404d; border-radius: 2px; color: #4d9de0; font-weight: 600; font-size: 11px; }"
        "QPushButton:hover { background: #2f343f; color: #ffffff; }"
    );

    connect(header_btn, &QPushButton::toggled, this, [header_btn, title, target_container](bool checked) {
        header_btn->setText(QString("%1 %2").arg(checked ? "▼" : "▶", title));
        if (target_container) target_container->setVisible(checked);
    });
    return header_btn;
}

void InspectorPanel::inspect_file(const QString& path) {
    m_inspected_object_idx = -1;
    m_inspected_component_idx = -1;
    m_back_btn->hide();
    m_component_focus_widget->hide();
    m_title_label->setText("FILE PROPERTIES");

    m_stats_group->hide();
    m_identity_group->hide();
    m_transform_group->hide();
    m_refs_group->hide();
    m_components_group->hide();
    m_ground_mesh_group->hide();
    m_bounds_group->hide();
}

void InspectorPanel::inspect_model_info(const QString& name, int meshCount, int vertCount) {
    m_inspected_object_idx = -1;
    m_inspected_component_idx = -1;
    m_back_btn->hide();
    m_component_focus_widget->hide();
    m_title_label->setText(QString("MODEL: %1").arg(name));

    m_mesh_count_label->setText(QString::number(meshCount));
    m_vert_count_label->setText(QString::number(vertCount));
    m_stats_group->show();

    m_identity_group->hide();
    m_transform_group->hide();
    m_refs_group->hide();
    m_components_group->hide();
    m_ground_mesh_group->hide();
    m_bounds_group->hide();
}

void InspectorPanel::inspect_scene(const av::SceneData& scene) {
    m_last_scene = scene;
    m_has_cached_scene = true;
    m_inspected_object_idx = -1;
    m_inspected_component_idx = -1;
    m_back_btn->hide();
    m_component_focus_widget->hide();
    m_title_label->setText("SCENE PROPERTIES");

    m_stats_group->hide();
    m_identity_group->hide();
    m_transform_group->hide();
    m_refs_group->hide();
    m_components_group->hide();
    m_ground_mesh_group->hide();

    av::CameraBounds cb;
    if (av::scene_get_camera_bounds(scene, cb)) {
        update_camera_bounds(cb);
        m_bounds_group->show();
    } else {
        m_bounds_group->hide();
    }
}

void InspectorPanel::inspect_scene_object(const av::SceneData& scene, int object_index) {
    m_last_scene = scene;
    m_has_cached_scene = true;
    m_inspected_object_idx = object_index;
    m_inspected_component_idx = -1;
    m_back_btn->hide();
    m_component_focus_widget->hide();

    if (object_index < 0 || object_index >= static_cast<int>(scene.objects.size())) {
        clear_inspection();
        return;
    }

    const auto& obj = scene.objects[object_index];
    QString disp_name = QString::fromStdString(obj.name.empty() ? obj.template_name : obj.name);
    if (disp_name.isEmpty()) disp_name = QString("Object #%1").arg(object_index);
    m_title_label->setText(QString("PROPERTIES — %1").arg(disp_name));

    m_block_signals = true;
    m_template_edit->setText(QString::fromStdString(obj.template_name));
    bool is_reg = obj.template_name.empty() || obj.template_name == "SceneObject" ||
                  obj.template_name == "water_with_splash" ||
                  av::scene_has_template(scene, obj.template_name);
    if (!is_reg) {
        if (m_template_unregistered_label) m_template_unregistered_label->show();
        m_template_edit->setStyleSheet(
            "QLineEdit { background: #1f1a14; color: #f59e0b; border: 1px solid #f59e0b; border-radius: 2px; padding: 1px 5px; font-family: monospace; font-size: 11px; font-weight: bold; }"
            "QLineEdit:focus { border-color: #fbbf24; }"
        );
        m_template_edit->setToolTip("Warning: Template is unregistered in this scene and loaded .scl libraries");
    } else {
        if (m_template_unregistered_label) m_template_unregistered_label->hide();
        m_template_edit->setStyleSheet(
            "QLineEdit { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; font-family: monospace; font-size: 11px; }"
            "QLineEdit:focus { border-color: #4d9de0; }"
        );
        m_template_edit->setToolTip("");
    }
    if (m_unlink_template_btn) {
        m_unlink_template_btn->setVisible(!obj.template_name.empty());
    }
    m_name_edit->setText(QString::fromStdString(obj.name));
    m_hidden_check->setChecked(!obj.hidden);

    m_pos_x->setValue(obj.pos_x);
    m_pos_y->setValue(obj.pos_y);
    m_pos_z->setValue(obj.pos_z);
    m_rot_x->setValue(obj.rot_x * kRadToDeg);
    m_rot_z->setValue(obj.rot_z * kRadToDeg);
    m_rot_y->setValue(obj.rot_y * kRadToDeg);
    m_scale_x->setValue(obj.scale_x);
    m_scale_y->setValue(obj.scale_y);
    m_scale_z->setValue(obj.scale_z);

    m_mesh_name_label->setText(QString::fromStdString(obj.mesh_name.empty() ? "(none)" : obj.mesh_name));
    m_texture_name_label->setText(QString::fromStdString(obj.texture_name.empty() ? "(none)" : obj.texture_name));
    m_bg_name_label->setText(QString::fromStdString(obj.background_name.empty() ? "(none)" : obj.background_name));
    m_block_signals = false;

    m_stats_group->hide();
    m_identity_group->show();
    m_transform_group->show();
    m_refs_group->show();
    m_components_group->hide();

    rebuild_ground_meshes_ui(obj);

    av::CameraBounds cb;
    if (av::scene_get_camera_bounds(scene, cb)) {
        update_camera_bounds(cb);
        m_bounds_group->show();
    } else {
        m_bounds_group->hide();
    }
}

void InspectorPanel::inspect_component(const av::SceneData& scene, int object_index, int component_index) {
    m_last_scene = scene;
    m_has_cached_scene = true;
    m_inspected_object_idx = object_index;
    m_inspected_component_idx = component_index;

    if (object_index < 0 || object_index >= static_cast<int>(scene.objects.size())) {
        clear_inspection();
        return;
    }
    const auto& obj = scene.objects[object_index];
    bool is_inherited = false;
    const av::SceneComponent* comp_ptr = nullptr;
    if (component_index >= 0 && component_index < static_cast<int>(obj.components.size())) {
        comp_ptr = &obj.components[component_index];
    } else if (component_index >= 0 && component_index < static_cast<int>(obj.resolved_components.size())) {
        comp_ptr = &obj.resolved_components[component_index];
        is_inherited = true;
    }

    if (!comp_ptr) {
        inspect_scene_object(scene, object_index);
        return;
    }

    const auto& comp = *comp_ptr;
    m_back_btn->show();
    m_title_label->setText(QString("COMPONENT: %1 [ID: %2]%3")
        .arg(QString::fromStdString(comp.type_name))
        .arg(comp.type_id)
        .arg(is_inherited ? " (inherited)" : ""));

    // Hide standard multi-group view and show focused component container
    m_stats_group->hide();
    m_identity_group->hide();
    m_transform_group->hide();
    m_refs_group->hide();
    m_ground_mesh_group->hide();
    m_bounds_group->hide();
    m_components_group->hide();

    // Safely clear previous widgets using deleteLater()
    while (m_component_focus_layout->count() > 0) {
        auto* item = m_component_focus_layout->takeAt(0);
        if (item->widget()) {
            item->widget()->hide();
            item->widget()->deleteLater();
        }
        delete item;
    }

    // Component Header banner
    auto* banner = new QWidget(m_component_focus_widget);
    banner->setStyleSheet("background: #262a33; border: 1px solid #3a404d; border-radius: 2px; padding: 4px;");
    auto* ban_lay = new QHBoxLayout(banner);
    ban_lay->setContentsMargins(6, 4, 6, 4);
    auto* ban_lbl = new QLabel(QString("⬡ %1%2").arg(QString::fromStdString(comp.type_name)).arg(is_inherited ? " (from template)" : ""), banner);
    ban_lbl->setStyleSheet(is_inherited ? "font-weight: 600; color: #8a909c; font-size: 12px;" : "font-weight: 600; color: #4d9de0; font-size: 12px;");
    ban_lay->addWidget(ban_lbl);
    ban_lay->addStretch();

    auto* copy_btn = new QPushButton("Copy", banner);
    copy_btn->setFixedHeight(20);
    copy_btn->setStyleSheet("QPushButton { background: #2f343f; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; font-size: 10px; padding: 1px 6px; }");
    connect(copy_btn, &QPushButton::clicked, this, [comp]() {
        s_component_clipboard = comp;
        s_has_component_clipboard = true;
    });
    ban_lay->addWidget(copy_btn);

    if (is_inherited) {
        auto* unlink_btn = new QPushButton("Unlink Template to Edit", banner);
        unlink_btn->setFixedHeight(20);
        unlink_btn->setStyleSheet("QPushButton { background: #2f343f; color: #4d9de0; border: 1px solid #3a404d; border-radius: 2px; font-size: 10px; font-weight: 600; padding: 1px 6px; } QPushButton:hover { background: #3a404d; color: #ffffff; border-color: #4d9de0; }");
        unlink_btn->setToolTip("Unlink template to make this component and all others editable");
        connect(unlink_btn, &QPushButton::clicked, this, [this, object_index]() {
            emit unlinkTemplateRequested(object_index);
        });
        ban_lay->addWidget(unlink_btn);
    } else {
        auto* del_btn = new QPushButton("✕ Remove", banner);
        del_btn->setFixedHeight(20);
        del_btn->setStyleSheet("QPushButton { background: #2f343f; color: #e05d5d; border: 1px solid #3a404d; border-radius: 2px; font-size: 10px; padding: 1px 6px; }");
        connect(del_btn, &QPushButton::clicked, this, [this, object_index, component_index]() {
            emit componentRemoved(object_index, component_index);
        });
        ban_lay->addWidget(del_btn);
    }
    m_component_focus_layout->addWidget(banner);

    // Render Fields in 1:1 .prop-row table
    const auto fields = av::scene_component_fields(comp);
    if (fields.empty()) {
        auto* empty_lbl = new QLabel("No editable fields in schema.", m_component_focus_widget);
        empty_lbl->setStyleSheet("color: #8a909c; font-style: italic; padding: 8px;");
        m_component_focus_layout->addWidget(empty_lbl);
    } else {
        for (const auto& f : fields) {
            auto* ed = make_field_editor(this, m_component_focus_widget, object_index, component_index, f);
            if (is_inherited) {
                ed->setEnabled(false);
                ed->setToolTip("Inherited from template — click 'Unlink Template to Edit' above to modify");
            }
            m_component_focus_layout->addWidget(create_prop_row(QString::fromStdString(f.name), ed, QString("field %1").arg(f.field_number)));
        }
    }

    m_component_focus_widget->show();
}

void InspectorPanel::update_transform(float px, float py, float pz,
                                      float rx, float rz, float ry,
                                      float sx, float sy, float sz) {
    m_block_signals = true;
    m_pos_x->setValue(px);
    m_pos_y->setValue(py);
    m_pos_z->setValue(pz);
    m_rot_x->setValue(rx * kRadToDeg);
    m_rot_z->setValue(rz * kRadToDeg);
    m_rot_y->setValue(ry * kRadToDeg);
    m_scale_x->setValue(sx);
    m_scale_y->setValue(sy);
    m_scale_z->setValue(sz);
    m_block_signals = false;
}

void InspectorPanel::update_camera_bounds(const av::CameraBounds& cb) {
    m_block_signals = true;
    m_bounds_x->setValue(cb.x);
    m_bounds_y->setValue(cb.y);
    m_bounds_w->setValue(cb.width);
    m_bounds_h->setValue(cb.height);
    if (m_bounds_max_x_label) {
        m_bounds_max_x_label->setText(QString::number(cb.x + cb.width, 'f', 1));
    }
    if (m_bounds_max_y_label) {
        m_bounds_max_y_label->setText(QString::number(cb.y + cb.height, 'f', 1));
    }
    m_block_signals = false;
}

void InspectorPanel::clear_inspection() {
    m_inspected_object_idx = -1;
    m_inspected_component_idx = -1;
    m_back_btn->hide();
    m_component_focus_widget->hide();
    m_title_label->setText("PROPERTIES — No Selection");

    m_stats_group->hide();
    m_identity_group->hide();
    m_transform_group->hide();
    m_refs_group->hide();
    m_components_group->hide();
    m_ground_mesh_group->hide();
    m_bounds_group->hide();
}

void InspectorPanel::set_object_hidden(bool hidden) {
    m_block_signals = true;
    if (m_hidden_check) {
        m_hidden_check->setChecked(!hidden);
    }
    m_block_signals = false;
}

void InspectorPanel::on_transform_spinbox_changed() {
    if (m_block_signals || m_inspected_object_idx < 0) return;

    if (m_uniform_scale->isChecked()) {
        auto* sb = qobject_cast<QDoubleSpinBox*>(sender());
        if (sb == m_scale_x || sb == m_scale_y || sb == m_scale_z) {
            double v = sb->value();
            m_block_signals = true;
            m_scale_x->setValue(v);
            m_scale_y->setValue(v);
            m_scale_z->setValue(v);
            m_block_signals = false;
        }
    }

    emit objectTransformChanged(m_inspected_object_idx,
                                static_cast<float>(m_pos_x->value()),
                                static_cast<float>(m_pos_y->value()),
                                static_cast<float>(m_pos_z->value()),
                                static_cast<float>(m_rot_x->value() * kDegToRad),
                                static_cast<float>(m_rot_z->value() * kDegToRad),
                                static_cast<float>(m_rot_y->value() * kDegToRad),
                                static_cast<float>(m_scale_x->value()),
                                static_cast<float>(m_scale_y->value()),
                                static_cast<float>(m_scale_z->value()));
}

void InspectorPanel::on_bounds_spinbox_changed() {
    if (m_block_signals) return;
    av::CameraBounds cb;
    cb.x = static_cast<float>(m_bounds_x->value());
    cb.y = static_cast<float>(m_bounds_y->value());
    cb.width = static_cast<float>(m_bounds_w->value());
    cb.height = static_cast<float>(m_bounds_h->value());
    cb.enabled = true;
    if (m_bounds_max_x_label) {
        m_bounds_max_x_label->setText(QString::number(cb.x + cb.width, 'f', 1));
    }
    if (m_bounds_max_y_label) {
        m_bounds_max_y_label->setText(QString::number(cb.y + cb.height, 'f', 1));
    }
    emit cameraBoundsChanged(cb);
}

void InspectorPanel::on_identity_changed() {
    if (m_block_signals || m_inspected_object_idx < 0) return;
    const QString tmpl_name = m_template_edit->text().trimmed();
    if (!tmpl_name.isEmpty() && m_has_cached_scene) {
        if (!av::scene_has_template(m_last_scene, tmpl_name.toStdString())) {
            // Unregistered template entered! Search available .scl files in asset roots
            std::string scl_stem = av::scene_find_template_scl(m_asset_roots, tmpl_name.toStdString());
            if (!scl_stem.empty()) {
                auto reply = QMessageBox::question(
                    this,
                    tr("Import Template Library?"),
                    tr("Template '%1' is not currently imported into this scene, but was found in '%2.scl'.\n\nWould you like to import '%2.scl' into this scene?")
                        .arg(tmpl_name, QString::fromStdString(scl_stem)),
                    QMessageBox::Yes | QMessageBox::No
                );
                if (reply == QMessageBox::Yes) {
                    emit sceneImportLibraryRequested(QString::fromStdString(scl_stem));
                }
            } else {
                QMessageBox::warning(
                    this,
                    tr("Unregistered Template"),
                    tr("Template '%1' is not registered in this scene or any available .scl library file.\n\nIt will be marked as (unregistered).")
                        .arg(tmpl_name)
                );
            }
        }
    }
    emit objectIdentityChanged(m_inspected_object_idx, m_name_edit->text(), tmpl_name);
}

void InspectorPanel::on_hidden_toggled(bool checked) {
    if (m_block_signals || m_inspected_object_idx < 0) return;
    emit objectHiddenChanged(m_inspected_object_idx, !checked); // checked = visible in viewport
}

void InspectorPanel::filter_properties(const QString& text) {
    QString q = text.trimmed().toLower();
    auto filter_container = [&q](QWidget* container) {
        if (!container) return;
        const auto rows = container->findChildren<QWidget*>("propRow");
        for (auto* r : rows) {
            if (q.isEmpty()) {
                r->show();
            } else {
                auto* lbl = r->findChild<QLabel*>();
                bool match = lbl && lbl->text().toLower().contains(q);
                r->setVisible(match);
            }
        }
    };

    filter_container(m_identity_container);
    filter_container(m_transform_container);
    filter_container(m_refs_container);
    filter_container(m_components_container);
    filter_container(m_component_focus_widget);
}

QWidget* InspectorPanel::make_component_widget(const av::SceneComponent& c, int component_index) {
    auto* comp_box = new QWidget(m_components_container);
    comp_box->setStyleSheet("background: #22252c; border: 1px solid #3a404d; border-radius: 2px;");

    auto* box_lay = new QVBoxLayout(comp_box);
    box_lay->setContentsMargins(4, 4, 4, 4);
    box_lay->setSpacing(2);

    // Component Header
    auto* ch = new QWidget(comp_box);
    auto* ch_lay = new QHBoxLayout(ch);
    ch_lay->setContentsMargins(2, 2, 2, 2);
    ch_lay->setSpacing(4);

    auto* title_lbl = new QLabel(QString("⬡ %1 [ID: %2]").arg(QString::fromStdString(c.type_name)).arg(c.type_id), ch);
    title_lbl->setStyleSheet("font-weight: 600; color: #4d9de0; font-size: 11px;");
    ch_lay->addWidget(title_lbl);
    ch_lay->addStretch();

    auto* copy_btn = new QPushButton("Copy", ch);
    copy_btn->setFixedHeight(18);
    copy_btn->setStyleSheet("QPushButton { background: #2f343f; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; font-size: 10px; padding: 0 4px; }");
    connect(copy_btn, &QPushButton::clicked, this, [c]() {
        s_component_clipboard = c;
        s_has_component_clipboard = true;
    });
    ch_lay->addWidget(copy_btn);

    auto* unlink_btn = new QPushButton("Unlink", ch);
    unlink_btn->setFixedHeight(18);
    unlink_btn->setStyleSheet("QPushButton { background: #2f343f; color: #4d9de0; border: 1px solid #3a404d; border-radius: 2px; font-size: 10px; font-weight: 600; padding: 0 4px; } QPushButton:hover { background: #3a404d; color: #ffffff; border-color: #4d9de0; }");
    unlink_btn->setToolTip("Unlink component: materialize this component onto this object");
    connect(unlink_btn, &QPushButton::clicked, this, [this, component_index]() {
        emit unlinkComponentRequested(m_inspected_object_idx, component_index);
    });
    ch_lay->addWidget(unlink_btn);

    auto* del_btn = new QPushButton("✕", ch);
    del_btn->setFixedWidth(18);
    del_btn->setFixedHeight(18);
    del_btn->setStyleSheet("QPushButton { background: #2f343f; color: #e05d5d; border: 1px solid #3a404d; border-radius: 2px; font-size: 10px; }");
    connect(del_btn, &QPushButton::clicked, this, [this, component_index]() {
        emit componentRemoved(m_inspected_object_idx, component_index);
    });
    ch_lay->addWidget(del_btn);
    box_lay->addWidget(ch);

    // Component Fields
    const auto fields = av::scene_component_fields(c);
    for (const auto& f : fields) {
        auto* ed = make_field_editor(this, comp_box, m_inspected_object_idx, component_index, f);
        box_lay->addWidget(create_prop_row(QString::fromStdString(f.name), ed, QString("field %1").arg(f.field_number)));
    }
    return comp_box;
}

void InspectorPanel::rebuild_components_ui(const av::SceneObject& obj) {
    // CRASH IMMUNITY: Hide and deleteLater() on widgets so active event handlers finish safely
    while (m_components_layout->count() > 1) {
        auto* item = m_components_layout->takeAt(1);
        if (item->widget()) {
            item->widget()->hide();
            item->widget()->deleteLater();
        }
        delete item;
    }

    m_paste_comp_btn->setEnabled(s_has_component_clipboard);

    for (size_t ci = 0; ci < obj.components.size(); ++ci) {
        m_components_layout->addWidget(make_component_widget(obj.components[ci], static_cast<int>(ci)));
    }
    m_components_group->show();
}

void InspectorPanel::append_component(const av::SceneComponent& comp) {
    if (m_inspected_object_idx < 0) return;
    int component_index = m_components_layout->count() > 1 ? m_components_layout->count() - 1 : 0;
    m_components_layout->addWidget(make_component_widget(comp, component_index));
    m_paste_comp_btn->setEnabled(s_has_component_clipboard);
}

void InspectorPanel::rebuild_ground_meshes_ui(const av::SceneObject& obj) {
    while (m_ground_mesh_layout->count() > 0) {
        auto* item = m_ground_mesh_layout->takeAt(0);
        if (item->widget()) {
            item->widget()->hide();
            item->widget()->deleteLater();
        }
        delete item;
    }

    if (obj.ground_meshes.empty()) {
        m_ground_mesh_group->hide();
        return;
    }

    int total_v = 0, total_t = 0;
    for (const auto& gm : obj.ground_meshes) {
        total_v += static_cast<int>(gm.positions.size());
        total_t += static_cast<int>(gm.indices.size() / 3);
    }

    auto* v_lbl = new QLabel(QString("%1 vertices, %2 triangles").arg(total_v).arg(total_t), m_ground_mesh_container);
    v_lbl->setStyleSheet("color: #d7dae0; font-family: monospace; font-size: 11px;");
    m_ground_mesh_layout->addWidget(create_prop_row("Geometry", v_lbl));

    int top_idx = -1, side_idx = -1;
    av::scene_get_ground_mesh_texture_indices(obj, &top_idx, &side_idx);
    std::string top_tex = (top_idx >= 0 && top_idx < static_cast<int>(obj.ground_mesh_textures.size()))
                              ? obj.ground_mesh_textures[top_idx] : "";
    std::string side_tex = (side_idx >= 0 && side_idx < static_cast<int>(obj.ground_mesh_textures.size()))
                               ? obj.ground_mesh_textures[side_idx] : "";

    auto make_tex_row = [this](const QString& label, const std::string& current_name, bool is_top) {
        auto* row_w = new QWidget(m_ground_mesh_container);
        auto* hl = new QHBoxLayout(row_w);
        hl->setContentsMargins(0, 0, 0, 0);
        hl->setSpacing(4);

        auto* le = new QLineEdit(QString::fromStdString(current_name), row_w);
        le->setFixedHeight(20);
        le->setStyleSheet(
            "QLineEdit { background: #16181d; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; padding: 1px 5px; font-family: monospace; font-size: 11px; }"
            "QLineEdit:focus { border-color: #4d9de0; }"
        );
        auto* br_btn = new QPushButton("…", row_w);
        br_btn->setFixedSize(20, 20);
        br_btn->setStyleSheet("QPushButton { background: #2f343f; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; font-size: 10px; }");
        br_btn->setToolTip("Browse texture file");

        const int target_obj = m_inspected_object_idx;
        connect(le, &QLineEdit::editingFinished, this, [this, target_obj, is_top, le]() {
            if (target_obj >= 0 && !le->text().trimmed().isEmpty()) {
                emit groundMeshRenameTextureRequested(target_obj, is_top, le->text().trimmed());
            }
        });
        connect(br_btn, &QPushButton::clicked, this, [this, target_obj, is_top, le]() {
            QString path = QFileDialog::getOpenFileName(this, "Select Texture", QString(), "Texture Files (*.png *.tex *.pvr)");
            if (!path.isEmpty()) {
                QString base = QFileInfo(path).baseName();
                if (base.endsWith(".tex", Qt::CaseInsensitive)) base.chop(4);
                le->setText(base);
                if (target_obj >= 0) emit groundMeshRenameTextureRequested(target_obj, is_top, base);
            }
        });
        hl->addWidget(le);
        hl->addWidget(br_btn);
        return create_prop_row(label, row_w);
    };

    m_ground_mesh_layout->addWidget(make_tex_row("Top Texture", top_tex, true));
    m_ground_mesh_layout->addWidget(make_tex_row("Side Texture", side_tex, false));

    auto* regen_btn = new QPushButton("Regen Normals", m_ground_mesh_container);
    regen_btn->setFixedHeight(20);
    regen_btn->setStyleSheet("QPushButton { background: #2f343f; color: #d7dae0; border: 1px solid #3a404d; border-radius: 2px; font-size: 11px; }");
    connect(regen_btn, &QPushButton::clicked, this, [this]() {
        if (m_inspected_object_idx >= 0) emit groundMeshRegenNormals(m_inspected_object_idx);
    });
    m_ground_mesh_layout->addWidget(create_prop_row("Normals", regen_btn));

    m_ground_mesh_group->show();
}

void InspectorPanel::show_template_picker() {
    if (m_inspected_object_idx < 0) return;
    QMenu menu(this);
    menu.setStyleSheet(
        "QMenu { background: #1e2128; border: 1px solid #3a404d; color: #d7dae0; font-size: 11px; padding: 4px; }"
        "QMenu::item { padding: 4px 16px; border-radius: 2px; }"
        "QMenu::item:selected { background: #31465e; color: #ffffff; }"
        "QMenu::separator { height: 1px; background: #2f343f; margin: 4px 0; }"
    );

    menu.addAction("(none)", this, [this]() {
        m_template_edit->setText("");
        on_identity_changed();
    });
    menu.addSeparator();

    std::set<std::string> template_names;
    if (m_has_cached_scene) {
        for (const auto& t : av::scene_list_templates(m_last_scene)) {
            if (!t.name.empty()) template_names.insert(t.name);
        }
    }
    template_names.insert("SceneObject");
    template_names.insert("water_with_splash");

    for (const auto& tname : template_names) {
        QString qname = QString::fromStdString(tname);
        menu.addAction(qname, this, [this, qname]() {
            m_template_edit->setText(qname);
            on_identity_changed();
        });
    }

    QWidget* sender_btn = qobject_cast<QWidget*>(sender());
    QPoint pt = sender_btn ? sender_btn->mapToGlobal(QPoint(0, sender_btn->height())) : QCursor::pos();
    menu.exec(pt);
}

} // namespace ruby::panels
