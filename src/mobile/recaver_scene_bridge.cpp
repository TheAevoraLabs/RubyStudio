#include "recaver_scene_bridge.h"

#ifndef BOOST_NO_AUTO_PTR
#define BOOST_NO_AUTO_PTR
#endif
#ifndef BOOST_NO_CXX98_FUNCTION_BASE
#define BOOST_NO_CXX98_FUNCTION_BASE
#endif

#include "caver/component/Component.h"
#include "caver/component/GroundMeshComponent.h"
#include "caver/component/GroundMeshGeneratorComponent.h"
#include "caver/component/GroundPolygonComponent.h"
#include "caver/component/TextureMappingComponent.h"
#include "caver/component/WaterMeshComponent.h"
#include "caver/core/Binding.h"
#include "caver/core/BindingValue.h"
#include "caver/core/BuildInfo.h"
#include "caver/core/FloatColor.h"
#include "caver/core/Rectangle.h"
#include "caver/core/Vector2.h"
#include "caver/core/Vector3.h"
#include "caver/editor/EditorSession.h"
#include "caver/editor/SceneObjectRoles.h"
#include "caver/editor/ViewportLighting.h"
#include "caver/proto/Scene.pb.h"
#include "caver/scene/SceneObject.h"
#include "caver/scripting/Program.h"

#ifdef CAVER_VULKAN
#pragma push_macro("slots")
#undef slots
#include "caver/render/vulkan/VulkanBackend.h"
#pragma pop_macro("slots")
#endif

#include <QColor>
#include <QStringList>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace ruby::android::recaver_bridge {

namespace {

QString rgbHex(std::uint32_t rgb) {
    return QStringLiteral("#%1").arg(rgb & 0xFFFFFFu, 6, 16, QLatin1Char('0'));
}

QString roleIconKey(Caver::Editor::SceneObjectRole role) {
    using Role = Caver::Editor::SceneObjectRole;
    switch (role) {
    case Role::Portal: return QStringLiteral("portal");
    case Role::Spawn: return QStringLiteral("spawn");
    case Role::PointLight: return QStringLiteral("point_light");
    case Role::LightRig: return QStringLiteral("light_rig");
    case Role::CameraRegion: return QStringLiteral("camera_region");
    case Role::TeleportRegion: return QStringLiteral("teleport_region");
    case Role::Trigger: return QStringLiteral("trigger");
    case Role::Collider: return QStringLiteral("collider");
    case Role::UtilityShape: return QStringLiteral("utility_shape");
    case Role::Effects: return QStringLiteral("effects");
    case Role::Audio: return QStringLiteral("audio");
    case Role::Program: return QStringLiteral("program");
    case Role::Trigger3D: return QStringLiteral("trigger_3d");
    case Role::TeleportDestination: return QStringLiteral("teleport_dest");
    case Role::Anchor: return QStringLiteral("anchor");
    }
    return QStringLiteral("anchor");
}

QString bindingTypeName(Caver::BindingValueType type) {
    switch (type) {
    case Caver::BindingValueTypeNone: return QStringLiteral("none");
    case Caver::BindingValueTypeString: return QStringLiteral("string");
    case Caver::BindingValueTypeInt: return QStringLiteral("int");
    case Caver::BindingValueTypeUInt: return QStringLiteral("uint");
    case Caver::BindingValueTypeBool: return QStringLiteral("bool");
    case Caver::BindingValueTypeFloat: return QStringLiteral("float");
    case Caver::BindingValueTypeProgram: return QStringLiteral("program");
    case Caver::BindingValueTypeFloatColor: return QStringLiteral("color");
    case Caver::BindingValueTypeVector2: return QStringLiteral("vec2");
    case Caver::BindingValueTypeVector3: return QStringLiteral("vec3");
    case Caver::BindingValueTypeRectangle: return QStringLiteral("rect");
    }
    return QStringLiteral("unknown");
}

QVariant decodeBindingValue(const Caver::BindingValue& value) {
    if (!value.m_value && value.m_type != Caver::BindingValueTypeNone)
        return QVariant();

    switch (value.m_type) {
    case Caver::BindingValueTypeNone:
        return QVariant();
    case Caver::BindingValueTypeString:
        return QString::fromStdString(value.StringValue());
    case Caver::BindingValueTypeInt:
        return *static_cast<const int*>(value.m_value.get());
    case Caver::BindingValueTypeUInt:
        return *static_cast<const unsigned int*>(value.m_value.get());
    case Caver::BindingValueTypeBool:
        return *static_cast<const bool*>(value.m_value.get());
    case Caver::BindingValueTypeFloat:
        return double(*static_cast<const float*>(value.m_value.get()));
    case Caver::BindingValueTypeProgram: {
        const Caver::Program prog = value.ProgramValue();
        return QString::fromStdString(prog.string());
    }
    case Caver::BindingValueTypeFloatColor: {
        const Caver::FloatColor c = value.FloatColorValue();
        return QVariantMap{
            {QStringLiteral("r"), double(c.r)},
            {QStringLiteral("g"), double(c.g)},
            {QStringLiteral("b"), double(c.b)},
            {QStringLiteral("a"), double(c.a)},
            {QStringLiteral("hex"), QColor::fromRgbF(
                std::clamp(double(c.r), 0.0, 1.0),
                std::clamp(double(c.g), 0.0, 1.0),
                std::clamp(double(c.b), 0.0, 1.0),
                std::clamp(double(c.a), 0.0, 1.0)).name(QColor::HexArgb)}
        };
    }
    case Caver::BindingValueTypeVector2: {
        const Caver::Vector2 v = value.Vector2Value();
        return QVariantMap{
            {QStringLiteral("x"), double(v.x)},
            {QStringLiteral("y"), double(v.y)}
        };
    }
    case Caver::BindingValueTypeVector3: {
        const Caver::Vector3 v = value.Vector3Value();
        return QVariantMap{
            {QStringLiteral("x"), double(v.x)},
            {QStringLiteral("y"), double(v.y)},
            {QStringLiteral("z"), double(v.z)}
        };
    }
    case Caver::BindingValueTypeRectangle: {
        const Caver::Rectangle r = value.RectangleValue();
        return QVariantMap{
            {QStringLiteral("x"), double(r.x)},
            {QStringLiteral("y"), double(r.y)},
            {QStringLiteral("w"), double(r.width)},
            {QStringLiteral("h"), double(r.height)}
        };
    }
    }
    return QVariant();
}

bool encodeBindingValue(Caver::BindingValueType type, const QVariant& input,
                        Caver::BindingValue& out, QString* error) {
    switch (type) {
    case Caver::BindingValueTypeString:
        out = Caver::BindingValue::ValueWithString(input.toString().toStdString());
        return true;
    case Caver::BindingValueTypeInt: {
        bool ok = false;
        const int v = input.toInt(&ok);
        if (!ok) {
            if (error) *error = QStringLiteral("Expected integer value.");
            return false;
        }
        out = Caver::BindingValue::ValueWithInt(v);
        return true;
    }
    case Caver::BindingValueTypeUInt: {
        bool ok = false;
        const unsigned int v = input.toUInt(&ok);
        if (!ok) {
            if (error) *error = QStringLiteral("Expected unsigned integer value.");
            return false;
        }
        out = Caver::BindingValue::ValueWithUInt(static_cast<int>(v));
        return true;
    }
    case Caver::BindingValueTypeBool:
        out = Caver::BindingValue::ValueWithBool(input.toBool());
        return true;
    case Caver::BindingValueTypeFloat: {
        bool ok = false;
        const float v = input.toFloat(&ok);
        if (!ok) {
            if (error) *error = QStringLiteral("Expected numeric value.");
            return false;
        }
        out = Caver::BindingValue::ValueWithFloat(v);
        return true;
    }
    case Caver::BindingValueTypeProgram: {
        Caver::Program prog;
        std::string parseError;
        prog.InitWithString(input.toString().toStdString(), &parseError);
        out = Caver::BindingValue::ValueWithProgram(prog);
        return true;
    }
    case Caver::BindingValueTypeFloatColor: {
        Caver::FloatColor c{};
        if (input.typeId() == QMetaType::QVariantMap) {
            const QVariantMap m = input.toMap();
            c.r = float(m.value(QStringLiteral("r"), 1.0).toDouble());
            c.g = float(m.value(QStringLiteral("g"), 1.0).toDouble());
            c.b = float(m.value(QStringLiteral("b"), 1.0).toDouble());
            c.a = float(m.value(QStringLiteral("a"), 1.0).toDouble());
        } else {
            const QColor qc(input.toString());
            if (!qc.isValid()) {
                if (error) *error = QStringLiteral("Invalid color value.");
                return false;
            }
            c.r = float(qc.redF());
            c.g = float(qc.greenF());
            c.b = float(qc.blueF());
            c.a = float(qc.alphaF());
        }
        out = Caver::BindingValue::ValueWithFloatColor(c);
        return true;
    }
    case Caver::BindingValueTypeVector2: {
        const QVariantMap m = input.toMap();
        Caver::Vector2 v{
            float(m.value(QStringLiteral("x"), 0.0).toDouble()),
            float(m.value(QStringLiteral("y"), 0.0).toDouble())
        };
        out = Caver::BindingValue::ValueWithVector2(v);
        return true;
    }
    case Caver::BindingValueTypeVector3: {
        const QVariantMap m = input.toMap();
        Caver::Vector3 v{
            float(m.value(QStringLiteral("x"), 0.0).toDouble()),
            float(m.value(QStringLiteral("y"), 0.0).toDouble()),
            float(m.value(QStringLiteral("z"), 0.0).toDouble())
        };
        out = Caver::BindingValue::ValueWithVector3(v);
        return true;
    }
    case Caver::BindingValueTypeRectangle: {
        const QVariantMap m = input.toMap();
        Caver::Rectangle r(
            float(m.value(QStringLiteral("x"), 0.0).toDouble()),
            float(m.value(QStringLiteral("y"), 0.0).toDouble()),
            float(m.value(QStringLiteral("w"), 0.0).toDouble()),
            float(m.value(QStringLiteral("h"), 0.0).toDouble()));
        out = Caver::BindingValue::ValueWithRectangle(r);
        return true;
    }
    case Caver::BindingValueTypeNone:
        break;
    }
    if (error) *error = QStringLiteral("Property type is not editable.");
    return false;
}

template <typename T>
T* findComponent(Caver::SceneObject* obj) {
    if (!obj) return nullptr;
    for (const auto& comp : obj->m_components) {
        if (!comp) continue;
        if (auto* cast = dynamic_cast<T*>(comp.get()))
            return cast;
    }
    return nullptr;
}

template <typename T>
const T* findComponent(const Caver::SceneObject* obj) {
    if (!obj) return nullptr;
    for (const auto& comp : obj->m_components) {
        if (!comp) continue;
        if (const auto* cast = dynamic_cast<const T*>(comp.get()))
            return cast;
    }
    return nullptr;
}

QVariantMap makeColorMap(const Caver::FloatColor& c) {
    return QVariantMap{
        {QStringLiteral("r"), double(c.r)},
        {QStringLiteral("g"), double(c.g)},
        {QStringLiteral("b"), double(c.b)},
        {QStringLiteral("a"), double(c.a)},
        {QStringLiteral("hex"), QColor::fromRgbF(
            std::clamp(double(c.r), 0.0, 1.0),
            std::clamp(double(c.g), 0.0, 1.0),
            std::clamp(double(c.b), 0.0, 1.0),
            std::clamp(double(c.a), 0.0, 1.0)).name(QColor::HexArgb)}
    };
}

} // namespace

int clampLightingMode(int mode) {
    if (mode < int(Caver::Editor::ViewportLighting::Vanilla) ||
        mode > int(Caver::Editor::ViewportLighting::Studio)) {
        return int(Caver::Editor::ViewportLighting::Studio);
    }
    return mode;
}

QString lightingModeName(int mode) {
    using Caver::Editor::ViewportLighting;
    switch (static_cast<ViewportLighting>(clampLightingMode(mode))) {
    case ViewportLighting::Vanilla: return QStringLiteral("Pro Vanilla");
    case ViewportLighting::FullBright: return QStringLiteral("Full Bright");
    case ViewportLighting::Studio: return QStringLiteral("Studio Lighting");
    }
    return QStringLiteral("Studio Lighting");
}

QVariantList lightingModeCatalog() {
    using Caver::Editor::ViewportLighting;
    return QVariantList{
        QVariantMap{
            {QStringLiteral("id"), int(ViewportLighting::Studio)},
            {QStringLiteral("label"), QStringLiteral("Studio Lighting")},
            {QStringLiteral("shortLabel"), QStringLiteral("Studio")},
            {QStringLiteral("description"), QStringLiteral("Balanced GX directional + hemisphere fill for scene editing.")}
        },
        QVariantMap{
            {QStringLiteral("id"), int(ViewportLighting::FullBright)},
            {QStringLiteral("label"), QStringLiteral("Full Bright")},
            {QStringLiteral("shortLabel"), QStringLiteral("Bright")},
            {QStringLiteral("description"), QStringLiteral("Unshadowed even lighting for inspecting geometry and textures.")}
        },
        QVariantMap{
            {QStringLiteral("id"), int(ViewportLighting::Vanilla)},
            {QStringLiteral("label"), QStringLiteral("Pro Vanilla")},
            {QStringLiteral("shortLabel"), QStringLiteral("Vanilla")},
            {QStringLiteral("description"), QStringLiteral("Matches the runtime game lighting and scene light rig.")}
        }
    };
}

QVariantList roleIconCatalog() {
    using Role = Caver::Editor::SceneObjectRole;
    static const Role kAllRoles[] = {
        Role::Portal, Role::Spawn, Role::PointLight, Role::LightRig,
        Role::CameraRegion, Role::TeleportRegion, Role::Trigger,
        Role::Collider, Role::UtilityShape, Role::Effects, Role::Audio,
        Role::Program, Role::Trigger3D, Role::TeleportDestination, Role::Anchor
    };

    QVariantList result;
    result.reserve(int(sizeof(kAllRoles) / sizeof(kAllRoles[0])));
    for (Role role : kAllRoles) {
        const auto info = Caver::Editor::SceneObjectRoleInfo(role);
        QVariantList lines;
        Caver::Editor::DrawSceneObjectRole(role, [&lines](float x1, float y1, float x2, float y2) {
            lines.append(QVariantMap{
                {QStringLiteral("x1"), double(x1)},
                {QStringLiteral("y1"), double(y1)},
                {QStringLiteral("x2"), double(x2)},
                {QStringLiteral("y2"), double(y2)}
            });
        });
        result.append(QVariantMap{
            {QStringLiteral("key"), roleIconKey(role)},
            {QStringLiteral("label"), QString::fromUtf8(info.label)},
            {QStringLiteral("color"), rgbHex(info.rgb)},
            {QStringLiteral("lines"), lines}
        });
    }
    return result;
}

QVariantMap classifySceneObject(const Caver::SceneObject* object) {
    using namespace Caver::Editor;
    SceneObjectRoleFacts facts;
    bool isGround = false;
    bool isWater = false;
    bool hasModel = false;
    bool isActor = false;
    QStringList componentNames;

    if (object) {
        for (const auto& comp : object->m_components) {
            if (!comp) continue;
            const std::string cname = comp->className();
            const QString qname = QString::fromStdString(cname);
            componentNames.append(qname);

            if (cname == "GroundMeshComponent" || cname == "GroundPolygonComponent" ||
                cname == "GroundMeshGeneratorComponent") {
                isGround = true;
            } else if (cname == "WaterMeshComponent") {
                isWater = true;
            } else if (cname == "ModelComponent" || cname == "SpriteComponent" ||
                       cname == "BackgroundComponent") {
                hasModel = true;
            } else if (cname == "MonsterEntityComponent" || cname == "EntityComponent" ||
                       cname == "CollectableItemComponent") {
                isActor = true;
            } else if (cname == "SpawnPointComponent") {
                facts.spawn = true;
            } else if (cname == "PortalComponent") {
                facts.portal = true;
            } else if (cname == "SoundEffectComponent") {
                facts.audio = true;
            } else if (cname == "FireEmitterComponent" || cname == "SimpleGlowComponent" ||
                       cname == "ParticleEmitterComponent") {
                facts.effects = true;
            } else if (cname == "ProgramComponent") {
                facts.program = true;
            } else if (cname == "Trigger3DComponent") {
                facts.trigger3D = true;
            } else if (cname == "LightComponent") {
                ++facts.lights;
                std::vector<Caver::Binding> bindings;
                comp->GetBindings(&bindings);
                for (const auto& b : bindings) {
                    if (b.m_name == "type") {
                        const auto v = comp->ValueForBindedProperty(b.m_property);
                        if (v.m_type == Caver::BindingValueTypeInt && v.m_value &&
                            *static_cast<const int*>(v.m_value.get()) == 1) {
                            facts.pointLight = true;
                        }
                    }
                }
            } else if (cname == "CollisionShapeComponent") {
                facts.collision = true;
            }
        }
    }

    const SceneObjectRole role = ResolveSceneObjectRole(facts);
    const SceneObjectRoleStyle style = SceneObjectRoleInfo(role);

    QString category = QStringLiteral("logic");
    QString iconKey = roleIconKey(role);
    QString colorHex = rgbHex(style.rgb);
    QString roleLabel = QString::fromUtf8(style.label);

    if (isGround) {
        category = QStringLiteral("terrain");
        iconKey = QStringLiteral("terrain");
        colorHex = QStringLiteral("#8CD3A4");
        roleLabel = QStringLiteral("Ground mesh");
    } else if (isWater) {
        category = QStringLiteral("terrain");
        iconKey = QStringLiteral("water");
        colorHex = QStringLiteral("#4FC3F7");
        roleLabel = QStringLiteral("Water");
    } else if (isActor) {
        category = QStringLiteral("actors");
        iconKey = QStringLiteral("actor");
        colorHex = QStringLiteral("#F0808D");
        roleLabel = QStringLiteral("Entity");
    } else if (facts.lights > 0) {
        category = QStringLiteral("lighting");
    } else if (role == SceneObjectRole::Portal || role == SceneObjectRole::Spawn ||
               role == SceneObjectRole::CameraRegion || role == SceneObjectRole::TeleportRegion ||
               role == SceneObjectRole::Trigger || role == SceneObjectRole::Trigger3D) {
        category = QStringLiteral("regions");
    } else if (role == SceneObjectRole::Effects || role == SceneObjectRole::Audio) {
        category = QStringLiteral("effects");
    } else if (hasModel) {
        category = QStringLiteral("props");
        iconKey = QStringLiteral("model");
        colorHex = QStringLiteral("#86B7FA");
        roleLabel = QStringLiteral("Model or scenery");
    }

    return QVariantMap{
        {QStringLiteral("category"), category},
        {QStringLiteral("role"), roleIconKey(role)},
        {QStringLiteral("roleLabel"), roleLabel},
        {QStringLiteral("roleColor"), colorHex},
        {QStringLiteral("iconKey"), iconKey},
        {QStringLiteral("isGround"), isGround},
        {QStringLiteral("isWater"), isWater},
        {QStringLiteral("hasModel"), hasModel},
        {QStringLiteral("components"), componentNames}
    };
}

QVariantMap classifyProtoObject(const Caver::Proto::SceneObject& object) {
    using namespace Caver::Proto;
    using namespace Caver::Editor;

    SceneObjectRoleFacts facts;
    bool isGround = false;
    bool isWater = false;
    bool hasModel = false;
    bool isActor = false;
    QStringList componentNames;

    for (int i = 0; i < object.component_size(); ++i) {
        const auto& component = object.component(i);
        if (!component.class_name().empty())
            componentNames.append(QString::fromStdString(component.class_name()));

        isGround |= component.HasExtension(GroundMeshComponent::extension) ||
                    component.HasExtension(GroundPolygonComponent::extension) ||
                    component.HasExtension(GroundMeshGeneratorComponent::extension);
        hasModel |= component.HasExtension(ModelComponent::extension) ||
                    component.HasExtension(SpriteComponent::extension) ||
                    component.HasExtension(BackgroundComponent::extension);
        isActor |= component.HasExtension(MonsterEntityComponent::extension) ||
                   component.HasExtension(EntityComponent::extension) ||
                   component.HasExtension(CollectableItemComponent::extension);
        isWater |= component.HasExtension(WaterMeshComponent::extension);

        facts.spawn |= component.HasExtension(SpawnPointComponent::extension);
        facts.portal |= component.HasExtension(PortalComponent::extension);
        facts.audio |= component.HasExtension(SoundEffectComponent::extension);
        facts.effects |= component.HasExtension(FireEmitterComponent::extension) ||
                         component.HasExtension(SimpleGlowComponent::extension) ||
                         component.HasExtension(ParticleEmitterComponent::extension);
        facts.program |= component.HasExtension(ProgramComponent::extension);
        facts.trigger3D |= component.HasExtension(Trigger3DComponent::extension);

        if (component.HasExtension(LightComponent::extension)) {
            ++facts.lights;
            facts.pointLight |= component.GetExtension(LightComponent::extension).type() ==
                                LightComponent::TYPE_POINT;
        }
        if (component.HasExtension(CollisionShapeComponent::extension)) {
            facts.collision = true;
            const auto& collider = component.GetExtension(CollisionShapeComponent::extension);
            for (const auto* program : {&collider.on_collide(), &collider.on_collision_end(),
                                        &collider.on_receive_damage()}) {
                ObserveSceneRoleCallback(program->string(), facts);
                facts.trigger |= !program->bytes().empty();
            }
        }
    }

    const SceneObjectRole role = ResolveSceneObjectRole(facts);
    const SceneObjectRoleStyle style = SceneObjectRoleInfo(role);

    QString category = QStringLiteral("logic");
    QString iconKey = roleIconKey(role);
    QString colorHex = rgbHex(style.rgb);
    QString roleLabel = QString::fromUtf8(style.label);

    if (isGround) {
        category = QStringLiteral("terrain");
        iconKey = QStringLiteral("terrain");
        colorHex = QStringLiteral("#8CD3A4");
        roleLabel = QStringLiteral("Ground mesh");
    } else if (isWater) {
        category = QStringLiteral("terrain");
        iconKey = QStringLiteral("water");
        colorHex = QStringLiteral("#4FC3F7");
        roleLabel = QStringLiteral("Water");
    } else if (isActor) {
        category = QStringLiteral("actors");
        iconKey = QStringLiteral("actor");
        colorHex = QStringLiteral("#F0808D");
        roleLabel = QStringLiteral("Entity");
    } else if (facts.lights > 0) {
        category = QStringLiteral("lighting");
    } else if (role == SceneObjectRole::Portal || role == SceneObjectRole::Spawn ||
               role == SceneObjectRole::CameraRegion || role == SceneObjectRole::TeleportRegion ||
               role == SceneObjectRole::Trigger || role == SceneObjectRole::Trigger3D) {
        category = QStringLiteral("regions");
    } else if (role == SceneObjectRole::Effects || role == SceneObjectRole::Audio) {
        category = QStringLiteral("effects");
    } else if (hasModel) {
        category = QStringLiteral("props");
        iconKey = QStringLiteral("model");
        colorHex = QStringLiteral("#86B7FA");
        roleLabel = QStringLiteral("Model or scenery");
    } else if (facts.collision) {
        category = QStringLiteral("regions");
    }

    return QVariantMap{
        {QStringLiteral("category"), category},
        {QStringLiteral("role"), roleIconKey(role)},
        {QStringLiteral("roleLabel"), roleLabel},
        {QStringLiteral("roleColor"), colorHex},
        {QStringLiteral("iconKey"), iconKey},
        {QStringLiteral("isGround"), isGround},
        {QStringLiteral("isWater"), isWater},
        {QStringLiteral("hasModel"), hasModel},
        {QStringLiteral("search"), componentNames.join(QLatin1Char(' '))}
    };
}

QVariantList inspectSceneNodes(const Caver::Editor::EditorSession& session) {
    QVariantList nodes;
    const std::size_t count = session.ObjectCount();
    nodes.reserve(int(count));

    for (std::size_t i = 0; i < count; ++i) {
        const auto handle = session.ObjectAt(i);
        const Caver::SceneObject* obj = session.FindObject(handle);
        if (!obj) continue;

        Caver::Editor::ObjectTransform tx;
        session.GetObjectTransform(handle, &tx);

        QVariantMap meta = classifySceneObject(obj);
        meta.insert(QStringLiteral("index"), int(i));
        meta.insert(QStringLiteral("name"), QString::fromStdString(obj->m_identifier));
        meta.insert(QStringLiteral("template"), QString::fromStdString(session.TemplateLibraryPath(handle)));
        meta.insert(QStringLiteral("hidden"), session.IsObjectHidden(handle));
        meta.insert(QStringLiteral("componentCount"), int(obj->m_components.size()));
        meta.insert(QStringLiteral("x"), double(tx.position.x));
        meta.insert(QStringLiteral("y"), double(tx.position.y));
        meta.insert(QStringLiteral("z"), double(tx.position.z));
        meta.insert(QStringLiteral("rotation"), double(tx.rotation));
        meta.insert(QStringLiteral("scale"), double(tx.scale));
        nodes.append(meta);
    }
    return nodes;
}

QVariantList inspectObjectComponents(const Caver::Editor::EditorSession& session, int objectIndex) {
    QVariantList result;
    if (objectIndex < 0 || std::size_t(objectIndex) >= session.ObjectCount())
        return result;

    const auto handle = session.ObjectAt(std::size_t(objectIndex));
    Caver::SceneObject* obj = session.FindObject(handle);
    if (!obj) return result;

    result.reserve(int(obj->m_components.size()));
    for (std::size_t c = 0; c < obj->m_components.size(); ++c) {
        Caver::Component* comp = obj->m_components[c].get();
        if (!comp) continue;

        std::vector<Caver::Binding> bindings;
        comp->GetBindings(&bindings);

        QVariantList props;
        props.reserve(int(bindings.size()));
        for (const auto& b : bindings) {
            const Caver::BindingValue bv = comp->ValueForBindedProperty(b.m_property);
            const QString desc = bv.m_stringValue
                ? QString::fromStdString(*bv.m_stringValue)
                : QString::fromStdString(bv.ConvertToString());
            props.append(QVariantMap{
                {QStringLiteral("propertyId"), b.m_property},
                {QStringLiteral("name"), QString::fromStdString(b.m_name)},
                {QStringLiteral("type"), int(b.m_valueType)},
                {QStringLiteral("typeName"), bindingTypeName(b.m_valueType)},
                {QStringLiteral("value"), decodeBindingValue(bv)},
                {QStringLiteral("description"), desc}
            });
        }

        result.append(QVariantMap{
            {QStringLiteral("index"), int(c)},
            {QStringLiteral("identifier"), comp->m_identifier},
            {QStringLiteral("className"), QString::fromStdString(comp->className())},
            {QStringLiteral("fromTemplate"), comp->m_fromTemplate},
            {QStringLiteral("properties"), props}
        });
    }
    return result;
}

bool setObjectComponentProperty(Caver::Editor::EditorSession& session,
                                int objectIndex,
                                int componentIndex,
                                int propertyId,
                                const QVariant& value,
                                QString* error) {
    if (objectIndex < 0 || std::size_t(objectIndex) >= session.ObjectCount()) {
        if (error) *error = QStringLiteral("Invalid object index.");
        return false;
    }
    const auto handle = session.ObjectAt(std::size_t(objectIndex));
    Caver::SceneObject* obj = session.FindObject(handle);
    if (!obj || componentIndex < 0 || std::size_t(componentIndex) >= obj->m_components.size()) {
        if (error) *error = QStringLiteral("Invalid component index.");
        return false;
    }
    Caver::Component* comp = obj->m_components[std::size_t(componentIndex)].get();
    if (!comp) {
        if (error) *error = QStringLiteral("Component is null.");
        return false;
    }

    std::vector<Caver::Binding> bindings;
    comp->GetBindings(&bindings);
    Caver::BindingValueType type = Caver::BindingValueTypeNone;
    bool found = false;
    for (const auto& b : bindings) {
        if (b.m_property == propertyId) {
            type = b.m_valueType;
            found = true;
            break;
        }
    }
    if (!found) {
        if (error) *error = QStringLiteral("Property id %1 not found on %2.")
                                .arg(propertyId)
                                .arg(QString::fromStdString(comp->className()));
        return false;
    }

    Caver::BindingValue encoded;
    if (!encodeBindingValue(type, value, encoded, error))
        return false;

    comp->SetValueForBindedProperty(propertyId, encoded);
    return true;
}

bool isGroundObject(const Caver::Editor::EditorSession& session, int objectIndex) {
    if (objectIndex < 0 || std::size_t(objectIndex) >= session.ObjectCount())
        return false;
    const Caver::SceneObject* obj = session.FindObject(session.ObjectAt(std::size_t(objectIndex)));
    return findComponent<Caver::GroundPolygonComponent>(obj) != nullptr ||
           findComponent<Caver::GroundMeshComponent>(obj) != nullptr;
}

QVariantList readGroundPolygonNodes(const Caver::Editor::EditorSession& session, int objectIndex) {
    QVariantList list;
    if (objectIndex < 0 || std::size_t(objectIndex) >= session.ObjectCount())
        return list;
    const Caver::SceneObject* obj = session.FindObject(session.ObjectAt(std::size_t(objectIndex)));
    const auto* poly = findComponent<Caver::GroundPolygonComponent>(obj);
    if (!poly) return list;

    const int n = std::min(poly->m_polygon.m_count, int(poly->m_polygon.m_vertices.size()));
    list.reserve(n);
    for (int i = 0; i < n; ++i) {
        const auto& v = poly->m_polygon.m_vertices[std::size_t(i)];
        list.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("x"), double(v.x)},
            {QStringLiteral("y"), double(v.y)}
        });
    }
    return list;
}

bool setGroundPolygonNode(Caver::Editor::EditorSession& session, int objectIndex,
                          int vertexIndex, float x, float y) {
    if (objectIndex < 0 || std::size_t(objectIndex) >= session.ObjectCount())
        return false;
    Caver::SceneObject* obj = session.FindObject(session.ObjectAt(std::size_t(objectIndex)));
    auto* poly = findComponent<Caver::GroundPolygonComponent>(obj);
    if (!poly) return false;
    const int n = std::min(poly->m_polygon.m_count, int(poly->m_polygon.m_vertices.size()));
    if (vertexIndex < 0 || vertexIndex >= n) return false;

    std::vector<Caver::Vector2> verts(poly->m_polygon.m_vertices.begin(),
                                      poly->m_polygon.m_vertices.begin() + n);
    verts[std::size_t(vertexIndex)] = Caver::Vector2{x, y};
    poly->SetPolygon(Caver::Polygon(n, verts.data(), poly->m_polygon.m_closed));
    poly->UpdateBounds();
    if (auto* gen = findComponent<Caver::GroundMeshGeneratorComponent>(obj))
        gen->GenerateMesh();
    return true;
}

bool insertGroundPolygonNode(Caver::Editor::EditorSession& session, int objectIndex,
                             int edgeIndex, float x, float y) {
    if (objectIndex < 0 || std::size_t(objectIndex) >= session.ObjectCount())
        return false;
    Caver::SceneObject* obj = session.FindObject(session.ObjectAt(std::size_t(objectIndex)));
    auto* poly = findComponent<Caver::GroundPolygonComponent>(obj);
    if (!poly) return false;
    const int n = std::min(poly->m_polygon.m_count, int(poly->m_polygon.m_vertices.size()));
    if (n < 2) return false;

    std::vector<Caver::Vector2> verts(poly->m_polygon.m_vertices.begin(),
                                      poly->m_polygon.m_vertices.begin() + n);
    const int insertPos = std::clamp(edgeIndex + 1, 0, n);
    verts.insert(verts.begin() + insertPos, Caver::Vector2{x, y});
    poly->SetPolygon(Caver::Polygon(int(verts.size()), verts.data(), poly->m_polygon.m_closed));
    poly->UpdateBounds();
    if (auto* gen = findComponent<Caver::GroundMeshGeneratorComponent>(obj))
        gen->GenerateMesh();
    return true;
}

bool removeGroundPolygonNode(Caver::Editor::EditorSession& session, int objectIndex,
                             int vertexIndex) {
    if (objectIndex < 0 || std::size_t(objectIndex) >= session.ObjectCount())
        return false;
    Caver::SceneObject* obj = session.FindObject(session.ObjectAt(std::size_t(objectIndex)));
    auto* poly = findComponent<Caver::GroundPolygonComponent>(obj);
    if (!poly) return false;
    const int n = std::min(poly->m_polygon.m_count, int(poly->m_polygon.m_vertices.size()));
    if (n <= 3 || vertexIndex < 0 || vertexIndex >= n) return false;

    std::vector<Caver::Vector2> verts(poly->m_polygon.m_vertices.begin(),
                                      poly->m_polygon.m_vertices.begin() + n);
    verts.erase(verts.begin() + vertexIndex);
    poly->SetPolygon(Caver::Polygon(int(verts.size()), verts.data(), poly->m_polygon.m_closed));
    poly->UpdateBounds();
    if (auto* gen = findComponent<Caver::GroundMeshGeneratorComponent>(obj))
        gen->GenerateMesh();
    return true;
}

QVariantMap readGroundTextures(const Caver::Editor::EditorSession& session, int objectIndex) {
    QVariantMap out;
    if (objectIndex < 0 || std::size_t(objectIndex) >= session.ObjectCount())
        return out;
    Caver::SceneObject* obj = session.FindObject(session.ObjectAt(std::size_t(objectIndex)));
    auto* gen = findComponent<Caver::GroundMeshGeneratorComponent>(obj);
    if (!gen) return out;

    if (auto* surf = gen->surfaceTextureMapping())
        out.insert(QStringLiteral("topTexture"), QString::fromStdString(surf->m_textureName));
    if (auto* front = gen->frontTextureMapping()) {
        out.insert(QStringLiteral("frontTexture"), QString::fromStdString(front->m_textureName));
        out.insert(QStringLiteral("scale"), double(front->m_scale));
    }
    return out;
}

bool applyGroundTextures(Caver::Editor::EditorSession& session, int objectIndex,
                         const QString& topTexture, const QString& frontTexture,
                         float textureScale) {
    if (objectIndex < 0 || std::size_t(objectIndex) >= session.ObjectCount())
        return false;
    Caver::SceneObject* obj = session.FindObject(session.ObjectAt(std::size_t(objectIndex)));
    auto* gen = findComponent<Caver::GroundMeshGeneratorComponent>(obj);
    if (!gen) return false;

    bool changed = false;
    if (auto* surf = gen->surfaceTextureMapping()) {
        if (!topTexture.isEmpty()) {
            surf->m_textureName = topTexture.toStdString();
            surf->Prepare();
            changed = true;
        }
        if (textureScale > 0.0f) {
            surf->m_scale = textureScale;
            changed = true;
        }
    }
    if (auto* front = gen->frontTextureMapping()) {
        if (!frontTexture.isEmpty()) {
            front->m_textureName = frontTexture.toStdString();
            front->Prepare();
            changed = true;
        }
        if (textureScale > 0.0f) {
            front->m_scale = textureScale;
            changed = true;
        }
    }
    if (changed)
        gen->GenerateMesh();
    return changed;
}

bool isWaterObject(const Caver::Editor::EditorSession& session, int objectIndex) {
    if (objectIndex < 0 || std::size_t(objectIndex) >= session.ObjectCount())
        return false;
    const Caver::SceneObject* obj = session.FindObject(session.ObjectAt(std::size_t(objectIndex)));
    return findComponent<Caver::WaterMeshComponent>(obj) != nullptr;
}

QVariantMap readWaterProperties(const Caver::Editor::EditorSession& session, int objectIndex) {
    QVariantMap out;
    if (objectIndex < 0 || std::size_t(objectIndex) >= session.ObjectCount())
        return out;
    Caver::SceneObject* obj = session.FindObject(session.ObjectAt(std::size_t(objectIndex)));
    auto* water = findComponent<Caver::WaterMeshComponent>(obj);
    if (!water) return out;

    const auto frontVal = water->ValueForBindedProperty(2);
    const auto surfVal = water->ValueForBindedProperty(3);
    if (frontVal.m_type == Caver::BindingValueTypeFloatColor && frontVal.m_value)
        out.insert(QStringLiteral("frontColor"), makeColorMap(frontVal.FloatColorValue()));
    if (surfVal.m_type == Caver::BindingValueTypeFloatColor && surfVal.m_value)
        out.insert(QStringLiteral("surfaceColor"), makeColorMap(surfVal.FloatColorValue()));

    const Caver::Rectangle bounds = water->localAABB();
    out.insert(QStringLiteral("width"), double(bounds.width));
    out.insert(QStringLiteral("height"), double(bounds.height));
    out.insert(QStringLiteral("x"), double(bounds.x));
    out.insert(QStringLiteral("y"), double(bounds.y));
    out.insert(QStringLiteral("hasBounds"), water->HasBounds());
    if (auto* tm = water->textureMapping()) {
        out.insert(QStringLiteral("texture"), QString::fromStdString(tm->m_textureName));
        out.insert(QStringLiteral("textureScale"), double(tm->m_scale));
    }
    return out;
}

bool applyWaterProperties(Caver::Editor::EditorSession& session, int objectIndex,
                          const QVariantMap& props, QString* error) {
    if (objectIndex < 0 || std::size_t(objectIndex) >= session.ObjectCount()) {
        if (error) *error = QStringLiteral("Invalid object index.");
        return false;
    }
    Caver::SceneObject* obj = session.FindObject(session.ObjectAt(std::size_t(objectIndex)));
    auto* water = findComponent<Caver::WaterMeshComponent>(obj);
    if (!water) {
        if (error) *error = QStringLiteral("Selected object has no WaterMeshComponent.");
        return false;
    }

    if (props.contains(QStringLiteral("frontColor"))) {
        Caver::BindingValue v;
        if (encodeBindingValue(Caver::BindingValueTypeFloatColor,
                               props.value(QStringLiteral("frontColor")), v, error)) {
            water->SetValueForBindedProperty(2, v);
        }
    }
    if (props.contains(QStringLiteral("surfaceColor"))) {
        Caver::BindingValue v;
        if (encodeBindingValue(Caver::BindingValueTypeFloatColor,
                               props.value(QStringLiteral("surfaceColor")), v, error)) {
            water->SetValueForBindedProperty(3, v);
        }
    }
    if (props.contains(QStringLiteral("texture")) || props.contains(QStringLiteral("textureScale"))) {
        if (auto* tm = water->textureMapping()) {
            if (props.contains(QStringLiteral("texture")))
                tm->m_textureName = props.value(QStringLiteral("texture")).toString().toStdString();
            if (props.contains(QStringLiteral("textureScale")))
                tm->m_scale = float(props.value(QStringLiteral("textureScale")).toDouble());
            tm->Prepare();
        }
    }
    water->UpdateBounds();
    water->CreateMesh();
    water->UpdateMesh();
    return true;
}

QVariantMap engineDiagnostics(const Caver::Editor::EditorSession& session,
                              Caver::RenderingContext* context,
                              bool vulkanActive,
                              int lightingMode) {
    int totalComponents = 0;
    int groundCount = 0;
    int waterCount = 0;
    int lightCount = 0;
    int programCount = 0;
    int modelCount = 0;

    const std::size_t objCount = session.ObjectCount();
    for (std::size_t i = 0; i < objCount; ++i) {
        const auto* obj = session.FindObject(session.ObjectAt(i));
        if (!obj) continue;
        totalComponents += int(obj->m_components.size());
        for (const auto& comp : obj->m_components) {
            if (!comp) continue;
            const std::string cname = comp->className();
            if (cname == "GroundMeshComponent" || cname == "GroundPolygonComponent")
                ++groundCount;
            else if (cname == "WaterMeshComponent")
                ++waterCount;
            else if (cname == "LightComponent")
                ++lightCount;
            else if (cname == "ProgramComponent")
                ++programCount;
            else if (cname == "ModelComponent")
                ++modelCount;
        }
    }

    QVariantMap diag{
        {QStringLiteral("engineBuild"), QString::fromUtf8(Caver::BuildInfo::Description())},
        {QStringLiteral("vulkanActive"), vulkanActive},
        {QStringLiteral("lightingMode"), clampLightingMode(lightingMode)},
        {QStringLiteral("lightingModeName"), lightingModeName(lightingMode)},
        {QStringLiteral("objectCount"), int(objCount)},
        {QStringLiteral("componentCount"), totalComponents},
        {QStringLiteral("groundObjects"), groundCount},
        {QStringLiteral("waterObjects"), waterCount},
        {QStringLiteral("lightObjects"), lightCount},
        {QStringLiteral("programObjects"), programCount},
        {QStringLiteral("modelObjects"), modelCount},
        {QStringLiteral("simulating"), session.IsSimulating()},
        {QStringLiteral("playing"), session.IsPlaying()}
    };

#ifdef CAVER_VULKAN
    if (vulkanActive && context) {
        diag.insert(QStringLiteral("qualityMode"),
                    QString::fromUtf8(Caver::VulkanQualityModeName(Caver::VulkanGetQualityMode())));
        diag.insert(QStringLiteral("shaderProfile"),
                    Caver::VulkanGetShaderProfile() == Caver::VulkanShaderProfile_Vanilla
                        ? QStringLiteral("Vanilla")
                        : QStringLiteral("Remastered"));
        diag.insert(QStringLiteral("shadowsEnabled"), Caver::VulkanGetShadowsEnabled());
        diag.insert(QStringLiteral("activeEditorLighting"),
                    Caver::VulkanBackendEditorLighting(context));
    }
#else
    Q_UNUSED(context);
#endif
    return diag;
}

} // namespace ruby::android::recaver_bridge
