#include "native_scene_tools.h"

#include "caver/proto/Scene.pb.h"

#include "platform/protobuf_reader.h"
#include "ruby/tools/zypher_look.h"
#include "tools/boulder.h"
#include "tools/boulderx.h"
#include "tools/rubymesh_meta.h"
#include "tools/scene_loader.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <string_view>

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
            if (!replacements.empty()) {
                bytes += packet(1, replacements);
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

QByteArray serializedTemplate(const QByteArray& library, const QString& name) {
    try {
        using Object = Caver::Proto::SceneObject;
        using Template = Caver::Proto::ObjectTemplate;
        const auto key = name.toStdString();
        QByteArray result;
        visit(view(library), [&](const auto& field, auto) {
            if (field.field_number != Caver::Proto::ObjectLibrary::kTemplateFieldNumber ||
                field.wire_type != proto::WIRE_LEN)
                return;
            const auto object = fieldValue(field.bytes_val, Template::kObjectFieldNumber);
            if (fieldValue(object, Object::kIdentifierFieldNumber) == key)
                result = QByteArray::fromStdString(field.bytes_val);
        });
        return result;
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

TerrainOutline terrainOutline(const QByteArray& scene, int index) {
    TerrainOutline outline;
    static_assert(static_cast<int>(boulderx::GroundGenerator::Boulder) == rubymeta::GenBoulder &&
                  static_cast<int>(boulderx::GroundGenerator::BoulderX) == rubymeta::GenZenith &&
                  static_cast<int>(boulderx::GroundGenerator::Zypher) == rubymeta::GenZypher,
                  "The terrain generator picker and scene metadata must use the same values.");
    outline.generator = static_cast<int>(boulderx::ground_generator());
    try {
        const auto object = objectAt(view(scene), index);
        const auto bake = componentAt(object, 112);
        const auto polygon = componentAt(object, 110, number(bake.payload, 1, 0));
        if (bake.payload.empty() || polygon.payload.empty() ||
            componentAt(object, 111, number(bake.payload, 2, 0)).payload.empty())
            return {};
        outline.source = QByteArray::fromStdString(object);
        const float halfWidth = number(bake.payload, 8, 60) / 2;
        rubymeta::RubyMeshMeta meta;
        if (rubymeta::unpack_rubymesh_meta(fieldValue(polygon.payload, rubymeta::kTagMeta), meta) &&
            !meta.baseline_points.empty()) {
            if (meta.generator <= rubymeta::GenZypher) outline.generator = meta.generator;
            for (std::size_t i = 0; i < meta.baseline_points.size(); ++i) {
                const auto& point = meta.baseline_points[i];
                outline.vertices.append({{point.x, point.y}, meta.front_z.empty() ? halfWidth : meta.front_z[i],
                                                             meta.back_z.empty() ? -halfWidth : meta.back_z[i]});
            }
            return outline;
        }
        const auto nested = fieldValue(polygon.payload, 2);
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

// Preview and Apply use the same generator and inputs. Preview only needs
// the render component, so it skips rewriting the object and its collision.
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
        zenith.random_seed = ground.random_seed = number(bake.payload, 5, ground.random_seed);
        zenith.horiz_noise = number(bake.payload, 6, 0);
        ground.min_depth = number(polygon.payload, 4, -zenith.surface_width / 2);
        ground.max_depth = number(polygon.payload, 5, zenith.surface_width / 2);
        const auto surface = componentAt(object, 113, number(bake.payload, 4, 0));
        const auto front = componentAt(object, 113, number(bake.payload, 3, 0));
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
        std::vector<boulderx::Node> nodes;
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
        meta.editor_source = rubymeta::SourceRubyGG;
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
        for (const auto& vertex : vertices) {
            const auto point = vertex.position;
            ground.polygon.push_back({point.x(), point.y()});
            meta.baseline_points.push_back(ground.polygon.back());
            meta.front_z.push_back(vertex.frontDepth);
            meta.back_z.push_back(vertex.backDepth);
            nodes.push_back({point.x(), point.y(), vertex.frontDepth, vertex.backDepth});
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
            generated = boulderx::generate_ground_mesh_object_nodes(nodes, zenith, name, {});
            if (!boulderx::last_decline_reason().empty()) {
                error = QString::fromStdString(boulderx::last_decline_reason());
                return {};
            }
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
                if (f.field_number == 1 || f.field_number == 2) fields.append(wire);
            });
            return replaceFields(payload, {1, 2, rubymeta::kTagMeta}, fields);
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
                        patched += packet(3, replaceFields(field.bytes_val, {120}, packet(120,
                            replaceFields(shape, {3}, packet(3, collisionPolygon)))));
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

QByteArray previewTerrain(const QByteArray& source, const QList<TerrainVertex>& vertices, int generator) {
    QString error;
    return bakeTerrain(view(source), vertices, generator, error, true);
}

QByteArray regenerateTerrain(const QByteArray& scene, int index, const QList<TerrainVertex>& vertices,
                             int generator, QString& error) {
    try {
        return editObject(scene, index, [&](const auto& object) {
            return bakeTerrain(object, vertices, generator, error, false).toStdString();
        });
    } catch (const std::exception& e) {
        error = QString::fromUtf8(e.what());
        return {};
    }
}

}
