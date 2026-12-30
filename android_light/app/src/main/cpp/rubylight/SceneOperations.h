#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace rubylight {

// Qt-free native scene authoring services operating directly on Caver::Proto::Scene
// and Caver::FileRift. Unknown protobuf fields and unsupported components are preserved
// verbatim on every mutation.
namespace SceneOps {

// Creates a valid Caver::Proto::Scene binary payload with a default SpawnPoint
// (and optional ambient/directional lighting for 2.5D/3D visibility).
bool CreateBlankScene(int sceneType, std::string& outBytes, std::string* error = nullptr);

// Returns compact JSON array of SceneObjects in the serialized scene.
std::string ListObjectsJson(const std::string& sceneBytes);

// Returns compact JSON object describing scene metadata (type, bounds, object count, library imports).
std::string SceneMetaJson(const std::string& sceneBytes);

// Updates SceneType enum value (0=ORG, 1=2.5D, 2=3D, 3=2D).
bool SetSceneType(const std::string& sceneBytes, int sceneType,
                  std::string& outBytes, std::string* error = nullptr);

// Creates a new primitive object ("Empty", "SpawnPoint", "Portal", "PointLight",
// "UtilityShape", "ScriptTrigger") at (x, y, z). Returns new object index via outIndex.
bool CreatePrimitive(const std::string& sceneBytes, const std::string& kind,
                     const std::string& name, float x, float y, float z,
                     std::string& outBytes, int* outIndex = nullptr,
                     std::string* error = nullptr);

// Places an instance of a template from an .scl library.
bool PlaceTemplate(const std::string& sceneBytes, const std::string& templateName,
                   const std::string& objectName, float x, float y, float z,
                   std::string& outBytes, int* outIndex = nullptr,
                   std::string* error = nullptr);

// Places a new SceneObject carrying a ModelComponent referencing a .pod/.glb model asset.
bool PlaceModel(const std::string& sceneBytes, const std::string& modelName,
                const std::string& objectName, float x, float y, float z,
                std::string& outBytes, int* outIndex = nullptr,
                std::string* error = nullptr);

// Duplicates object at index with a unique identifier and small positional offset.
bool DuplicateObject(const std::string& sceneBytes, int index,
                     std::string& outBytes, int* outIndex = nullptr,
                     std::string* error = nullptr);

// Removes object at index.
bool DeleteObject(const std::string& sceneBytes, int index,
                  std::string& outBytes, std::string* error = nullptr);

// Renames object identifier (keeps unique within scene).
bool RenameObject(const std::string& sceneBytes, int index, const std::string& newName,
                  std::string& outBytes, std::string* error = nullptr);

// Toggles object hidden flag in serialized scene bytes.
bool SetObjectHidden(const std::string& sceneBytes, int index, bool hidden,
                     std::string& outBytes, std::string* error = nullptr);

// Lists all components on object `index` with FileRift schema fields and Lua hooks as JSON.
std::string ListComponentsJson(const std::string& sceneBytes, int index);

// Lists registered Caver component class names (JSON array of strings).
std::string ListComponentClassesJson();

// Adds a new component created by Caver::FileRift::NewComponent with a unique identifier.
bool AddComponent(const std::string& sceneBytes, int objIndex, const std::string& className,
                  std::string& outBytes, std::string* error = nullptr);

// Removes component at local index `compIndex` from object `objIndex`.
bool RemoveComponent(const std::string& sceneBytes, int objIndex, int compIndex,
                     std::string& outBytes, std::string* error = nullptr);

// Sets (or clears when value is null) one schema field on component `compIndex`.
bool SetComponentField(const std::string& sceneBytes, int objIndex, int compIndex,
                       const std::vector<int>& path, const std::string* value,
                       bool plainText, std::string& outBytes, std::string* error = nullptr);

// Updates or clears a Lua hook on component `compIndex` after validating syntax.
bool SetComponentLuaHook(const std::string& sceneBytes, int objIndex, int compIndex,
                         const std::vector<int>& path, const std::string& source,
                         bool clear, std::string& outBytes, std::string* error = nullptr);

// Exports / imports FileRift bare source for the active scene.
bool ExportSceneRift(const std::string& sceneBytes, std::string& outSource, std::string* error = nullptr);
bool ImportSceneRift(const std::string& source, std::string& outBytes, std::string* error = nullptr);
bool CheckSceneRift(const std::string& source, std::string* error = nullptr);

// Lists template names defined inside an .scl ObjectLibrary binary file (JSON array).
std::string ListSclTemplatesJson(const std::string& sclBytes);

// Ensures an .scl library name is present in scene.object_library.imported_library.
bool EnsureImportedLibrary(const std::string& sceneBytes, const std::string& libraryName,
                           std::string& outBytes, std::string* error = nullptr);

} // namespace SceneOps
} // namespace rubylight
