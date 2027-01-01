#pragma once

#include <QString>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

namespace Caver {
class RenderingContext;
class SceneObject;
namespace Editor {
class EditorSession;
}
namespace Proto {
class SceneObject;
}
} // namespace Caver

namespace ruby::android::recaver_bridge {

/// Lighting mode helpers backed by Caver::Editor::ViewportLighting:
///   0 = Pro Vanilla, 1 = Full Bright, 2 = Studio Lighting
int clampLightingMode(int mode);
QString lightingModeName(int mode);
QVariantList lightingModeCatalog();

/// Full catalog of Ruby GX / ReCaver SceneObjectRole icons, labels, RGB colors,
/// and unit-square vector stroke segments from Caver::Editor::DrawSceneObjectRole.
QVariantList roleIconCatalog();

/// Classify a live ReCaver SceneObject or protobuf SceneObject into role/category/icon metadata.
QVariantMap classifySceneObject(const Caver::SceneObject* object);
QVariantMap classifyProtoObject(const Caver::Proto::SceneObject& object);

/// Walk the live EditorSession scene graph and return rich node descriptors.
QVariantList inspectSceneNodes(const Caver::Editor::EditorSession& session);

/// Return every component attached to `objectIndex`, including all IBindable
/// properties decoded through ValueForBindedProperty() for all 11 BindingValueTypes.
QVariantList inspectObjectComponents(const Caver::Editor::EditorSession& session, int objectIndex);

/// Write a live IBindable property on a component via SetValueForBindedProperty().
bool setObjectComponentProperty(Caver::Editor::EditorSession& session,
                                int objectIndex,
                                int componentIndex,
                                int propertyId,
                                const QVariant& value,
                                QString* error = nullptr);

/// Live GroundPolygonComponent / GroundMeshGeneratorComponent / TextureMappingComponent helpers.
bool isGroundObject(const Caver::Editor::EditorSession& session, int objectIndex);
QVariantList readGroundPolygonNodes(const Caver::Editor::EditorSession& session, int objectIndex);
bool setGroundPolygonNode(Caver::Editor::EditorSession& session, int objectIndex,
                          int vertexIndex, float x, float y);
bool insertGroundPolygonNode(Caver::Editor::EditorSession& session, int objectIndex,
                             int edgeIndex, float x, float y);
bool removeGroundPolygonNode(Caver::Editor::EditorSession& session, int objectIndex,
                             int vertexIndex);
QVariantMap readGroundTextures(const Caver::Editor::EditorSession& session, int objectIndex);
bool applyGroundTextures(Caver::Editor::EditorSession& session, int objectIndex,
                         const QString& topTexture, const QString& frontTexture,
                         float textureScale);

/// Live WaterMeshComponent helpers.
bool isWaterObject(const Caver::Editor::EditorSession& session, int objectIndex);
QVariantMap readWaterProperties(const Caver::Editor::EditorSession& session, int objectIndex);
bool applyWaterProperties(Caver::Editor::EditorSession& session, int objectIndex,
                          const QVariantMap& props, QString* error = nullptr);

/// Engine & Vulkan diagnostics snapshot (zero mock values).
QVariantMap engineDiagnostics(const Caver::Editor::EditorSession& session,
                              Caver::RenderingContext* context,
                              bool vulkanActive,
                              int lightingMode);

} // namespace ruby::android::recaver_bridge
