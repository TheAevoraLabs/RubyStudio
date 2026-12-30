package `in`.aevora.rubylight

import `in`.aevora.rubylight.model.ModelParsers
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class ModelParsersTest {

    @Test
    fun parseSnapshot_emptyAndPopulated() {
        val empty = ModelParsers.parseSnapshot("{}")
        assertEquals("Pending", empty.backend)
        assertEquals(-1, empty.selection)
        assertEquals(1f, empty.selScale, 0.0001f)
        assertFalse(empty.dirty)

        val populated = ModelParsers.parseSnapshot(
            """
            {
              "stateRev": 14,
              "sceneRev": 5,
              "backend": "Vulkan",
              "scenePath": "/scenes/town.scene",
              "status": "Ready",
              "objectCount": 42,
              "selection": 7,
              "selName": "Hero",
              "selTemplate": "player.scl",
              "selHidden": true,
              "selX": 12.5,
              "selY": -3.25,
              "selZ": 0.5,
              "selRot": 90.0,
              "selScale": 1.5,
              "gizmoMode": 1,
              "dirty": true,
              "simulating": true,
              "playing": true,
              "gameView": false,
              "canUndo": true,
              "canRedo": false,
              "fps": 59.8,
              "frameMs": 16.7,
              "surfaceW": 1080,
              "surfaceH": 2400
            }
            """.trimIndent()
        )
        assertEquals(14L, populated.stateRev)
        assertEquals(5L, populated.sceneRev)
        assertEquals("Vulkan", populated.backend)
        assertEquals("/scenes/town.scene", populated.scenePath)
        assertEquals(42, populated.objectCount)
        assertEquals(7, populated.selection)
        assertEquals("Hero", populated.selName)
        assertEquals("player.scl", populated.selTemplate)
        assertTrue(populated.selHidden)
        assertEquals(12.5f, populated.selX, 0.001f)
        assertEquals(-3.25f, populated.selY, 0.001f)
        assertEquals(0.5f, populated.selZ, 0.001f)
        assertEquals(90.0f, populated.selRot, 0.001f)
        assertEquals(1.5f, populated.selScale, 0.001f)
        assertEquals(1, populated.gizmoMode)
        assertTrue(populated.dirty)
        assertTrue(populated.simulating)
        assertTrue(populated.playing)
        assertFalse(populated.gameView)
        assertTrue(populated.canUndo)
        assertFalse(populated.canRedo)
        assertEquals(59.8f, populated.fps, 0.01f)
        assertEquals(16.7f, populated.frameMs, 0.01f)
        assertEquals(1080, populated.surfaceW)
        assertEquals(2400, populated.surfaceH)
    }

    @Test
    fun parseObjects_handlesListAndBlank() {
        assertTrue(ModelParsers.parseObjects("").isEmpty())
        assertTrue(ModelParsers.parseObjects("[]").isEmpty())

        val objs = ModelParsers.parseObjects(
            """
            [
              {
                "index": 0,
                "name": "Spawn",
                "template": "",
                "hidden": false,
                "components": 2,
                "role": "spawn",
                "x": 1.0,
                "y": 2.0,
                "z": 0.0,
                "rotation": 45.0,
                "scale": 1.0
              },
              {
                "name": "Portal_01",
                "hidden": true,
                "components": 3,
                "role": "portal"
              }
            ]
            """.trimIndent()
        )
        assertEquals(2, objs.size)
        assertEquals("Spawn", objs[0].name)
        assertEquals("spawn", objs[0].role)
        assertEquals(2, objs[0].componentCount)
        assertEquals(45.0f, objs[0].rotation, 0.001f)

        assertEquals(1, objs[1].index)
        assertEquals("Portal_01", objs[1].name)
        assertTrue(objs[1].hidden)
        assertEquals(1.0f, objs[1].scale, 0.001f)
    }

    @Test
    fun parseComponents_parsesFieldsChoicesAndLuaHooks() {
        val comps = ModelParsers.parseComponents(
            """
            [
              {
                "index": 0,
                "id": 101,
                "parentId": 0,
                "className": "LightComponent",
                "displayName": "Light",
                "label": "Sun",
                "fields": [
                  {
                    "name": "type",
                    "label": "Type",
                    "section": "Lighting",
                    "value": "TYPE_DIRECTIONAL",
                    "authored": true,
                    "componentRef": false,
                    "plainText": false,
                    "path": [4, 1],
                    "choices": ["TYPE_DIRECTIONAL", "TYPE_POINT"]
                  }
                ],
                "hooks": [
                  {
                    "label": "onEnter",
                    "source": "return true",
                    "bytecodeOnly": false,
                    "path": [9]
                  }
                ]
              }
            ]
            """.trimIndent()
        )
        assertEquals(1, comps.size)
        val c = comps[0]
        assertEquals(101, c.id)
        assertEquals("LightComponent", c.className)
        assertEquals("Light", c.displayName)
        assertEquals(1, c.fields.size)
        assertArrayEquals(intArrayOf(4, 1), c.fields[0].path)
        assertEquals(listOf("TYPE_DIRECTIONAL", "TYPE_POINT"), c.fields[0].choices)
        assertTrue(c.fields[0].authored)
        assertEquals(1, c.hooks.size)
        assertEquals("onEnter", c.hooks[0].label)
        assertEquals("return true", c.hooks[0].source)
        assertFalse(c.hooks[0].bytecodeOnly)
        assertArrayEquals(intArrayOf(9), c.hooks[0].path)
    }

    @Test
    fun parseSceneMetaLogsAndStringList() {
        val meta = ModelParsers.parseSceneMeta(
            """{"sceneType":2,"objectCount":15,"groupCount":3,"hasOnLoad":true,"imports":["base.scl","props.scl"]}"""
        )
        assertEquals(2, meta.sceneType)
        assertEquals(15, meta.objectCount)
        assertEquals(3, meta.groupCount)
        assertTrue(meta.hasOnLoad)
        assertEquals(listOf("base.scl", "props.scl"), meta.imports)

        val logs = ModelParsers.parseLogs(
            """[{"seq":1,"level":0,"msg":"Boot"},{"seq":2,"level":2,"msg":"Oops"}]"""
        )
        assertEquals(2, logs.size)
        assertEquals(1L, logs[0].seq)
        assertEquals("Boot", logs[0].message)
        assertEquals(2, logs[1].level)
        assertEquals("Oops", logs[1].message)

        assertEquals(listOf("a", "b"), ModelParsers.parseStringList("""["a","b"]"""))
        assertTrue(ModelParsers.parseStringList("[]").isEmpty())
    }
}
