package `in`.aevora.rubylight.model

import androidx.compose.runtime.Immutable
import org.json.JSONArray
import org.json.JSONObject

enum class GizmoMode(val id: Int, val label: String) {
    Move(0, "Move"),
    Rotate(1, "Rotate"),
    Scale(2, "Scale")
}

enum class ToolTab(val label: String) {
    Hierarchy("Scene"),
    Inspector("Inspector"),
    Assets("Assets"),
    Files("Files"),
    Console("Console")
}

@Immutable
data class EngineSnapshot(
    val stateRev: Long = 0,
    val sceneRev: Long = 0,
    val backend: String = "Pending",
    val scenePath: String = "",
    val status: String = "",
    val objectCount: Int = 0,
    val selection: Int = -1,
    val selName: String = "",
    val selTemplate: String = "",
    val selHidden: Boolean = false,
    val selX: Float = 0f,
    val selY: Float = 0f,
    val selZ: Float = 0f,
    val selRot: Float = 0f,
    val selScale: Float = 1f,
    val gizmoMode: Int = 0,
    val dirty: Boolean = false,
    val simulating: Boolean = false,
    val playing: Boolean = false,
    val gameView: Boolean = false,
    val canUndo: Boolean = false,
    val canRedo: Boolean = false,
    val fps: Float = 0f,
    val frameMs: Float = 0f,
    val surfaceW: Int = 0,
    val surfaceH: Int = 0
)

@Immutable
data class SceneObjectInfo(
    val index: Int,
    val name: String,
    val template: String,
    val hidden: Boolean,
    val componentCount: Int,
    val role: String,
    val x: Float,
    val y: Float,
    val z: Float,
    val rotation: Float,
    val scale: Float
)

@Immutable
data class ComponentFieldInfo(
    val name: String,
    val label: String,
    val section: String,
    val value: String,
    val authored: Boolean,
    val componentRef: Boolean,
    val plainText: Boolean,
    val path: IntArray,
    val choices: List<String>
)

@Immutable
data class LuaHookInfo(
    val label: String,
    val source: String,
    val bytecodeOnly: Boolean,
    val path: IntArray
)

@Immutable
data class ComponentInfo(
    val index: Int,
    val id: Int,
    val parentId: Int,
    val className: String,
    val displayName: String,
    val label: String,
    val fields: List<ComponentFieldInfo>,
    val hooks: List<LuaHookInfo>
)

@Immutable
data class SceneMetaInfo(
    val sceneType: Int = 0,
    val objectCount: Int = 0,
    val groupCount: Int = 0,
    val hasOnLoad: Boolean = false,
    val imports: List<String> = emptyList()
)

@Immutable
data class LogEntry(
    val seq: Long,
    val level: Int, // 0=INFO, 1=WARN, 2=ERR
    val message: String
)

enum class AssetKind(val label: String) {
    Scene("SCENE"),
    Library("SCL"),
    Model("MODEL"),
    Texture("TEX"),
    Audio("AUDIO"),
    Script("LUA"),
    Other("FILE")
}

@Immutable
data class AssetEntry(
    val name: String,
    val relativePath: String,
    val absolutePath: String,
    val kind: AssetKind,
    val sizeBytes: Long,
    val isFromResources: Boolean
)

@Immutable
data class ProjectInfo(
    val name: String,
    val rootPath: String,
    val resourcesPath: String,
    val lastOpenedMs: Long,
    val lastScene: String = ""
)

object ModelParsers {
    fun parseSnapshot(json: String): EngineSnapshot {
        if (json.isBlank() || json == "{}") return EngineSnapshot()
        val o = JSONObject(json)
        return EngineSnapshot(
            stateRev = o.optLong("stateRev", 0),
            sceneRev = o.optLong("sceneRev", 0),
            backend = o.optString("backend", "Pending"),
            scenePath = o.optString("scenePath", ""),
            status = o.optString("status", ""),
            objectCount = o.optInt("objectCount", 0),
            selection = o.optInt("selection", -1),
            selName = o.optString("selName", ""),
            selTemplate = o.optString("selTemplate", ""),
            selHidden = o.optBoolean("selHidden", false),
            selX = o.optDouble("selX", 0.0).toFloat(),
            selY = o.optDouble("selY", 0.0).toFloat(),
            selZ = o.optDouble("selZ", 0.0).toFloat(),
            selRot = o.optDouble("selRot", 0.0).toFloat(),
            selScale = o.optDouble("selScale", 1.0).toFloat(),
            gizmoMode = o.optInt("gizmoMode", 0),
            dirty = o.optBoolean("dirty", false),
            simulating = o.optBoolean("simulating", false),
            playing = o.optBoolean("playing", false),
            gameView = o.optBoolean("gameView", false),
            canUndo = o.optBoolean("canUndo", false),
            canRedo = o.optBoolean("canRedo", false),
            fps = o.optDouble("fps", 0.0).toFloat(),
            frameMs = o.optDouble("frameMs", 0.0).toFloat(),
            surfaceW = o.optInt("surfaceW", 0),
            surfaceH = o.optInt("surfaceH", 0)
        )
    }

    fun parseObjects(json: String): List<SceneObjectInfo> {
        if (json.isBlank() || json == "[]") return emptyList()
        val arr = JSONArray(json)
        return List(arr.length()) { i ->
            val o = arr.getJSONObject(i)
            SceneObjectInfo(
                index = o.optInt("index", i),
                name = o.optString("name", "object_$i"),
                template = o.optString("template", ""),
                hidden = o.optBoolean("hidden", false),
                componentCount = o.optInt("components", 0),
                role = o.optString("role", "empty"),
                x = o.optDouble("x", 0.0).toFloat(),
                y = o.optDouble("y", 0.0).toFloat(),
                z = o.optDouble("z", 0.0).toFloat(),
                rotation = o.optDouble("rotation", 0.0).toFloat(),
                scale = o.optDouble("scale", 1.0).toFloat()
            )
        }
    }

    fun parseComponents(json: String): List<ComponentInfo> {
        if (json.isBlank() || json == "[]") return emptyList()
        val arr = JSONArray(json)
        return List(arr.length()) { i ->
            val o = arr.getJSONObject(i)
            val fieldsArr = o.optJSONArray("fields") ?: JSONArray()
            val fields = List(fieldsArr.length()) { fi ->
                val fo = fieldsArr.getJSONObject(fi)
                val pArr = fo.optJSONArray("path") ?: JSONArray()
                val path = IntArray(pArr.length()) { pi -> pArr.getInt(pi) }
                val cArr = fo.optJSONArray("choices") ?: JSONArray()
                val choices = List(cArr.length()) { ci -> cArr.getString(ci) }
                ComponentFieldInfo(
                    name = fo.optString("name", ""),
                    label = fo.optString("label", fo.optString("name", "")),
                    section = fo.optString("section", ""),
                    value = fo.optString("value", ""),
                    authored = fo.optBoolean("authored", false),
                    componentRef = fo.optBoolean("componentRef", false),
                    plainText = fo.optBoolean("plainText", false),
                    path = path,
                    choices = choices
                )
            }
            val hooksArr = o.optJSONArray("hooks") ?: JSONArray()
            val hooks = List(hooksArr.length()) { hi ->
                val ho = hooksArr.getJSONObject(hi)
                val pArr = ho.optJSONArray("path") ?: JSONArray()
                LuaHookInfo(
                    label = ho.optString("label", "hook"),
                    source = ho.optString("source", ""),
                    bytecodeOnly = ho.optBoolean("bytecodeOnly", false),
                    path = IntArray(pArr.length()) { pi -> pArr.getInt(pi) }
                )
            }
            ComponentInfo(
                index = o.optInt("index", i),
                id = o.optInt("id", 0),
                parentId = o.optInt("parentId", 0),
                className = o.optString("className", "Component"),
                displayName = o.optString("displayName", o.optString("className", "Component")),
                label = o.optString("label", ""),
                fields = fields,
                hooks = hooks
            )
        }
    }

    fun parseSceneMeta(json: String): SceneMetaInfo {
        if (json.isBlank() || json == "{}") return SceneMetaInfo()
        val o = JSONObject(json)
        val imp = o.optJSONArray("imports") ?: JSONArray()
        return SceneMetaInfo(
            sceneType = o.optInt("sceneType", 0),
            objectCount = o.optInt("objectCount", 0),
            groupCount = o.optInt("groupCount", 0),
            hasOnLoad = o.optBoolean("hasOnLoad", false),
            imports = List(imp.length()) { i -> imp.getString(i) }
        )
    }

    fun parseLogs(json: String): List<LogEntry> {
        if (json.isBlank() || json == "[]") return emptyList()
        val arr = JSONArray(json)
        return List(arr.length()) { i ->
            val o = arr.getJSONObject(i)
            LogEntry(
                seq = o.optLong("seq", 0),
                level = o.optInt("level", 0),
                message = o.optString("msg", "")
            )
        }
    }

    fun parseStringList(json: String): List<String> {
        if (json.isBlank() || json == "[]") return emptyList()
        val arr = JSONArray(json)
        return List(arr.length()) { i -> arr.getString(i) }
    }
}
