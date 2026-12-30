#ifndef BOOST_NO_AUTO_PTR
#define BOOST_NO_AUTO_PTR
#endif

#include "SceneOperations.h"
#include "JsonUtil.h"

#include "caver/component/ComponentManager.h"
#include "caver/editor/FileRift.h"
#include "caver/proto/Common.pb.h"
#include "caver/proto/Scene.pb.h"

#include <algorithm>
#include <set>
#include <sstream>

namespace rubylight {
namespace SceneOps {
namespace {

std::string makeUniqueName(const Caver::Proto::Scene& scene, const std::string& base) {
    std::set<std::string> used;
    for (int i = 0; i < scene.object_size(); ++i) {
        used.insert(scene.object(i).identifier());
    }
    const std::string stem = base.empty() ? "object" : base;
    if (!used.count(stem)) return stem;
    for (int n = 2; n < 100000; ++n) {
        std::string cand = stem + "#" + std::to_string(n);
        if (!used.count(cand)) return cand;
    }
    return stem + "_copy";
}

int nextComponentId(const Caver::Proto::SceneObject& obj) {
    int maxId = 99;
    for (int i = 0; i < obj.component_size(); ++i) {
        if (obj.component(i).identifier() > maxId) {
            maxId = obj.component(i).identifier();
        }
    }
    return maxId + 1;
}

bool parseScene(const std::string& bytes, Caver::Proto::Scene& scene, std::string* error) {
    if (bytes.empty()) {
        if (error) *error = "Empty scene payload";
        return false;
    }
    if (!scene.ParseFromArray(bytes.data(), static_cast<int>(bytes.size()))) {
        if (error) *error = "Failed to parse Caver::Proto::Scene bytes";
        return false;
    }
    return true;
}

bool serializeScene(const Caver::Proto::Scene& scene, std::string& outBytes, std::string* error) {
    if (!scene.SerializeToString(&outBytes)) {
        if (error) *error = "Failed to serialize Caver::Proto::Scene";
        return false;
    }
    return true;
}

std::string inferObjectRole(const Caver::Proto::SceneObject& obj) {
    for (int i = 0; i < obj.component_size(); ++i) {
        const auto& cls = obj.component(i).class_name();
        if (cls == "SpawnPoint" || cls == "SpawnPointComponent") return "spawn";
        if (cls == "Portal" || cls == "PortalComponent") return "portal";
        if (cls == "Light" || cls == "LightComponent") return "light";
        if (cls == "GroundMesh" || cls == "GroundPolygon" || cls == "WorldMesh") return "terrain";
        if (cls == "WaterMesh" || cls == "WaterMeshComponent") return "water";
        if (cls == "Trigger3D" || cls == "PressureTrigger") return "trigger";
        if (cls == "Program" || cls == "ProgramComponent") return "script";
        if (cls == "Model" || cls == "ModelComponent") return "model";
        if (cls == "Sprite" || cls == "SpriteComponent") return "sprite";
    }
    if (!obj.template_name().empty()) return "template";
    return "empty";
}

} // namespace

bool CreateBlankScene(int sceneType, std::string& outBytes, std::string* error) {
    Caver::Proto::Scene scene;
    auto* bounds = scene.mutable_bounds();
    bounds->set_x(-600.0f);
    bounds->set_y(-300.0f);
    bounds->set_width(1200.0f);
    bounds->set_height(600.0f);
    scene.set_scene_type(static_cast<Caver::Proto::SceneType>(
        std::max(0, std::min(3, sceneType))));

    // Default spawn point so playtesting and camera framing work immediately.
    auto* spawn = scene.add_object();
    spawn->set_identifier("spawn_default");
    spawn->mutable_position()->set_x(0.0f);
    spawn->mutable_position()->set_y(0.0f);
    spawn->set_depth(0.0f);
    spawn->set_scaling(1.0f);
    auto* spComp = spawn->add_component();
    spComp->set_class_name("SpawnPoint");
    spComp->set_identifier(100);
    spComp->MutableExtension(Caver::Proto::SpawnPointComponent::extension)->set_facing_direction(1);

    // Subtle default directional light.
    auto* lightObj = scene.add_object();
    lightObj->set_identifier("sun_light");
    lightObj->mutable_position()->set_x(0.0f);
    lightObj->mutable_position()->set_y(240.0f);
    lightObj->set_depth(120.0f);
    lightObj->set_scaling(1.0f);
    auto* lComp = lightObj->add_component();
    lComp->set_class_name("Light");
    lComp->set_identifier(100);
    auto* lExt = lComp->MutableExtension(Caver::Proto::LightComponent::extension);
    lExt->set_type(Caver::Proto::LightComponent::TYPE_DIRECTIONAL);
    lExt->set_intensity(0.95f);
    auto* c = lExt->mutable_color();
    c->set_r(1.0f); c->set_g(0.98f); c->set_b(0.94f); c->set_a(1.0f);

    return serializeScene(scene, outBytes, error);
}

std::string ListObjectsJson(const std::string& sceneBytes) {
    Caver::Proto::Scene scene;
    if (!sceneBytes.empty() && !scene.ParseFromArray(sceneBytes.data(), static_cast<int>(sceneBytes.size()))) {
        return "[]";
    }
    std::string out = "[";
    for (int i = 0; i < scene.object_size(); ++i) {
        if (i > 0) out += ',';
        const auto& obj = scene.object(i);
        const float px = obj.has_position() ? obj.position().x() : 0.0f;
        const float py = obj.has_position() ? obj.position().y() : 0.0f;
        const float pz = obj.depth();
        out += "{\"index\":" + std::to_string(i)
            + ",\"name\":" + jsonString(obj.identifier())
            + ",\"template\":" + jsonString(obj.template_name())
            + ",\"hidden\":" + jsonBool(obj.hidden())
            + ",\"components\":" + std::to_string(obj.component_size())
            + ",\"role\":" + jsonString(inferObjectRole(obj))
            + ",\"x\":" + jsonFloat(px)
            + ",\"y\":" + jsonFloat(py)
            + ",\"z\":" + jsonFloat(pz)
            + ",\"rotation\":" + jsonFloat(obj.rotation())
            + ",\"scale\":" + jsonFloat(obj.has_scaling() ? obj.scaling() : 1.0f)
            + "}";
    }
    out += ']';
    return out;
}

std::string SceneMetaJson(const std::string& sceneBytes) {
    Caver::Proto::Scene scene;
    if (sceneBytes.empty() || !scene.ParseFromArray(sceneBytes.data(), static_cast<int>(sceneBytes.size()))) {
        return "{}";
    }
    std::string imports = "[";
    if (scene.has_object_library()) {
        for (int i = 0; i < scene.object_library().imported_library_size(); ++i) {
            if (i > 0) imports += ',';
            imports += jsonString(scene.object_library().imported_library(i));
        }
    }
    imports += ']';
    const auto& b = scene.bounds();
    return "{\"sceneType\":" + std::to_string(static_cast<int>(scene.scene_type()))
        + ",\"objectCount\":" + std::to_string(scene.object_size())
        + ",\"groupCount\":" + std::to_string(scene.group_size())
        + ",\"hasOnLoad\":" + jsonBool(scene.has_on_load())
        + ",\"imports\":" + imports
        + ",\"bounds\":{\"x\":" + jsonFloat(b.x())
        + ",\"y\":" + jsonFloat(b.y())
        + ",\"w\":" + jsonFloat(b.width())
        + ",\"h\":" + jsonFloat(b.height())
        + "}}";
}

bool SetSceneType(const std::string& sceneBytes, int sceneType,
                  std::string& outBytes, std::string* error) {
    Caver::Proto::Scene scene;
    if (!parseScene(sceneBytes, scene, error)) return false;
    scene.set_scene_type(static_cast<Caver::Proto::SceneType>(std::max(0, std::min(3, sceneType))));
    return serializeScene(scene, outBytes, error);
}

bool CreatePrimitive(const std::string& sceneBytes, const std::string& kind,
                     const std::string& name, float x, float y, float z,
                     std::string& outBytes, int* outIndex, std::string* error) {
    Caver::Proto::Scene scene;
    if (!parseScene(sceneBytes, scene, error)) return false;

    auto* obj = scene.add_object();
    const std::string base = name.empty() ? kind : name;
    obj->set_identifier(makeUniqueName(scene, base));
    obj->mutable_position()->set_x(x);
    obj->mutable_position()->set_y(y);
    obj->set_depth(z);
    obj->set_scaling(1.0f);

    if (kind == "SpawnPoint") {
        auto* comp = obj->add_component();
        comp->set_class_name("SpawnPoint");
        comp->set_identifier(100);
        comp->MutableExtension(Caver::Proto::SpawnPointComponent::extension)->set_facing_direction(1);
    } else if (kind == "Portal") {
        auto* shape = obj->add_component();
        shape->set_class_name("CollisionShape");
        shape->set_identifier(100);
        auto* rect = shape->MutableExtension(Caver::Proto::ShapeComponent::extension)->mutable_rectangle();
        rect->set_x(-32.0f); rect->set_y(-48.0f); rect->set_width(64.0f); rect->set_height(96.0f);
        auto* col = shape->MutableExtension(Caver::Proto::CollisionShapeComponent::extension);
        col->set_enabled(true);
        col->set_special_type(Caver::Proto::CollisionShapeComponent::SPECIAL_TYPE_PORTAL);
        auto* portal = obj->add_component();
        portal->set_class_name("Portal");
        portal->set_identifier(101);
        auto* pExt = portal->MutableExtension(Caver::Proto::PortalComponent::extension);
        pExt->set_trigger_shape_id(100);
        pExt->set_destination_scene_name("town_part1");
        pExt->set_spawn_point_name("spawn_default");
    } else if (kind == "PointLight") {
        auto* comp = obj->add_component();
        comp->set_class_name("Light");
        comp->set_identifier(100);
        auto* lExt = comp->MutableExtension(Caver::Proto::LightComponent::extension);
        lExt->set_type(Caver::Proto::LightComponent::TYPE_POINT);
        lExt->set_intensity(1.0f);
        lExt->set_radius(220.0f);
        auto* col = lExt->mutable_color();
        col->set_r(1.0f); col->set_g(0.92f); col->set_b(0.75f); col->set_a(1.0f);
    } else if (kind == "UtilityShape") {
        auto* comp = obj->add_component();
        comp->set_class_name("UtilityShape");
        comp->set_identifier(100);
        auto* rect = comp->MutableExtension(Caver::Proto::ShapeComponent::extension)->mutable_rectangle();
        rect->set_x(-60.0f); rect->set_y(-40.0f); rect->set_width(120.0f); rect->set_height(80.0f);
    } else if (kind == "ScriptTrigger") {
        auto* comp = obj->add_component();
        comp->set_class_name("CollisionShape");
        comp->set_identifier(100);
        auto* rect = comp->MutableExtension(Caver::Proto::ShapeComponent::extension)->mutable_rectangle();
        rect->set_x(-50.0f); rect->set_y(-50.0f); rect->set_width(100.0f); rect->set_height(100.0f);
        auto* col = comp->MutableExtension(Caver::Proto::CollisionShapeComponent::extension);
        col->set_enabled(true);
        col->set_collides(false);
        col->mutable_on_collide()->set_string("local self, other = ...\nif other:identifier() == \"hero\" then\n    -- trigger action\nend\n");
    }
    // "Empty" intentionally adds no components.

    if (outIndex) *outIndex = scene.object_size() - 1;
    return serializeScene(scene, outBytes, error);
}

bool PlaceTemplate(const std::string& sceneBytes, const std::string& templateName,
                   const std::string& objectName, float x, float y, float z,
                   std::string& outBytes, int* outIndex, std::string* error) {
    Caver::Proto::Scene scene;
    if (!parseScene(sceneBytes, scene, error)) return false;
    auto* obj = scene.add_object();
    obj->set_identifier(makeUniqueName(scene, objectName.empty() ? templateName : objectName));
    obj->set_template_name(templateName);
    obj->mutable_position()->set_x(x);
    obj->mutable_position()->set_y(y);
    obj->set_depth(z);
    obj->set_scaling(1.0f);
    if (outIndex) *outIndex = scene.object_size() - 1;
    return serializeScene(scene, outBytes, error);
}

bool PlaceModel(const std::string& sceneBytes, const std::string& modelName,
                const std::string& objectName, float x, float y, float z,
                std::string& outBytes, int* outIndex, std::string* error) {
    Caver::Proto::Scene scene;
    if (!parseScene(sceneBytes, scene, error)) return false;
    auto* obj = scene.add_object();
    obj->set_identifier(makeUniqueName(scene, objectName.empty() ? modelName : objectName));
    obj->mutable_position()->set_x(x);
    obj->mutable_position()->set_y(y);
    obj->set_depth(z);
    obj->set_scaling(1.0f);
    auto* comp = obj->add_component();
    comp->set_class_name("Model");
    comp->set_identifier(100);
    comp->MutableExtension(Caver::Proto::ModelComponent::extension)->set_name(modelName);
    if (outIndex) *outIndex = scene.object_size() - 1;
    return serializeScene(scene, outBytes, error);
}

bool DuplicateObject(const std::string& sceneBytes, int index,
                     std::string& outBytes, int* outIndex, std::string* error) {
    Caver::Proto::Scene scene;
    if (!parseScene(sceneBytes, scene, error)) return false;
    if (index < 0 || index >= scene.object_size()) {
        if (error) *error = "Object index out of range";
        return false;
    }
    const Caver::Proto::SceneObject copy = scene.object(index);
    auto* dst = scene.add_object();
    dst->CopyFrom(copy);
    dst->set_identifier(makeUniqueName(scene, copy.identifier()));
    auto* pos = dst->mutable_position();
    pos->set_x(pos->x() + 24.0f);
    if (outIndex) *outIndex = scene.object_size() - 1;
    return serializeScene(scene, outBytes, error);
}

bool DeleteObject(const std::string& sceneBytes, int index,
                  std::string& outBytes, std::string* error) {
    Caver::Proto::Scene scene;
    if (!parseScene(sceneBytes, scene, error)) return false;
    if (index < 0 || index >= scene.object_size()) {
        if (error) *error = "Object index out of range";
        return false;
    }
    auto* objs = scene.mutable_object();
    for (int i = index; i + 1 < objs->size(); ++i) {
        objs->SwapElements(i, i + 1);
    }
    objs->RemoveLast();
    return serializeScene(scene, outBytes, error);
}

bool RenameObject(const std::string& sceneBytes, int index, const std::string& newName,
                  std::string& outBytes, std::string* error) {
    Caver::Proto::Scene scene;
    if (!parseScene(sceneBytes, scene, error)) return false;
    if (index < 0 || index >= scene.object_size()) {
        if (error) *error = "Object index out of range";
        return false;
    }
    const std::string trimmed = newName;
    if (trimmed.empty()) {
        if (error) *error = "Object name cannot be empty";
        return false;
    }
    for (int i = 0; i < scene.object_size(); ++i) {
        if (i != index && scene.object(i).identifier() == trimmed) {
            if (error) *error = "An object named '" + trimmed + "' already exists";
            return false;
        }
    }
    scene.mutable_object(index)->set_identifier(trimmed);
    return serializeScene(scene, outBytes, error);
}

bool SetObjectHidden(const std::string& sceneBytes, int index, bool hidden,
                     std::string& outBytes, std::string* error) {
    Caver::Proto::Scene scene;
    if (!parseScene(sceneBytes, scene, error)) return false;
    if (index < 0 || index >= scene.object_size()) {
        if (error) *error = "Object index out of range";
        return false;
    }
    scene.mutable_object(index)->set_hidden(hidden);
    return serializeScene(scene, outBytes, error);
}

std::string ListComponentsJson(const std::string& sceneBytes, int index) {
    Caver::Proto::Scene scene;
    if (sceneBytes.empty() || !scene.ParseFromArray(sceneBytes.data(), static_cast<int>(sceneBytes.size()))) {
        return "[]";
    }
    if (index < 0 || index >= scene.object_size()) return "[]";

    const auto& obj = scene.object(index);
    std::string out = "[";
    for (int i = 0; i < obj.component_size(); ++i) {
        if (i > 0) out += ',';
        const auto& comp = obj.component(i);
        std::string compBytes;
        comp.SerializeToString(&compBytes);

        const auto fields = Caver::FileRift::ComponentFields(compBytes);
        const auto hooks = Caver::FileRift::LuaHooks(compBytes, "component");

        out += "{\"index\":" + std::to_string(i)
            + ",\"id\":" + std::to_string(comp.identifier())
            + ",\"parentId\":" + std::to_string(comp.parent_component_identifier())
            + ",\"className\":" + jsonString(comp.class_name())
            + ",\"displayName\":" + jsonString(Caver::FileRift::ComponentDisplayName(comp.class_name()))
            + ",\"label\":" + jsonString(comp.label())
            + ",\"fields\":[";
        for (std::size_t f = 0; f < fields.size(); ++f) {
            if (f > 0) out += ',';
            const auto& fd = fields[f];
            out += "{\"name\":" + jsonString(fd.name)
                + ",\"label\":" + jsonString(fd.label.empty() ? fd.name : fd.label)
                + ",\"section\":" + jsonString(fd.section)
                + ",\"value\":" + jsonString(fd.value)
                + ",\"authored\":" + jsonBool(fd.authored)
                + ",\"componentRef\":" + jsonBool(fd.componentReference)
                + ",\"plainText\":" + jsonBool(fd.plainText)
                + ",\"path\":[";
            for (std::size_t p = 0; p < fd.path.size(); ++p) {
                if (p > 0) out += ',';
                out += std::to_string(fd.path[p]);
            }
            out += "],\"choices\":[";
            for (std::size_t c = 0; c < fd.choices.size(); ++c) {
                if (c > 0) out += ',';
                out += jsonString(fd.choices[c]);
            }
            out += "]}";
        }
        out += "],\"hooks\":[";
        for (std::size_t h = 0; h < hooks.size(); ++h) {
            if (h > 0) out += ',';
            const auto& hk = hooks[h];
            out += "{\"label\":" + jsonString(hk.label)
                + ",\"source\":" + jsonString(hk.source)
                + ",\"bytecodeOnly\":" + jsonBool(hk.bytecodeOnly)
                + ",\"path\":[";
            for (std::size_t p = 0; p < hk.path.size(); ++p) {
                if (p > 0) out += ',';
                out += std::to_string(hk.path[p]);
            }
            out += "]}";
        }
        out += "]}";
    }
    out += ']';
    return out;
}

std::string ListComponentClassesJson() {
    static const char* kCurated[] = {
        "CollisionShape", "Model", "Sprite", "Light", "SoundEffect",
        "GroundPolygon", "GroundMesh", "GroundMeshGenerator", "TextureMapping",
        "WaterMesh", "WorldMesh", "Body3D", "CharController3D", "Platform3D",
        "Trigger3D", "MonsterAI3D", "NavigationAgent3D", "NavigationRegion3D",
        "WorldWind", "Entity", "EntityController", "EntityAction", "Health",
        "Damage", "PhysicsObject", "PhysicsPlatform", "Portal", "PortalEffect",
        "SpawnPoint", "UtilityShape", "Program", "Properties", "Shadow",
        "SimpleGlow", "FireEmitter", "ParticleEmitter", "Particle",
        "DoorController", "ElevatorController", "PressureTrigger",
        "BreakableObject", "CollectableItem", "ItemDrop", "Touchable",
        "OverlayText", "KeyframeAnimation", "BlendAnimation",
        "AnimationController", "ModelTransformController", "OrbitController",
        "ObjectLinkController", "MagicBolt", "MagicBomb", "MagicExplosion", "Skill"
    };
    std::set<std::string> names;
    for (const char* n : kCurated) names.insert(n);

    std::string out = "[";
    bool first = true;
    for (const auto& n : names) {
        if (!first) out += ',';
        first = false;
        out += jsonString(n);
    }
    out += ']';
    return out;
}

bool AddComponent(const std::string& sceneBytes, int objIndex, const std::string& className,
                  std::string& outBytes, std::string* error) {
    Caver::Proto::Scene scene;
    if (!parseScene(sceneBytes, scene, error)) return false;
    if (objIndex < 0 || objIndex >= scene.object_size()) {
        if (error) *error = "Object index out of range";
        return false;
    }
    const std::string fresh = Caver::FileRift::NewComponent(className);
    if (fresh.empty()) {
        if (error) *error = "Unknown component class: " + className;
        return false;
    }
    auto* obj = scene.mutable_object(objIndex);
    const int newId = nextComponentId(*obj);
    auto* comp = obj->add_component();
    if (!comp->ParseFromArray(fresh.data(), static_cast<int>(fresh.size()))) {
        obj->mutable_component()->RemoveLast();
        if (error) *error = "Failed to instantiate component: " + className;
        return false;
    }
    comp->set_class_name(className);
    comp->set_identifier(newId);
    return serializeScene(scene, outBytes, error);
}

bool RemoveComponent(const std::string& sceneBytes, int objIndex, int compIndex,
                     std::string& outBytes, std::string* error) {
    Caver::Proto::Scene scene;
    if (!parseScene(sceneBytes, scene, error)) return false;
    if (objIndex < 0 || objIndex >= scene.object_size()) {
        if (error) *error = "Object index out of range";
        return false;
    }
    auto* obj = scene.mutable_object(objIndex);
    if (compIndex < 0 || compIndex >= obj->component_size()) {
        if (error) *error = "Component index out of range";
        return false;
    }
    auto* comps = obj->mutable_component();
    for (int i = compIndex; i + 1 < comps->size(); ++i) {
        comps->SwapElements(i, i + 1);
    }
    comps->RemoveLast();
    return serializeScene(scene, outBytes, error);
}

bool SetComponentField(const std::string& sceneBytes, int objIndex, int compIndex,
                       const std::vector<int>& path, const std::string* value,
                       bool plainText, std::string& outBytes, std::string* error) {
    Caver::Proto::Scene scene;
    if (!parseScene(sceneBytes, scene, error)) return false;
    if (objIndex < 0 || objIndex >= scene.object_size()) {
        if (error) *error = "Object index out of range";
        return false;
    }
    auto* obj = scene.mutable_object(objIndex);
    if (compIndex < 0 || compIndex >= obj->component_size()) {
        if (error) *error = "Component index out of range";
        return false;
    }
    auto* comp = obj->mutable_component(compIndex);
    std::string compBytes, updatedBytes;
    comp->SerializeToString(&compBytes);
    if (!Caver::FileRift::SetComponentField(compBytes, path, value, updatedBytes, error, plainText)) {
        return false;
    }
    if (!comp->ParseFromArray(updatedBytes.data(), static_cast<int>(updatedBytes.size()))) {
        if (error) *error = "Updated component bytes failed to parse";
        return false;
    }
    return serializeScene(scene, outBytes, error);
}

bool SetComponentLuaHook(const std::string& sceneBytes, int objIndex, int compIndex,
                         const std::vector<int>& path, const std::string& source,
                         bool clear, std::string& outBytes, std::string* error) {
    Caver::Proto::Scene scene;
    if (!parseScene(sceneBytes, scene, error)) return false;
    if (objIndex < 0 || objIndex >= scene.object_size()) {
        if (error) *error = "Object index out of range";
        return false;
    }
    auto* obj = scene.mutable_object(objIndex);
    if (compIndex < 0 || compIndex >= obj->component_size()) {
        if (error) *error = "Component index out of range";
        return false;
    }
    auto* comp = obj->mutable_component(compIndex);
    std::string compBytes, updatedBytes;
    comp->SerializeToString(&compBytes);
    if (clear) {
        if (!Caver::FileRift::ClearLuaHook(compBytes, "component", path, updatedBytes, error)) {
            return false;
        }
    } else {
        if (!Caver::FileRift::ValidateLuaHookSource(source, error)) {
            return false;
        }
        if (!Caver::FileRift::SetLuaHook(compBytes, "component", path, source, updatedBytes, error)) {
            return false;
        }
    }
    if (!comp->ParseFromArray(updatedBytes.data(), static_cast<int>(updatedBytes.size()))) {
        if (error) *error = "Updated component hook bytes failed to parse";
        return false;
    }
    return serializeScene(scene, outBytes, error);
}

bool ExportSceneRift(const std::string& sceneBytes, std::string& outSource, std::string* error) {
    return Caver::FileRift::ExportSource(sceneBytes, "scene", outSource, error);
}

bool ImportSceneRift(const std::string& source, std::string& outBytes, std::string* error) {
    return Caver::FileRift::ImportSource(source, "scene", outBytes, error);
}

bool CheckSceneRift(const std::string& source, std::string* error) {
    return Caver::FileRift::CheckSource(source, "scene", error);
}

std::string ListSclTemplatesJson(const std::string& sclBytes) {
    Caver::Proto::ObjectLibrary lib;
    if (sclBytes.empty() || !lib.ParseFromArray(sclBytes.data(), static_cast<int>(sclBytes.size()))) {
        return "[]";
    }
    std::string out = "[";
    for (int i = 0; i < lib.template__size(); ++i) {
        if (i > 0) out += ',';
        const auto& tpl = lib.template_(i);
        const std::string id = tpl.has_object() ? tpl.object().identifier() : "";
        out += jsonString(id);
    }
    out += ']';
    return out;
}

bool EnsureImportedLibrary(const std::string& sceneBytes, const std::string& libraryName,
                           std::string& outBytes, std::string* error) {
    Caver::Proto::Scene scene;
    if (!parseScene(sceneBytes, scene, error)) return false;
    auto* lib = scene.mutable_object_library();
    for (int i = 0; i < lib->imported_library_size(); ++i) {
        if (lib->imported_library(i) == libraryName) {
            outBytes = sceneBytes;
            return true;
        }
    }
    lib->add_imported_library(libraryName);
    return serializeScene(scene, outBytes, error);
}

} // namespace SceneOps
} // namespace rubylight
