// Android's libc++ has no std::auto_ptr, and Boost only hides its use when it
// is told so before the first Boost header lands. The mobile editor defines
// this for every translation unit; the desktop build never hit it.
#ifndef BOOST_NO_AUTO_PTR
#define BOOST_NO_AUTO_PTR
#endif

#include "native_scene_tools.h"

#include "caver/proto/Scene.pb.h"
#include "caver/component/GroundMeshGeneratorComponent.h"
#include "caver/render/Texture.h"
#include "caver/render/TextureLibrary.h"
#include "caver/render/TextureMapping.h"

#include "platform/protobuf_reader.h"
#include "ruby/tools/zypher_look.h"
#include "tools/boulder.h"
#include "tools/boulderx.h"
#include "tools/rubymesh_meta.h"
#include "tools/scene_loader.h"

#include <QSet>
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <optional>
#include <string_view>
#include <type_traits>

namespace ruby::native_scene {
namespace {

std::string_view view(const QByteArray& bytes) {
    return {bytes.constData(), static_cast<size_t>(bytes.size())};
}

template<class Visitor>
void visit(std::string_view bytes, Visitor visitor) {
    proto::Reader reader(reinterpret_cast<const uint8_t*>(bytes.data()), bytes.size());
    proto::Field field;
    while (reader.has_data()) {
        const auto start = reader.pos();
        reader.read_field(field);
        visitor(field, bytes.substr(start, reader.pos() - start));
    }
}

std::string packet(unsigned int number, const std::string& payload) {
    proto::Writer writer;
    writer.write_bytes_field(number, payload);
    return writer.to_string();
}

std::string fieldValue(std::string_view bytes, unsigned int number) {
    std::string value;
    visit(bytes, [&](const auto& field, auto) {
        if (field.field_number == number && field.wire_type == proto::WIRE_LEN)
            value = field.bytes_val;
    });
    return value;
}

std::string objectAt(std::string_view bytes, int index) {
    proto::Reader reader(reinterpret_cast<const uint8_t*>(bytes.data()), bytes.size());
    proto::Field field;
    while (reader.read_field(field)) {
        if (field.field_number == 1 && field.wire_type == proto::WIRE_LEN && index-- == 0)
            return std::move(field.bytes_val);
    }
    return {};
}

std::string replaceFields(std::string_view bytes, std::initializer_list<unsigned int> fields,
                          std::string_view replacements) {
    std::string result;
    visit(bytes, [&](const auto& field, auto wire) {
        if (std::find(fields.begin(), fields.end(), field.field_number) == fields.end())
            result.append(wire);
    });
    result.append(replacements);
    return result;
}

template<class Edit>
QByteArray editObject(const QByteArray& scene, int index, Edit edit) {
    std::string bytes;
    bool applied = false;
    visit(view(scene), [&](const auto& field, auto wire) {
        if (field.field_number == 1 && field.wire_type == proto::WIRE_LEN && index-- == 0) {
            const auto replacements = edit(field.bytes_val);
            const std::string* payload = nullptr;
            if constexpr (std::is_same_v<decltype(replacements), const std::optional<std::string>>) {
                if (replacements) payload = &*replacements;
            } else {
                if (!replacements.empty()) payload = &replacements;
            }
            if (payload) {
                bytes += packet(1, *payload);
                applied = true;
                return;
            }
        }
        bytes.append(wire);
    });
    return applied ? QByteArray::fromStdString(bytes) : QByteArray();
}

QByteArray mergeLibrary(const QByteArray& scene, const std::string& added) {
    constexpr auto tag = Caver::Proto::Scene::kObjectLibraryFieldNumber;
    std::string result;
    bool appended = false;
    visit(view(scene), [&](const auto& field, auto wire) {
        if (!appended && field.field_number == tag && field.wire_type == proto::WIRE_LEN) {
            result += packet(tag, field.bytes_val + added);
            appended = true;
        } else {
            result.append(wire);
        }
    });
    if (!appended)
        result += packet(tag, added);
    return QByteArray::fromStdString(result);
}

struct Component {
    unsigned int id = 0;
    std::string payload;
};

Component componentAt(std::string_view object, unsigned int extension, unsigned int id = 0) {
    Component result;
    visit(object, [&](const auto& field, auto) {
        if (field.field_number != 3 || field.wire_type != proto::WIRE_LEN || !result.payload.empty())
            return;
        Component candidate;
        visit(field.bytes_val, [&](const auto& f, auto) {
            if (f.field_number == 2 && f.wire_type == proto::WIRE_VARINT)
                candidate.id = f.varint_val;
            if (f.field_number == extension && f.wire_type == proto::WIRE_LEN)
                candidate.payload = f.bytes_val;
        });
        if ((!id || candidate.id == id) && !candidate.payload.empty())
            result = std::move(candidate);
    });
    return result;
}

template<class Patch>
std::string patchComponent(std::string_view object, unsigned int extension, unsigned int id, Patch patch) {
    std::string result;
    visit(object, [&](const auto& field, auto wire) {
        if (field.field_number == 3 && field.wire_type == proto::WIRE_LEN) {
            const auto payload = fieldValue(field.bytes_val, extension);
            bool matches = !payload.empty() && !id;
            if (id && !payload.empty()) {
                visit(field.bytes_val, [&](const auto& part, auto) {
                    if (part.field_number == 2 && part.wire_type == proto::WIRE_VARINT)
                        matches = part.varint_val == id;
                });
            }
            if (matches) {
                result += packet(3, replaceFields(field.bytes_val, {extension}, packet(extension, patch(payload))));
                return;
            }
        }
        result.append(wire);
    });
    return result;
}

double number(std::string_view bytes, unsigned int field, double fallback) {
    visit(bytes, [&](const auto& f, auto) {
        if (f.field_number == field && f.wire_type == proto::WIRE_I32) fallback = f.float_val;
        if (f.field_number == field && f.wire_type == proto::WIRE_VARINT) fallback = f.varint_val;
    });
    return fallback;
}

bool validOutline(const QList<QPointF>& points) {
    if (points.size() < 3 || points.size() > 2048) return false;
    auto cross = [](QPointF a, QPointF b, QPointF c) {
        const auto u = b - a, v = c - a;
        return u.x() * v.y() - u.y() * v.x();
    };
    double area = 0;
    for (qsizetype i = 0; i < points.size(); ++i) {
        const auto a = points[i], b = points[(i + 1) % points.size()];
        if (!std::isfinite(a.x()) || !std::isfinite(a.y()) ||
            std::hypot(a.x() - b.x(), a.y() - b.y()) < .001) return false;
        area += a.x() * b.y() - a.y() * b.x();
        for (auto j = i + 2; j < points.size(); ++j) {
            if (i == 0 && j == points.size() - 1) continue;
            const auto c = points[j], d = points[(j + 1) % points.size()];
            const bool overlaps = std::min(a.x(), b.x()) <= std::max(c.x(), d.x()) &&
                std::min(c.x(), d.x()) <= std::max(a.x(), b.x()) &&
                std::min(a.y(), b.y()) <= std::max(c.y(), d.y()) &&
                std::min(c.y(), d.y()) <= std::max(a.y(), b.y());
            if (overlaps && cross(a, b, c) * cross(a, b, d) <= 0 &&
                cross(c, d, a) * cross(c, d, b) <= 0) return false;
        }
    }
    return std::abs(area) > .01;
}

} // namespace

QByteArray serializedObject(const QByteArray& scene, int index) {
    if (index < 0) return {};
    try {
        return QByteArray::fromStdString(objectAt(view(scene), index));
    } catch (const std::exception&) {
        return {};
    }
}

QByteArray editObjectOnLoad(const QByteArray& scene, int index, const QByteArray& program) {
    using Object = Caver::Proto::SceneObject;
    try {
        return editObject(scene, index, [&](const auto& object) {
            return replaceFields(object, {Object::kOnLoadFieldNumber},
                                 packet(Object::kOnLoadFieldNumber, program.toStdString()));
        });
    } catch (const std::exception&) {
        return {};
    }
}

QByteArray editObjectIdentity(const QByteArray& scene, int index, const QString* newName,
                              const bool* hidden) {
    using Object = Caver::Proto::SceneObject;
    using Group = Caver::Proto::SceneObjectGroup;
    try {
        const auto bytes = serializedObject(scene, index);
        if (bytes.isNull()) return {};
        const auto previous = fieldValue(view(bytes), Object::kIdentifierFieldNumber);
        std::string name;
        if (newName) {
            name = newName->toStdString();
            if (name.empty()) return {};
            int previousCount = 0;
            bool duplicate = false;
            int row = 0;
            visit(view(scene), [&](const auto& field, auto) {
                if (field.field_number != Caver::Proto::Scene::kObjectFieldNumber ||
                    field.wire_type != proto::WIRE_LEN) return;
                const auto id = fieldValue(field.bytes_val, Object::kIdentifierFieldNumber);
                if (!previous.empty() && id == previous) ++previousCount;
                if (row != index && id == name) duplicate = true;
                ++row;
            });
            if (previousCount > 1 || duplicate) return {};
        }
        const auto edited = editObject(scene, index, [&](const auto& object) -> std::optional<std::string> {
            std::string data(object);
            if (newName)
                data = replaceFields(data, {Object::kIdentifierFieldNumber},
                                     packet(Object::kIdentifierFieldNumber, name));
            if (hidden) {
                proto::Writer writer;
                writer.write_varint_field(Object::kHiddenFieldNumber, *hidden);
                data = replaceFields(data, {Object::kHiddenFieldNumber}, writer.to_string());
            }
            return data;
        });
        if (!newName || previous.empty() || previous == name || edited.isNull()) return edited;
        std::string result;
        visit(view(edited), [&](const auto& field, auto wire) {
            if (field.field_number != Caver::Proto::Scene::kGroupFieldNumber ||
                field.wire_type != proto::WIRE_LEN) {
                result.append(wire);
                return;
            }
            std::string group;
            bool changed = false;
            visit(field.bytes_val, [&](const auto& member, auto data) {
                if (member.field_number == Group::kObjectIdentifierFieldNumber &&
                    member.wire_type == proto::WIRE_LEN && member.bytes_val == previous) {
                    group += packet(Group::kObjectIdentifierFieldNumber, name);
                    changed = true;
                } else {
                    group.append(data);
                }
            });
            if (changed) result += packet(Caver::Proto::Scene::kGroupFieldNumber, group);
            else result.append(wire);
        });
        return QByteArray::fromStdString(result);
    } catch (const std::exception&) {
        return {};
    }
}

QList<QByteArray> serializedComponents(const QByteArray& object) {
    QList<QByteArray> components;
    try {
        visit(view(object), [&](const auto& field, auto) {
            if (field.field_number == 3 && field.wire_type == proto::WIRE_LEN)
                components.append(QByteArray::fromStdString(field.bytes_val));
        });
    } catch (const std::exception&) {
        // The inspector can fall back to the parsed fields for this object.
        components.clear();
    }
    return components;
}

QByteArray makePrimitive(const QString& kind, const QString& name) {
    const auto id = name.toStdString();
    if (kind == "CollisionShape" || kind == "ScriptTrigger" || kind == "UtilityShape") {
        using namespace Caver::Proto;
        const bool utility = kind == "UtilityShape";
        const bool trigger = kind == "ScriptTrigger";
        Scene scene;
        auto* object = scene.add_object();
        object->set_identifier(id);
        auto* component = object->add_component();
        component->set_class_name(utility ? "UtilityShape" : "CollisionShape");
        component->set_identifier(101);

        auto* bounds = object->mutable_local_aabb();
        bounds->set_x(-60.f);
        bounds->set_y(-40.f);
        bounds->set_width(120.f);
        bounds->set_height(80.f);
        component->MutableExtension(ShapeComponent::extension)->mutable_rectangle()->CopyFrom(*bounds);
        if (!utility) {
            auto* collision = component->MutableExtension(CollisionShapeComponent::extension);
            collision->set_enabled(true);
            collision->set_collides(!trigger);
            collision->set_min_depth(-25.f);
            collision->set_max_depth(25.f);
            if (trigger)
                collision->mutable_on_collide()->set_string("-- Add behavior in Script Hooks.");
        }
        return QByteArray::fromStdString(scene.SerializeAsString());
    }
    if (kind == "PointLight") {
        using namespace Caver::Proto;
        Scene scene;
        auto* object = scene.add_object();
        object->set_identifier(id);
        auto* component = object->add_component();
        component->set_class_name("Light");
        component->set_identifier(101);
        auto* light = component->MutableExtension(LightComponent::extension);
        light->set_type(LightComponent::TYPE_POINT);
        light->set_intensity(1.f);
        light->set_radius(250.f);
        light->mutable_color()->set_r(1.f);
        light->mutable_color()->set_g(.82f);
        light->mutable_color()->set_b(.6f);
        light->mutable_color()->set_a(1.f);
        return QByteArray::fromStdString(scene.SerializeAsString());
    }
    if (kind == "Water") {
        using namespace Caver::Proto;
        Scene scene;
        auto* object = scene.add_object();
        object->set_identifier(id);
        const auto add = [object](const char* type, int id) {
            auto* component = object->add_component();
            component->set_class_name(type);
            component->set_identifier(id);
            return component;
        };
        auto* rectangle = object->mutable_local_aabb();
        rectangle->set_x(-150.f);
        rectangle->set_y(-40.f);
        rectangle->set_width(300.f);
        rectangle->set_height(80.f);
        auto* water = add("WaterMesh", 101)->MutableExtension(WaterMeshComponent::extension);
        water->set_bounds_shape_id(103);
        water->set_texture_mapping_id(106);
        auto* front = water->mutable_front_color();
        front->set_r(.20f);
        front->set_g(.50f);
        front->set_b(.85f);
        front->set_a(.78f);
        auto* surface = water->mutable_surface_color();
        surface->set_r(.40f);
        surface->set_g(.75f);
        surface->set_b(1.f);
        surface->set_a(.82f);
        *add("Shape", 103)->MutableExtension(ShapeComponent::extension)->mutable_rectangle() = *rectangle;
        auto* mapping = add("TextureMapping", 106)->MutableExtension(TextureMappingComponent::extension);
        mapping->set_texture_name("water");
        mapping->set_scale(64.f);
        return QByteArray::fromStdString(scene.SerializeAsString());
    }

    av::SceneObject object;
    if (kind == "SpawnPoint") object = av::scene_build_spawn_object(id, 0, 0);
    else if (kind == "Portal") object = av::scene_build_portal_object(id, 0, 0);
    else if (kind == "Terrain") object = av::scene_build_grass_ground_mesh_object(id, 0, 0, 0, 300, 120, "graveyard_grass");
    else object.name = id;
    av::SceneData scene;
    scene.objects.push_back(std::move(object));
    return QByteArray::fromStdString(av::scene_serialize(scene));
}

QByteArray appendObject(const QByteArray& scene, const QByteArray& single,
                        const QString& name, float x, float y, float z) {
    try {
        const auto object = objectAt(view(single), 0);
        if (object.empty()) return {};
        using Scene = Caver::Proto::Scene;
        using Object = Caver::Proto::SceneObject;
        proto::Writer pos, fields;
        pos.write_float_field(Caver::Proto::Vector2::kXFieldNumber, x);
        pos.write_float_field(Caver::Proto::Vector2::kYFieldNumber, y);
        fields.write_string_field(Object::kIdentifierFieldNumber, name.toStdString());
        fields.write_nested_field(Object::kPositionFieldNumber, pos);
        fields.write_float_field(Object::kDepthFieldNumber, z);
        const auto placement = packet(Scene::kObjectFieldNumber,
            replaceFields(object, {Object::kIdentifierFieldNumber, Object::kPositionFieldNumber,
                                   Object::kDepthFieldNumber}, fields.to_string()));
        const auto library = fieldValue(view(single), Scene::kObjectLibraryFieldNumber);
        return (library.empty() ? scene : mergeLibrary(scene, library)) +
               QByteArray::fromStdString(placement);
    } catch (const std::exception&) {
        return {};
    }
}

QByteArray serializedObjectLibrary(const QByteArray& scene) {
    try {
        std::string library;
        visit(view(scene), [&](const auto& field, auto) {
            if (field.field_number == Caver::Proto::Scene::kObjectLibraryFieldNumber &&
                field.wire_type == proto::WIRE_LEN)
                library += field.bytes_val;
        });
        return QByteArray::fromStdString(library);
    } catch (const std::exception&) {
        return {};
    }
}

namespace {

template<class Visitor>
void visitTemplates(const QByteArray& library, Visitor visitor) {
    using Object = Caver::Proto::SceneObject;
    using Template = Caver::Proto::ObjectTemplate;
    visit(view(library), [&](const auto& field, auto) {
        if (field.field_number != Caver::Proto::ObjectLibrary::kTemplateFieldNumber ||
            field.wire_type != proto::WIRE_LEN)
            return;
        const auto object = fieldValue(field.bytes_val, Template::kObjectFieldNumber);
        visitor(QString::fromStdString(fieldValue(object, Object::kIdentifierFieldNumber)), field.bytes_val);
    });
}

} // namespace

QByteArray serializedTemplate(const QByteArray& library, const QString& name) {
    try {
        QByteArray result;
        visitTemplates(library, [&](const auto& key, const auto& bytes) {
            if (key == name)
                result = QByteArray::fromStdString(bytes);
        });
        return result;
    } catch (const std::exception&) {
        return {};
    }
}

QMap<QString, QByteArray> serializedTemplates(const QByteArray& library) {
    try {
        QMap<QString, QByteArray> result;
        visitTemplates(library, [&](const auto& key, const auto& bytes) {
            if (!key.isEmpty())
                result.insert(key, QByteArray::fromStdString(bytes));
        });
        return result;
    } catch (const std::exception&) {
        return {};
    }
}

QByteArray templateObject(const QByteArray& definition) {
    try {
        return QByteArray::fromStdString(fieldValue(view(definition),
            Caver::Proto::ObjectTemplate::kObjectFieldNumber));
    } catch (const std::exception&) {
        return {};
    }
}

QByteArray packComponents(const QList<QByteArray>& components) {
    std::string result;
    for (const auto& component : components)
        result += packet(Caver::Proto::SceneObject::kComponentFieldNumber, component.toStdString());
    return QByteArray::fromStdString(result);
}

QByteArray withComponentId(const QByteArray& component, int id) {
    if (id <= 0) return {};
    try {
        const auto field = Caver::Proto::Component::kIdentifierFieldNumber;
        proto::Writer writer;
        writer.write_varint_field(field, id);
        return QByteArray::fromStdString(replaceFields(view(component), {field}, writer.to_string()));
    } catch (const std::exception&) {
        return {};
    }
}

QByteArray editComponents(const QByteArray& scene, int index, int localIndex,
                          const QByteArray& expected, const QList<QByteArray>& replacements) {
    try {
        return editObject(scene, index, [&](const auto& object) -> std::optional<std::string> {
            const auto encoded = packComponents(replacements).toStdString();
            if (localIndex < 0)
                return object + encoded;
            std::string result;
            int ordinal = 0;
            bool found = false;
            visit(object, [&](const auto& field, auto wire) {
                if (field.field_number == Caver::Proto::SceneObject::kComponentFieldNumber &&
                    field.wire_type == proto::WIRE_LEN && ordinal++ == localIndex &&
                    field.bytes_val == expected.toStdString()) {
                    result += encoded;
                    found = true;
                } else {
                    result.append(wire);
                }
            });
            if (!found) return std::nullopt;
            return result;
        });
    } catch (const std::exception&) {
        return {};
    }
}

QByteArray unlinkTemplate(const QByteArray& scene, int index, const QByteArray& definition,
                          float effectiveScale, const QSet<int>& inheritedIds) {
    using Object = Caver::Proto::SceneObject;
    try {
        Caver::Proto::ObjectTemplate source;
        if (definition.isEmpty() || !source.ParseFromArray(definition.constData(), definition.size()) ||
            !source.has_object())
            return {};
        const auto& name = source.object().identifier();
        if (QString::fromStdString(name).endsWith("_co"))
            return {};
        const auto sourceObject = templateObject(definition);
        const auto inherited = serializedComponents(sourceObject);
        QSet<int> identifiers;
        QList<std::pair<int, int>> links;
        for (const auto& raw : inherited) {
            Caver::Proto::Component parsed;
            if (!parsed.ParseFromArray(raw.constData(), raw.size()) || parsed.identifier() <= 0 ||
                identifiers.contains(parsed.identifier()))
                return {};
            identifiers.insert(parsed.identifier());
            links.append({parsed.identifier(), parsed.parent_component_identifier()});
        }
        return editObject(scene, index, [&](const auto& object) {
            Object local;
            if (!local.ParseFromString(object) || !local.has_template_name())
                return std::string();
            QSet<int> localIds;
            for (int i = 0; i < local.component_size(); ++i)
                localIds.insert(local.component(i).identifier());
            QList<QByteArray> missing;
            for (int i = 0; i < links.size(); ++i) {
                const auto& link = links[i];
                if (link.second != 0 && !inheritedIds.contains(link.first)) continue;
                if (localIds.contains(link.first)) {
                    if (link.second != 0) return std::string();
                    continue;
                }
                missing.append(inherited[i]);
            }
            if (!std::isfinite(effectiveScale))
                return std::string();
            auto result = replaceFields(object, {Object::kTemplateNameFieldNumber}, {});
            if (effectiveScale != local.scaling()) {
                proto::Writer writer;
                writer.write_float_field(Object::kScalingFieldNumber, effectiveScale);
                result = replaceFields(result, {Object::kScalingFieldNumber}, writer.to_string());
            }
            if (!local.has_on_load() && source.object().has_on_load()) {
                const auto inheritedProgram = fieldValue(view(sourceObject), Object::kOnLoadFieldNumber);
                result += packet(Object::kOnLoadFieldNumber, inheritedProgram);
            }
            return result + packComponents(missing).toStdString();
        });
    } catch (const std::exception&) {
        return {};
    }
}

QByteArray localizeTemplate(const QByteArray& scene, int index, const QByteArray& definition,
                            const QString& name) {
    using Object = Caver::Proto::SceneObject;
    using Template = Caver::Proto::ObjectTemplate;
    try {
        const auto object = templateObject(definition);
        if (object.isEmpty() || name.isEmpty()) return {};
        const auto renamed = replaceFields(view(object), {Object::kIdentifierFieldNumber},
                                           packet(Object::kIdentifierFieldNumber, name.toStdString()));
        const auto copy = replaceFields(view(definition), {Template::kObjectFieldNumber},
                                        packet(Template::kObjectFieldNumber, renamed));
        const auto instance = editObject(scene, index, [&](const auto& bytes) {
            return replaceFields(bytes, {Object::kTemplateNameFieldNumber},
                                 packet(Object::kTemplateNameFieldNumber, name.toStdString()));
        });
        if (instance.isNull()) return {};
        return mergeLibrary(instance, packet(Caver::Proto::ObjectLibrary::kTemplateFieldNumber, copy));
    } catch (const std::exception&) {
        return {};
    }
}

QByteArray createSceneTemplate(const QByteArray& scene, int index, const QString& name) {
    using Object = Caver::Proto::SceneObject;
    using Template = Caver::Proto::ObjectTemplate;
    try {
        const auto source = serializedObject(scene, index);
        Object object;
        if (!object.ParseFromArray(source.constData(), source.size()) || object.has_template_name() ||
            name.isEmpty())
            return {};
        QSet<int> identifiers;
        for (int i = 0; i < object.component_size(); ++i) {
            const int id = object.component(i).identifier();
            if (id <= 0 || identifiers.contains(id)) return {};
            identifiers.insert(id);
        }
        auto templateBody = packet(Object::kIdentifierFieldNumber, name.toStdString());
        visit(view(source), [&](const auto& field, auto wire) {
            if (field.field_number == Object::kComponentFieldNumber ||
                field.field_number == Object::kOnLoadFieldNumber)
                templateBody.append(wire);
        });
        const auto instance = editObject(scene, index, [&](const auto& bytes) {
            return replaceFields(bytes, {Object::kComponentFieldNumber, Object::kOnLoadFieldNumber,
                                  Object::kTemplateNameFieldNumber},
                                 packet(Object::kTemplateNameFieldNumber, name.toStdString()));
        });
        if (instance.isNull()) return {};
        const auto definition = packet(Template::kObjectFieldNumber, templateBody);
        return mergeLibrary(instance, packet(Caver::Proto::ObjectLibrary::kTemplateFieldNumber, definition));
    } catch (const std::exception&) {
        return {};
    }
}

QByteArray replaceSceneTemplate(const QByteArray& scene, const QString& name,
                                const QByteArray& expected, const QByteArray& replacement) {
    using Scene = Caver::Proto::Scene;
    using Library = Caver::Proto::ObjectLibrary;
    using Template = Caver::Proto::ObjectTemplate;
    using Object = Caver::Proto::SceneObject;
    try {
        const auto key = name.toStdString();
        if (expected.isEmpty() ||
            fieldValue(view(templateObject(replacement)), Object::kIdentifierFieldNumber) != key)
            return {};
        std::string result;
        int matches = 0;
        bool replaced = false;
        visit(view(scene), [&](const auto& field, auto wire) {
            if (field.field_number != Scene::kObjectLibraryFieldNumber || field.wire_type != proto::WIRE_LEN) {
                result.append(wire);
                return;
            }
            std::string library;
            visit(field.bytes_val, [&](const auto& entry, auto original) {
                if (entry.field_number == Library::kTemplateFieldNumber && entry.wire_type == proto::WIRE_LEN &&
                    fieldValue(fieldValue(entry.bytes_val, Template::kObjectFieldNumber),
                               Object::kIdentifierFieldNumber) == key) {
                    ++matches;
                    if (entry.bytes_val == expected.toStdString()) {
                        library += packet(Library::kTemplateFieldNumber, replacement.toStdString());
                        replaced = true;
                        return;
                    }
                }
                library.append(original);
            });
            result += packet(Scene::kObjectLibraryFieldNumber, library);
        });
        return matches == 1 && replaced ? QByteArray::fromStdString(result) : QByteArray();
    } catch (const std::exception&) {
        return {};
    }
}

QByteArray copyObjects(const QByteArray& scene, const QList<int>& indices,
                       const QMap<QString, QByteArray>& templates,
                       const QMap<QString, QString>& resolvedNames) {
    using Scene = Caver::Proto::Scene;
    using Library = Caver::Proto::ObjectLibrary;
    using Object = Caver::Proto::SceneObject;
    const QSet<int> selected(indices.begin(), indices.end());
    std::string copied;
    try {
        int row = 0;
        visit(view(scene), [&](const auto& field, auto wire) {
            if (field.field_number != Scene::kObjectFieldNumber || field.wire_type != proto::WIRE_LEN ||
                !selected.contains(row++))
                return;
            const auto authored = QString::fromStdString(fieldValue(field.bytes_val, Object::kTemplateNameFieldNumber));
            const auto resolved = resolvedNames.value(authored);
            if (resolved.isEmpty() || resolved == authored)
                copied.append(wire);
            else
                copied += packet(Scene::kObjectFieldNumber, replaceFields(field.bytes_val,
                    {Object::kTemplateNameFieldNumber},
                    packet(Object::kTemplateNameFieldNumber, resolved.toStdString())));
        });
        if (copied.empty()) return {};
        std::string library;
        for (const auto& entry : templates)
            library += packet(Library::kTemplateFieldNumber, entry.toStdString());
        if (!library.empty()) copied += packet(Scene::kObjectLibraryFieldNumber, library);
        return QByteArray::fromStdString(copied);
    } catch (const std::exception&) {
        return {};
    }
}

QByteArray pasteObjects(const QByteArray& scene, const QByteArray& clipboard, const QVector3D& anchor,
                        const std::function<QByteArray(const QString&)>& templateDefinition, int& addedCount) {
    using Scene = Caver::Proto::Scene;
    using Object = Caver::Proto::SceneObject;
    using Library = Caver::Proto::ObjectLibrary;
    using Template = Caver::Proto::ObjectTemplate;
    addedCount = 0;
    Scene incoming, destination;
    if (!incoming.ParseFromArray(clipboard.constData(), clipboard.size()) || incoming.object_size() == 0 ||
        !destination.ParseFromArray(scene.constData(), scene.size()))
        return {};
    try {
        QMap<QString, QString> templateNames;
        QSet<QString> reserved, incomingNames;
        const auto& incomingLibrary = incoming.object_library();
        for (int i = 0; i < incomingLibrary.template__size(); ++i)
            incomingNames.insert(QString::fromStdString(incomingLibrary.template_(i).object().identifier()));
        std::string addedTemplates;
        const auto sourceTemplates = serializedTemplates(serializedObjectLibrary(clipboard));
        const auto shadows = [&](const QString& name) {
            const auto variant = name + "_3d";
            return !name.endsWith("_3d") && (incomingNames.contains(variant) ||
                   reserved.contains(variant) || !templateDefinition(variant).isNull());
        };
        for (int i = 0; i < incomingLibrary.template__size(); ++i) {
            const auto& entry = incomingLibrary.template_(i);
            const auto name = QString::fromStdString(entry.object().identifier());
            const auto bytes = sourceTemplates.value(name);
            if (name.isEmpty() || bytes.isEmpty() || templateNames.contains(name)) return {};
            QString unique = name;
            if (templateDefinition(name) != QByteArray::fromStdString(entry.SerializeAsString()) || shadows(name)) {
                const QString ending = name.endsWith("_co") ? QStringLiteral("_co") : QString();
                const auto stem = name.chopped(ending.size());
                for (int suffix = 2; !templateDefinition(unique).isNull() || reserved.contains(unique) ||
                                     (unique != name && incomingNames.contains(unique)) || shadows(unique); ++suffix)
                    unique = stem + "_" + QString::number(suffix) + ending;
                auto payload = bytes.toStdString();
                if (unique != name) {
                    const auto object = fieldValue(payload, Template::kObjectFieldNumber);
                    const auto renamed = replaceFields(object, {Object::kIdentifierFieldNumber},
                        packet(Object::kIdentifierFieldNumber, unique.toStdString()));
                    payload = replaceFields(payload, {Template::kObjectFieldNumber},
                        packet(Template::kObjectFieldNumber, renamed));
                }
                addedTemplates += packet(Library::kTemplateFieldNumber, payload);
            }
            reserved.insert(unique);
            templateNames.insert(name, unique);
        }
        QSet<QString> names;
        for (int i = 0; i < destination.object_size(); ++i)
            names.insert(QString::fromStdString(destination.object(i).identifier()));
        QVector3D center;
        for (int i = 0; i < incoming.object_size(); ++i) {
            const auto& object = incoming.object(i);
            center += QVector3D(object.position().x(), object.position().y(), object.depth()) /
                      incoming.object_size();
        }
        const auto offset = anchor - center;

        std::string objects;
        int row = 0;
        visit(view(clipboard), [&](const auto& field, auto) {
            if (field.field_number != Scene::kObjectFieldNumber || field.wire_type != proto::WIRE_LEN)
                return;
            const auto& object = incoming.object(row++);
            const auto sourceName = QString::fromStdString(object.identifier());
            const auto base = sourceName.isEmpty() ? QStringLiteral("Object") : sourceName;
            auto unique = base;
            for (int suffix = 2; names.contains(unique); ++suffix)
                unique = base + "_" + QString::number(suffix);
            names.insert(unique);
            const auto position = QVector3D(object.position().x(), object.position().y(), object.depth()) + offset;
            if (!std::isfinite(position.x()) || !std::isfinite(position.y()) || !std::isfinite(position.z()))
                throw std::invalid_argument("Invalid clipboard object position");
            auto payload = field.bytes_val;
            if (object.has_template_name()) {
                const auto original = QString::fromStdString(object.template_name());
                const auto name = templateNames.value(original);
                if (name.isEmpty() && !original.isEmpty() && templateDefinition(original).isNull())
                    throw std::invalid_argument("Missing clipboard template");
                if (!name.isEmpty() && name != original)
                    payload = replaceFields(payload, {Object::kTemplateNameFieldNumber},
                        packet(Object::kTemplateNameFieldNumber, name.toStdString()));
            }
            using Point = Caver::Proto::Vector2;
            proto::Writer point, fields;
            point.write_float_field(Point::kXFieldNumber, position.x());
            point.write_float_field(Point::kYFieldNumber, position.y());
            const auto coordinates = replaceFields(fieldValue(payload, Object::kPositionFieldNumber),
                {Point::kXFieldNumber, Point::kYFieldNumber}, point.to_string());
            fields.write_string_field(Object::kIdentifierFieldNumber, unique.toStdString());
            fields.write_bytes_field(Object::kPositionFieldNumber, coordinates);
            fields.write_float_field(Object::kDepthFieldNumber, position.z());
            objects += packet(Scene::kObjectFieldNumber, replaceFields(payload,
                {Object::kIdentifierFieldNumber, Object::kPositionFieldNumber, Object::kDepthFieldNumber},
                fields.to_string()));
        });
        addedCount = row;
        return (addedTemplates.empty() ? scene : mergeLibrary(scene, addedTemplates)) +
               QByteArray::fromStdString(objects);
    } catch (const std::exception&) {
        return {};
    }
}

QByteArray removeObjects(const QByteArray& scene, const QList<int>& indices) {
    using Scene = Caver::Proto::Scene;
    using Object = Caver::Proto::SceneObject;
    using Group = Caver::Proto::SceneObjectGroup;
    const QSet<int> selected(indices.begin(), indices.end());
    if (selected.isEmpty()) return {};
    try {
        int row = 0;
        QSet<QString> removedNames, retainedNames;
        visit(view(scene), [&](const auto& field, auto) {
            if (field.field_number != Scene::kObjectFieldNumber || field.wire_type != proto::WIRE_LEN)
                return;
            auto& names = selected.contains(row++) ? removedNames : retainedNames;
            names.insert(QString::fromStdString(fieldValue(field.bytes_val, Object::kIdentifierFieldNumber)));
        });
        removedNames.subtract(retainedNames);
        removedNames.remove(QString());
        row = 0;
        std::string remaining;
        visit(view(scene), [&](const auto& field, auto wire) {
            if (field.field_number == Scene::kObjectFieldNumber && field.wire_type == proto::WIRE_LEN &&
                selected.contains(row++))
                return;
            if (field.field_number == Scene::kGroupFieldNumber && field.wire_type == proto::WIRE_LEN &&
                !removedNames.isEmpty()) {
                std::string group;
                visit(field.bytes_val, [&](const auto& member, auto memberWire) {
                    if (member.field_number != Group::kObjectIdentifierFieldNumber ||
                        member.wire_type != proto::WIRE_LEN ||
                        !removedNames.contains(QString::fromStdString(member.bytes_val)))
                        group.append(memberWire);
                });
                remaining += packet(Scene::kGroupFieldNumber, group);
            } else {
                remaining.append(wire);
            }
        });
        return QByteArray(remaining.data(), static_cast<qsizetype>(remaining.size()));
    } catch (const std::exception&) {
        return {};
    }
}

QByteArray addModelCollision(const QByteArray& scene, int index, const QByteArray& sourceTemplate,
                             const QString& newTemplateName) {
    try {
        using Object = Caver::Proto::SceneObject;
        using Template = Caver::Proto::ObjectTemplate;
        const auto name = newTemplateName.toStdString();
        const auto instance = editObject(scene, index, [&](const auto& object) {
            const auto link = packet(Object::kTemplateNameFieldNumber, name);
            return replaceFields(object, {Object::kTemplateNameFieldNumber}, link);
        });
        if (instance.isNull()) return {};

        const auto source = view(sourceTemplate);
        const auto object = fieldValue(source, Template::kObjectFieldNumber);
        const auto local = replaceFields(object, {Object::kIdentifierFieldNumber},
                                         packet(Object::kIdentifierFieldNumber, name));
        proto::Writer fields;
        fields.write_bytes_field(Template::kObjectFieldNumber, local);
        fields.write_varint_field(Template::kStaticModelCollisionFieldNumber, 1);
        const auto localized = replaceFields(source, {Template::kObjectFieldNumber,
                                              Template::kStaticModelCollisionFieldNumber}, fields.to_string());
        return mergeLibrary(instance, packet(Caver::Proto::ObjectLibrary::kTemplateFieldNumber, localized));
    } catch (const std::exception&) {
        return {};
    }
}

QByteArray setModelRotation(const QByteArray& scene, int index, float x, float y) {
    try {
        return editObject(scene, index, [&](const auto& object) {
            const auto model = componentAt(object, 101);
            if (model.payload.empty()) return std::string();
            proto::Writer fields;
            fields.write_float_field(4, x);
            fields.write_float_field(2, y);
            return patchComponent(object, 101, model.id, [&](const auto& payload) {
                return replaceFields(payload, {2, 4}, fields.to_string());
            });
        });
    } catch (const std::exception&) {
        return {};
    }
}

namespace {

std::string effectiveTerrainObject(std::string_view object, const QList<QByteArray>& inherited) {
    QSet<unsigned int> localIds;
    visit(object, [&](const auto& field, auto) {
        if (field.field_number == 3 && field.wire_type == proto::WIRE_LEN)
            localIds.insert(number(field.bytes_val, 2, 0));
    });
    std::string effective(object);
    for (const auto& source : inherited) {
        const auto id = number(view(source), 2, 0);
        if (id > 0 && !localIds.contains(id))
            effective += packet(3, source.toStdString());
    }
    return effective;
}

} // namespace

TerrainOutline terrainOutline(const QByteArray& scene, int index, const QList<QByteArray>& inherited,
                              const QSet<int>& overrides) {
    TerrainOutline outline;
    static_assert(static_cast<int>(boulderx::GroundGenerator::Boulder) == rubymeta::GenBoulder &&
                  static_cast<int>(boulderx::GroundGenerator::BoulderX) == rubymeta::GenZenith &&
                  static_cast<int>(boulderx::GroundGenerator::Zypher) == rubymeta::GenZypher,
                  "The terrain generator picker and scene metadata must use the same values.");
    outline.generator = static_cast<int>(boulderx::ground_generator());
    try {
        const auto local = objectAt(view(scene), index);
        const auto object = effectiveTerrainObject(local, inherited);
        const auto bake = componentAt(object, 112);
        const auto polygon = componentAt(object, 110, number(bake.payload, 1, 0));
        const auto mesh = componentAt(object, 111, number(bake.payload, 2, 0));
        if (bake.payload.empty() || polygon.payload.empty() || mesh.payload.empty())
            return {};
        outline.source = QByteArray::fromStdString(object);

        outline.bakedMesh = QByteArray::fromStdString(packet(111, mesh.payload));
        const auto origin = [&](int tag, unsigned int id) {
            if (componentAt(local, tag, id).payload.empty()) return QStringLiteral("Inherited");
            return overrides.contains(id) ? QStringLiteral("Override") : QStringLiteral("Local");
        };
        outline.recipe << QStringLiteral("Outline #%1 · %2").arg(polygon.id).arg(origin(110, polygon.id))
                       << QStringLiteral("Generator #%1 · %2").arg(bake.id).arg(origin(112, bake.id))
                       << QStringLiteral("Mesh #%1 · %2").arg(mesh.id).arg(origin(111, mesh.id));
        const double width = number(bake.payload, 8, 100);
        const bool rounded = number(bake.payload, 7, 0) == 1;
        Caver::Proto::GroundMeshGeneratorComponent recipe;
        recipe.ParseFromString(bake.payload);
        outline.recipe << QStringLiteral("%1 · width %2 · seed %3 · noise %4")
                              .arg(rounded ? QStringLiteral("Rounded hat") : QStringLiteral("Plain"))
                              .arg(width).arg(recipe.random_seed()).arg(recipe.horiz_noise());
        if (rounded) {
            const auto offset = number(bake.payload, 11, number(bake.payload, 10, 0));
            outline.recipe << QStringLiteral("Hat height %1 · effective width offset %2")
                                  .arg(number(bake.payload, 9, 0)).arg(offset);
        }
        for (const auto& [outlet, label] : {std::pair{3, "Front"}, std::pair{4, "Surface"}}) {
            const unsigned int id = number(bake.payload, outlet, 0);
            if (!id) {
                outline.recipe << QStringLiteral("%1 · no texture mapping").arg(QString::fromLatin1(label));
                continue;
            }
            const auto mapping = componentAt(object, 113, id);
            if (mapping.payload.empty()) {
                outline.diagnostics << QStringLiteral("%1 mapping #%2 could not be resolved.")
                                           .arg(QString::fromLatin1(label)).arg(id);
                continue;
            }
            const auto offset = fieldValue(mapping.payload, 3);
            const auto name = fieldValue(mapping.payload, 1);
            outline.recipe << QStringLiteral("%1 · %2 · %3\nScale %4 · offset (%5, %6)")
                                  .arg(QString::fromLatin1(label), QString::fromStdString(name), origin(113, id))
                                  .arg(number(mapping.payload, 2, 250)).arg(number(offset, 1, 0))
                                  .arg(number(offset, 2, 0));
        }
        outline.collides = number(polygon.payload, 3, 1) != 0;
        outline.recipe << QStringLiteral("2D collision %1 · depth %2 to %3 · friction %4")
                              .arg(outline.collides ? QStringLiteral("on") : QStringLiteral("off"))
                              .arg(number(polygon.payload, 4, -50)).arg(number(polygon.payload, 5, 50))
                              .arg(number(polygon.payload, 7, 1));

        const float halfWidth = width / 2;
        rubymeta::RubyMeshMeta meta;
        if (rubymeta::unpack_rubymesh_meta(fieldValue(polygon.payload, rubymeta::kTagMeta), meta)) {
            if (meta.generator <= rubymeta::GenZypher) outline.generator = meta.generator;
            outline.nativeCaver = meta.editor_source == rubymeta::SourceCaver &&
                                  meta.generator == rubymeta::GenZenith;
            if (!outline.nativeCaver && !meta.baseline_points.empty()) {
                for (std::size_t i = 0; i < meta.baseline_points.size(); ++i) {
                    const auto& point = meta.baseline_points[i];
                    outline.vertices.append({{point.x, point.y}, meta.front_z.empty() ? halfWidth : meta.front_z[i],
                                                                 meta.back_z.empty() ? -halfWidth : meta.back_z[i]});
                }
                return outline;
            }
        }
        auto nested = fieldValue(polygon.payload, 2);
        if (nested.empty()) {
            visit(object, [&](const auto& field, auto) {
                if (field.field_number == 3 && field.wire_type == proto::WIRE_LEN &&
                    number(field.bytes_val, 2, 0) == polygon.id && !fieldValue(field.bytes_val, 110).empty())
                    nested = fieldValue(fieldValue(field.bytes_val, 120), 3);
            });
        }
        const auto& source = nested.empty() ? polygon.payload : nested;
        visit(source, [&](const auto& field, auto) {
            if (field.field_number == 1 && field.wire_type == proto::WIRE_LEN)
                outline.vertices.append({{number(field.bytes_val, 1, 0), number(field.bytes_val, 2, 0)},
                                         halfWidth, -halfWidth});
        });
    } catch (const std::exception&) {
        return {};
    }
    return outline;
}

namespace {

struct NativeTerrainMapping {
    boost::intrusive_ptr<Caver::Texture> texture;
    Caver::TextureMapping mapping{nullptr, 250.0f, {0, 0}};

    bool load(const Caver::Proto::TextureMappingComponent& settings) {
        if (settings.has_scale()) mapping.m_field8 = settings.scale();
        mapping.m_field12 = {settings.offset().x(), settings.offset().y()};
        if (!std::isfinite(mapping.m_field8) || !std::isfinite(mapping.m_field12.x) ||
            !std::isfinite(mapping.m_field12.y)) return false;
        if (!settings.texture_name().empty()) {
            texture = Caver::TextureLibrary::sharedLibrary()->TextureForName(settings.texture_name(), false);
            mapping.m_texture = texture.get();
        }
        return true;
    }
};

bool buildCaverTerrain(const QList<QPointF>& outline, const Caver::Proto::Component& recipe,
                       const Caver::Proto::TextureMappingComponent& frontSettings,
                       const Caver::Proto::TextureMappingComponent& surfaceSettings,
                       Caver::Proto::Component& polygonMessage,
                       Caver::Proto::Component& meshMessage, QString& error) {
    using namespace Caver;
    std::vector<std::pair<double, double>> points;
    double twiceArea = 0;
    for (qsizetype i = 0; i < outline.size(); ++i) {
        const auto a = outline[i];
        const auto b = outline[(i + 1) % outline.size()];
        if (std::abs(a.x()) > 1.0e8 || std::abs(a.y()) > 1.0e8) {
            error = QStringLiteral("The outline coordinates exceed the supported range.");
            return false;
        }
        points.emplace_back(float(a.x()), float(a.y()));
        twiceArea += a.x() * b.y() - b.x() * a.y();
    }
    if (twiceArea < 0) std::reverse(points.begin() + 1, points.end());
    QList<QPointF> engineOutline;
    for (const auto& [x, y] : points) engineOutline.append(QPointF(x, y));
    if (!validOutline(engineOutline)) {
        error = QStringLiteral("Some outline corners overlap at Caver's coordinate precision.");
        return false;
    }
    std::vector<unsigned short> triangles;
    if (!boulderx::triangulate(points, triangles) || triangles.size() != (points.size() - 2) * 3) {
        error = QStringLiteral("The outline could not be triangulated. Check for overlapping edges and duplicate vertices.");
        return false;
    }

    GroundMeshGeneratorComponent generator;
    generator.LoadFromProtobufMessage(recipe);
    if (!std::isfinite(generator.m_surfaceWidth) || generator.m_surfaceWidth <= 0 ||
        !std::isfinite(generator.m_horizNoise) || !std::isfinite(generator.m_hatHeight) ||
        !std::isfinite(generator.m_hatWidthOffset1) || !std::isfinite(generator.m_hatWidthOffset2)) {
        error = QStringLiteral("Caver needs a positive surface width and finite profile fields.");
        return false;
    }
    NativeTerrainMapping front;
    NativeTerrainMapping surface;
    if (!front.load(frontSettings) || !surface.load(surfaceSettings)) {
        error = QStringLiteral("Texture mapping scale and offsets must be finite.");
        return false;
    }

    std::vector<Vector2> polygonPoints;
    polygonPoints.reserve(points.size());
    for (const auto& [x, y] : points) polygonPoints.push_back({float(x), float(y)});
    GroundPolygonComponent polygon;
    polygon.SetPolygon(Polygon(int(polygonPoints.size()), polygonPoints.data(), true));
    GroundMeshComponent mesh;
    generator.BakeEditorMesh(polygon, mesh, &front.mapping, &surface.mapping, triangles.data());
    polygon.SaveToProtobufMessage(&polygonMessage);
    mesh.SaveToProtobufMessage(&meshMessage);
    auto* baked = meshMessage.MutableExtension(Proto::GroundMeshComponent::extension);
    if (baked->front_mesh_size() == 0 || baked->front_mesh(0).num_vertices() == 0) {
        error = QStringLiteral("Caver did not produce a front mesh for this outline.");
        return false;
    }
    const auto retainMissingTextureName = [](Proto::Mesh* part, const std::string& name) {
        if (!name.empty() && part->material().texture().name().empty())
            part->mutable_material()->mutable_texture()->set_name(name);
    };
    for (int i = 0; i < baked->front_mesh_size(); ++i)
        retainMissingTextureName(baked->mutable_front_mesh(i), frontSettings.texture_name());
    for (int i = 0; i < baked->surface_mesh_size(); ++i) {
        const bool hatGap = generator.m_meshType == GroundMeshGeneratorComponent::MeshTypeRoundedHat && i > 0;
        retainMissingTextureName(baked->mutable_surface_mesh(i),
                                 hatGap ? frontSettings.texture_name() : surfaceSettings.texture_name());
    }
    return true;
}

} // namespace

QByteArray createCaverTerrain(const QList<QPointF>& outline, const QString& name, float depth,
                              const QString& frontTexture, const QString& surfaceTexture,
                              const CaverTerrainSettings& settings, QString& error) {
    using namespace Caver::Proto;
    if (!validOutline(outline)) {
        error = QStringLiteral("Use a closed outline with at least three distinct corners and no crossings.");
        return {};
    }
    Scene scene;
    auto* object = scene.add_object();
    object->set_identifier(name.toStdString());
    object->set_depth(depth);
    auto add = [object](const char* className, int id) {
        auto* component = object->add_component();
        component->set_class_name(className);
        component->set_identifier(id);
        return component;
    };
    auto* polygon = add("GroundPolygon", 980);
    auto* mesh = add("GroundMesh", 981);
    auto* generator = add("GroundMeshGenerator", 982);
    auto* recipe = generator->MutableExtension(GroundMeshGeneratorComponent::extension);
    recipe->set_ground_polygon_id(980);
    recipe->set_target_mesh_id(981);
    recipe->set_front_texture_mapping_id(983);
    recipe->set_surface_texture_mapping_id(984);
    recipe->set_mesh_type(settings.roundedHat ? GroundMeshGeneratorComponent::MESH_TYPE_ROUNDED_HAT
                                             : GroundMeshGeneratorComponent::MESH_TYPE_PLAIN);
    recipe->set_random_seed(settings.seed);
    recipe->set_surface_width(settings.width);
    recipe->set_horiz_noise(settings.noise);
    recipe->set_hat_height(settings.hatHeight);
    recipe->set_hat_width_offset1(settings.hatWidth);
    auto* front = add("TextureMapping", 983)->MutableExtension(TextureMappingComponent::extension);
    front->set_texture_name(frontTexture.toStdString());
    front->set_scale(settings.frontScale);
    auto* surface = add("TextureMapping", 984)->MutableExtension(TextureMappingComponent::extension);
    surface->set_texture_name(surfaceTexture.toStdString());
    surface->set_scale(settings.surfaceScale);
    Caver::Proto::Component outlineMessage;
    Caver::Proto::Component meshMessage;
    if (!buildCaverTerrain(outline, *generator, *front, *surface, outlineMessage, meshMessage, error)) return {};
    auto* ground = polygon->MutableExtension(GroundPolygonComponent::extension);
    ground->CopyFrom(outlineMessage.GetExtension(GroundPolygonComponent::extension));
    mesh->MutableExtension(GroundMeshComponent::extension)->CopyFrom(meshMessage.GetExtension(GroundMeshComponent::extension));
    object->mutable_local_aabb()->CopyFrom(mesh->GetExtension(GroundMeshComponent::extension).local_aabb());
    auto* shape = add("CollisionShape", 985);
    shape->set_parent_component_identifier(980);
    shape->MutableExtension(ShapeComponent::extension)->mutable_polygon()->CopyFrom(ground->polygon());
    auto* collision = shape->MutableExtension(CollisionShapeComponent::extension);
    collision->set_is_ground(true);
    collision->set_min_depth(ground->min_depth());
    collision->set_max_depth(ground->max_depth());

    rubymeta::RubyMeshMeta meta;
    meta.generator = rubymeta::GenZenith;
    meta.editor_source = rubymeta::SourceCaver;
    meta.random_seed = settings.seed;
    meta.horiz_noise = settings.noise;
    meta.mesh_type = settings.roundedHat;
    meta.texture_scale = settings.frontScale;
    for (const auto& point : outline) meta.baseline_points.push_back({point.x(), point.y()});
    // Preserve the selector in old Ruby builds as well as the native component fields.
    proto::Writer groundWire;
    groundWire.write_bytes_field(rubymeta::kTagMeta, rubymeta::pack_rubymesh_meta(meta));
    const auto objectWire = patchComponent(object->SerializeAsString(), 110, 980,
        [&](auto payload) { return std::string(payload) + groundWire.to_string(); });
    return QByteArray::fromStdString(packet(1, objectWire));
}

static QByteArray bakeTerrain(std::string_view object, const QList<TerrainVertex>& vertices,
                              int generator, QString& error, bool preview) {
    QList<QPointF> points;
    for (const auto& vertex : vertices)
        points.append(vertex.position);
    if (!validOutline(points)) {
        error = QStringLiteral("Use a closed outline with at least three distinct corners and no crossings.");
        return {};
    }
    try {
        const auto bake = componentAt(object, 112);
        const auto polygon = componentAt(object, 110, number(bake.payload, 1, 0));
        const auto mesh = componentAt(object, 111, number(bake.payload, 2, 0));
        if (polygon.payload.empty() || mesh.payload.empty() || bake.payload.empty()) {
            error = QStringLiteral("This object needs an authored ground outline, ground mesh and generator.");
            return {};
        }

        boulder::GroundMesh ground;
        boulderx::Params zenith;
        zenith.mesh_type = number(bake.payload, 7, zenith.mesh_type);
        zenith.surface_width = ground.surface_width = number(bake.payload, 8, ground.surface_width);
        zenith.hat_height = ground.hat_height = number(bake.payload, 9, ground.hat_height);
        zenith.hat_width_offset_1 = ground.hat_width_offset_1 = number(bake.payload, 10, ground.hat_width_offset_1);
        zenith.hat_width_offset_2 = ground.hat_width_offset_2 = number(bake.payload, 11, ground.hat_width_offset_2);
        Caver::Proto::GroundMeshGeneratorComponent recipe;
        if (recipe.ParseFromString(bake.payload) && recipe.has_random_seed())
            zenith.random_seed = ground.random_seed = static_cast<uint32_t>(recipe.random_seed());
        zenith.horiz_noise = number(bake.payload, 6, 0);
        ground.min_depth = number(polygon.payload, 4, -zenith.surface_width / 2);
        ground.max_depth = number(polygon.payload, 5, zenith.surface_width / 2);
        const auto surface = componentAt(object, 113, number(bake.payload, 4, 0));
        const auto front = componentAt(object, 113, number(bake.payload, 3, 0));
        if (generator == rubymeta::GenZenith &&
            ((number(bake.payload, 3, 0) && front.payload.empty()) ||
             (number(bake.payload, 4, 0) && surface.payload.empty()))) {
            error = QStringLiteral("Resolve the terrain's linked texture mappings before baking.");
            return {};
        }
        const auto surfaceTex = fieldValue(surface.payload, 1), frontTex = fieldValue(front.payload, 1);
        if (!surfaceTex.empty()) ground.top_texture = surfaceTex;
        if (!frontTex.empty()) ground.bottom_texture = frontTex;
        zenith.surface_texture = ground.top_texture;
        zenith.front_texture = ground.bottom_texture;
        zenith.surface_scale = number(surface.payload, 2, 200);
        zenith.front_scale = ground.texture_scale = number(front.payload, 2, 250);
        const auto surfaceOffset = fieldValue(surface.payload, 3), frontOffset = fieldValue(front.payload, 3);
        zenith.surface_offset_x = number(surfaceOffset, 1, 0);
        zenith.surface_offset_y = number(surfaceOffset, 2, 0);
        zenith.front_offset_x = number(frontOffset, 1, 0);
        zenith.front_offset_y = number(frontOffset, 2, 0);

        const auto name = fieldValue(object, 2);
        std::vector<zypher::TerrainNode> zypherNodes;
        rubymeta::RubyMeshMeta meta;
        const bool hasMeta = rubymeta::unpack_rubymesh_meta(fieldValue(polygon.payload, rubymeta::kTagMeta), meta);
        auto look = tools::zypher_look::load();
        if (hasMeta) {
            look.hat = zypher::hat_style_from_id(meta.hat_style);
            look.top = zypher::top_style_from_id(meta.top_style);
            look.frequency = meta.top_frequency;
            look.depth = meta.top_depth;
            look.min_collision_radius = meta.top_min_collision;
        }
        meta.generator = generator;
        meta.editor_source = generator == rubymeta::GenZenith
            ? rubymeta::SourceCaver : rubymeta::SourceRubyGG;
        meta.hat_style = zypher::hat_style_id(look.hat);
        meta.top_style = zypher::top_style_id(look.top);
        meta.top_frequency = look.frequency;
        meta.top_depth = look.depth;
        meta.top_min_collision = look.min_collision_radius;
        meta.random_seed = zenith.random_seed;
        meta.horiz_noise = zenith.horiz_noise;
        meta.mesh_type = zenith.mesh_type;
        meta.texture_scale = ground.texture_scale;
        meta.baseline_points.clear();
        meta.front_z.clear();
        meta.back_z.clear();
        if (generator == rubymeta::GenZenith &&
            std::any_of(vertices.begin(), vertices.end(), [&](const auto& vertex) {
                return std::abs(vertex.frontDepth - vertices.front().frontDepth) > 0.001f ||
                       std::abs(vertex.backDepth - vertices.front().backDepth) > 0.001f;
            })) {
            error = QStringLiteral("This outline has per-vertex Z. Flatten Z before using Caver, or choose Zypher.");
            return {};
        }
        for (const auto& vertex : vertices) {
            const auto point = vertex.position;
            ground.polygon.push_back({point.x(), point.y()});
            meta.baseline_points.push_back(ground.polygon.back());
            if (generator != rubymeta::GenZenith) {
                meta.front_z.push_back(vertex.frontDepth);
                meta.back_z.push_back(vertex.backDepth);
            }
            zypher::TerrainNode node;
            node.x = point.x();
            node.y = point.y();
            node.front_depth = vertex.frontDepth;
            node.back_depth = vertex.backDepth;
            node.height = zenith.surface_width;
            zypherNodes.push_back(node);
        }

        std::string generated;
        if (generator == rubymeta::GenZypher) {
            zypher::TerrainParams params;
            tools::zypher_look::apply(params, look);
            params.surface_tex = ground.top_texture;
            params.cliff_tex = ground.bottom_texture;
            params.surface_width = ground.surface_width;
            params.hat_height = ground.hat_height;
            params.hat_width = ground.hat_width_offset_1 + ground.hat_width_offset_2;
            params.surface_texture_scale = zenith.surface_scale;
            params.front_texture_scale = zenith.front_scale;
            params.surface_offset_x = zenith.surface_offset_x;
            params.surface_offset_y = zenith.surface_offset_y;
            params.front_offset_x = zenith.front_offset_x;
            params.front_offset_y = zenith.front_offset_y;
            params.rear_closure = true;
            generated = zypher::generate_terrain_object(zypherNodes, params, name);
            if (generated.empty()) error = QString::fromStdString(zypher::last_decline_reason());
        } else if (generator == rubymeta::GenZenith) {
            Caver::Proto::Component generator;
            Caver::Proto::TextureMappingComponent frontSettings, surfaceSettings;
            Caver::Proto::Scene nativeScene;
            auto* result = nativeScene.add_object();
            auto* polygonMessage = result->add_component();
            auto* meshMessage = result->add_component();
            if (!generator.MutableExtension(Caver::Proto::GroundMeshGeneratorComponent::extension)
                    ->ParseFromArray(bake.payload.data(), int(bake.payload.size())) ||
                !frontSettings.ParseFromArray(front.payload.data(), int(front.payload.size())) ||
                !surfaceSettings.ParseFromArray(surface.payload.data(), int(surface.payload.size()))) {
                error = QStringLiteral("Could not read the native terrain recipe.");
                return {};
            }
            if (!buildCaverTerrain(points, generator, frontSettings, surfaceSettings,
                                   *polygonMessage, *meshMessage, error)) return {};
            generated = nativeScene.SerializeAsString();
        } else {
            generated = boulder::generate_ground_mesh_object(boulder::serialize_swdm(ground), name, 0);
            if (generated.empty()) error = QString::fromStdString(boulder::last_parse_error());
        }

        const auto fresh = objectAt(generated, 0);
        const auto newMesh = componentAt(fresh, 111);
        const auto newPolygon = componentAt(fresh, 110);
        if (newMesh.payload.empty() || newPolygon.payload.empty()) {
            if (error.isEmpty()) error = QStringLiteral("The selected generator could not bake this outline.");
            return {};
        }
        if (preview) {
            proto::Writer component;
            component.write_varint_field(2, mesh.id);
            component.write_bytes_field(111, newMesh.payload);
            return QByteArray::fromStdString(component.to_string());
        }
        auto rebuilt = patchComponent(object, 110, polygon.id, [&](const auto& payload) {
            std::string fields = packet(rubymeta::kTagMeta, rubymeta::pack_rubymesh_meta(meta));
            visit(newPolygon.payload, [&](const auto& f, auto wire) {
                if (f.field_number == 1 || f.field_number == 2 ||
                    (generator == rubymeta::GenZenith && (f.field_number == 4 || f.field_number == 5)))
                    fields.append(wire);
            });
            return generator == rubymeta::GenZenith
                ? replaceFields(payload, {1, 2, 4, 5, rubymeta::kTagMeta}, fields)
                : replaceFields(payload, {1, 2, rubymeta::kTagMeta}, fields);
        });
        // Ground authoring tools also emit a sibling collision shape parented
        // to the outline. Keep its polygon in sync without changing behavior
        // encoded in the CollisionShape extension or other shapes.
        const auto collisionPolygon = fieldValue(newPolygon.payload, 2);
        if (polygon.id && !collisionPolygon.empty()) {
            std::string patched;
            visit(rebuilt, [&](const auto& field, auto wire) {
                if (field.field_number == 3 && field.wire_type == proto::WIRE_LEN &&
                    number(field.bytes_val, 4, 0) == polygon.id && !fieldValue(field.bytes_val, 121).empty()) {
                    const auto shape = fieldValue(field.bytes_val, 120);
                    if (!fieldValue(shape, 3).empty()) {
                        std::string component = replaceFields(field.bytes_val, {120}, packet(120,
                            replaceFields(shape, {3}, packet(3, collisionPolygon))));
                        const auto collision = fieldValue(component, 121);
                        if (generator == rubymeta::GenZenith &&
                            number(collision, 6, 0) == number(polygon.payload, 4, 0) &&
                            number(collision, 7, 0) == number(polygon.payload, 5, 0)) {
                            proto::Writer depth;
                            depth.write_float_field(6, number(newPolygon.payload, 4, 0));
                            depth.write_float_field(7, number(newPolygon.payload, 5, 0));
                            component = replaceFields(component, {121}, packet(121,
                                replaceFields(collision, {6, 7}, depth.to_string())));
                        }
                        patched += packet(3, component);
                        return;
                    }
                }
                patched.append(wire);
            });
            rebuilt = std::move(patched);
        }
        rebuilt = patchComponent(rebuilt, 111, mesh.id, [&](const auto& payload) {
            std::string fields;
            visit(newMesh.payload, [&](const auto& f, auto wire) {
                if (f.field_number >= 4 && f.field_number <= 9) fields.append(wire);
            });
            return replaceFields(payload, {4, 5, 6, 7, 8, 9}, fields);
        });
        const auto bounds = fieldValue(newMesh.payload, 7);
        if (!bounds.empty()) rebuilt = replaceFields(rebuilt, {8}, packet(8, bounds));
        return QByteArray::fromStdString(rebuilt);
    } catch (const std::exception& e) {
        error = QString::fromUtf8(e.what());
        return {};
    }
}

QByteArray previewTerrain(const QByteArray& source, const QList<TerrainVertex>& vertices, int generator,
                          QString* error) {
    QString discardedError;
    return bakeTerrain(view(source), vertices, generator, error ? *error : discardedError, true);
}

QByteArray regenerateTerrain(const QByteArray& scene, int index, const QList<TerrainVertex>& vertices,
                             int generator, QString& error, const QList<QByteArray>& inherited) {
    try {
        return editObject(scene, index, [&](const auto& object) {
            const auto effective = effectiveTerrainObject(object, inherited);
            const auto baked = bakeTerrain(effective, vertices, generator, error, false);
            if (baked.isEmpty() || inherited.isEmpty()) return baked.toStdString();

            const auto local = serializedComponents(QByteArray::fromStdString(object));
            const auto original = serializedComponents(QByteArray::fromStdString(effective));
            const auto changed = serializedComponents(baked);
            if (changed.size() != original.size()) return std::string();
            QSet<unsigned int> overrides;
            for (qsizetype i = local.size(); i < changed.size(); ++i) {
                if (changed[i] != original[i])
                    overrides.insert(number(view(changed[i]), 2, 0));
            }
            // The engine only inherits a child while its parent is inherited.
            // Preserve active dependent components when materializing either end.
            bool expanded = true;
            while (expanded) {
                expanded = false;
                for (qsizetype i = local.size(); i < changed.size(); ++i) {
                    const unsigned int id = number(view(changed[i]), 2, 0);
                    const unsigned int parent = number(view(changed[i]), 4, 0);
                    if (!id || !parent || overrides.contains(id) == overrides.contains(parent)) continue;
                    overrides.insert(id);
                    overrides.insert(parent);
                    expanded = true;
                }
            }
            std::string components;
            for (qsizetype i = 0; i < changed.size(); ++i) {
                if (i < local.size() || overrides.contains(number(view(changed[i]), 2, 0)))
                    components += packet(3, changed[i].toStdString());
            }
            return replaceFields(view(baked), {3}, components);
        });
    } catch (const std::exception& e) {
        error = QString::fromUtf8(e.what());
        return {};
    }
}

namespace {

bool endsWithCo(const std::string& name) {
    return name.size() >= 3 && name.compare(name.size() - 3, 3, "_co") == 0;
}

bool objectHasJoltMarker(const Caver::Proto::SceneObject& obj) {
    if (obj.has_template_name() && endsWithCo(obj.template_name()))
        return true;
    for (int i = 0; i < obj.component_size(); ++i) {
        const auto& comp = obj.component(i);
        const auto& cls = comp.class_name();
        if (cls == "Body3D" || cls == "Body3DComponent" ||
            cls == "WorldMesh" || cls == "WorldMeshComponent" ||
            cls == "CharController3D" || cls == "CharController3DComponent" ||
            cls == "MonsterAI3D" || cls == "MonsterAI3DConfig") {
            return true;
        }
    }
    return false;
}

} // namespace

int sceneType(const QByteArray& scene) {
    Caver::Proto::Scene msg;
    if (!msg.ParseFromArray(scene.constData(), scene.size()))
        return 0;
    return msg.has_scene_type() ? static_cast<int>(msg.scene_type()) : 0;
}

bool hasExplicitSceneType(const QByteArray& scene) {
    Caver::Proto::Scene msg;
    if (!msg.ParseFromArray(scene.constData(), scene.size()))
        return false;
    return msg.has_scene_type();
}

QByteArray setSceneType(const QByteArray& scene, int sceneType) {
    Caver::Proto::Scene msg;
    if (!msg.ParseFromArray(scene.constData(), scene.size()))
        return {};
    if (sceneType == 0) {
        msg.clear_scene_type();
    } else {
        msg.set_scene_type(static_cast<Caver::Proto::SceneType>(sceneType));
    }
    const std::string encoded = msg.SerializeAsString();
    return QByteArray(encoded.data(), static_cast<int>(encoded.size()));
}

bool hasLegacyJoltCollision(const QByteArray& scene) {
    Caver::Proto::Scene msg;
    if (!msg.ParseFromArray(scene.constData(), scene.size()))
        return false;
    for (int i = 0; i < msg.object_size(); ++i) {
        if (objectHasJoltMarker(msg.object(i)))
            return true;
    }
    if (msg.has_object_library()) {
        const auto& lib = msg.object_library();
        for (int i = 0; i < lib.template__size(); ++i) {
            const auto& tmpl = lib.template_(i);
            if (tmpl.has_object()) {
                if (endsWithCo(tmpl.object().identifier()) || objectHasJoltMarker(tmpl.object()))
                    return true;
            }
        }
    }
    return false;
}

QByteArray autoUpgradeLegacyJoltScene(const QByteArray& scene, bool* upgraded) {
    if (upgraded) *upgraded = false;
    if (scene.isEmpty() || hasExplicitSceneType(scene))
        return scene;
    if (!hasLegacyJoltCollision(scene))
        return scene;
    QByteArray result = setSceneType(scene, static_cast<int>(Caver::Proto::SCENE_3D));
    if (result.isEmpty())
        return scene;
    if (upgraded) *upgraded = true;
    return result;
}

}
