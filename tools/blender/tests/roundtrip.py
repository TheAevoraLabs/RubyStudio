"""Run in Blender with --python-exit-code 1 and a staged test session."""

import json
import sys
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import rubyforge
from rubyforge.gltf_tracks import matches, sample, tracks
from rubyforge.pod_patch import Pod, close


def edit_animation(collection, folder, pod):
    original = tracks(folder / "input.glb")
    baseline = tracks(folder / "baseline.glb")
    for obj in collection.all_objects:
        node = obj.get("ruby_pod_node")
        if node is None or not obj.animation_data or not obj.animation_data.action:
            continue
        key = (node, "translation")
        channel = pod.channel(*key)
        if not channel or not channel[4] or key not in original or key not in baseline:
            continue
        times, positions, _ = original[key]
        if not all(matches(sample(baseline[key], t, False), value, False)
                   for t, value in zip(times, positions)):
            continue
        action = obj.animation_data.action
        strip = action.layers[0].strips[0]
        bag = strip.channelbag(obj.animation_data.action_slot)
        curve = next((f for f in bag.fcurves if f.data_path == "location" and f.array_index == 0), None)
        if curve is None or len(curve.keyframe_points) < 3:
            continue
        curve.keyframe_points[len(curve.keyframe_points) // 2].co.y += 0.15
        curve.update()
        result = rubyforge.publish(bpy.context)
        returned = Pod((folder / "output.pod").read_bytes())
        samples = [i for i in range(channel[3]) if pod.sample(*key, i) != returned.sample(*key, i)]
        assert result["status"] == "ready" and len(samples) == 1, (result, samples)
        start, stride, width = channel[:3]
        offset = start + stride * samples[0]
        assert_only_bytes(pod.source, returned.source, [(offset, offset + width * 4)])
        return
    raise AssertionError("No compatible animated translation channel found in the fixture.")


def assert_only_bytes(before, after, spans):
    assert len(before) == len(after) and before != after
    for i, (a, b) in enumerate(zip(before, after)):
        if a != b:
            assert any(start <= i < end for start, end in spans), i


def edit_skinned_mesh(collection, folder, pod):
    obj = next(obj for obj in collection.all_objects if obj.type == "MESH" and "rubyforge_mesh_slot" in obj)
    assert obj.data.shape_keys is None, "Bridge probes leaked into editable geometry"
    assert any(mod.type == "ARMATURE" for mod in obj.modifiers)
    mesh = obj["ruby_pod_mesh"]
    vertex = int(obj.data.attributes[rubyforge.VERTEX_ID].data[0].value)
    snapshot = json.loads((folder / "geometry.json").read_text())
    inverse = Matrix(snapshot[str(obj["rubyforge_mesh_slot"])]["bind_inverse"][str(vertex)])
    delta = Vector((0.25, 0, 0))
    obj.data.vertices[0].co.x += delta.x

    expected_uv = None
    if obj.data.uv_layers:
        layer = obj.data.uv_layers[0]
        loops = [loop.index for loop in obj.data.loops if loop.vertex_index == 0]
        if loops:
            expected_uv = (layer.data[loops[0]].uv.x + 0.125, layer.data[loops[0]].uv.y)
            for loop_index in loops:
                layer.data[loop_index].uv = expected_uv

    result = rubyforge.publish(bpy.context)
    assert result["status"] == "ready", result
    returned = Pod((folder / "output.pod").read_bytes())
    assert close(returned.vertex(mesh, vertex), tuple(Vector(pod.vertex(mesh, vertex)) + inverse @ delta))
    start, stride, _ = pod.vertex_stream(mesh)
    bounds = [(start + stride * vertex, start + stride * vertex + 12)]
    if expected_uv is not None:
        assert close(returned.vertex(mesh, vertex, 6010, 2), expected_uv)
        start, stride, _ = pod.vertex_stream(mesh, 6010, 2)
        bounds.append((start + stride * vertex, start + stride * vertex + 8))
    assert_only_bytes(pod.source, returned.source, bounds)

    obj.data.attributes.remove(obj.data.attributes[rubyforge.VERTEX_ID])
    try:
        rubyforge.publish(bpy.context)
    except ValueError as error:
        assert "vertex identifiers" in str(error)
    else:
        raise AssertionError("An edit without stable IDs must be rejected.")


def test_authored_pod(collection, folder, duplicate):
    name = "hiro_forge_test"
    assert bpy.ops.rubyforge.create_clip(name=name, mode="COPY" if duplicate else "BLANK") == {"FINISHED"}
    assert collection["rubyforge_active_clip"] == name
    scene = bpy.context.scene
    targets = list(rubyforge.named_tracks(collection, name))
    assert targets
    if not duplicate:
        rig, strip = next((obj, strip) for obj, strip in targets if obj.type == "ARMATURE")
        assert not rubyforge.action_has_keys(strip.action)
        bone = rig.pose.bones["BoneBody2"]
        for frame, x in ((3, 0.0), (8, 0.42), (12, 0.0)):
            bone.rotation_quaternion = (1, x, 0, 0)
            assert bone.keyframe_insert("rotation_quaternion", frame=frame)
        scene.frame_end = 12
    result = rubyforge.publish(bpy.context)
    assert result["clip"] == name and result["frames"] == scene.frame_end - scene.frame_start + 1
    data = (folder / result["clip_output"]).read_bytes()
    clip = Pod(data)
    assert not clip.meshes and clip.frames == result["frames"]
    assert any(clip.channel(i, "rotation")[4] for i in range(len(clip.nodes)) if clip.channel(i, "rotation"))
    if not duplicate:
        body = next(i for i in range(len(clip.nodes)) if clip.node_name(i) == "BoneBody2")
        assert close(clip.sample(body, "rotation", 0), clip.sample(body, "rotation", 3))
        assert not close(clip.sample(body, "rotation", 0), clip.sample(body, "rotation", 8))
    (folder / "authored.pod").write_bytes(data)


folder = Path(sys.argv[sys.argv.index("--") + 1])
bpy.ops.wm.read_factory_settings(use_empty=True)
rubyforge.register()
collection = rubyforge.open_session(bpy.context, folder)
marker = bpy.data.objects.new("Outside Ruby Collection", None)
bpy.context.scene.collection.objects.link(marker)
source = folder / "source.pod"
if source.exists():
    pod = Pod(source.read_bytes())
    status = rubyforge.publish(bpy.context)
    assert status["status"] == "unchanged", status
    assert (folder / "output.pod").read_bytes() == pod.source
    names = json.loads(collection.get("rubyforge_clips", "[]"))
    if len(names) > 1:
        assert collection.get("rubyforge_active_clip") == names[0]
        rubyforge.activate_clip(collection, names[1])
        assert rubyforge.publish(bpy.context)["status"] == "unchanged"
        assert collection.get("rubyforge_active_clip") == names[1]
        assert (folder / "output.pod").read_bytes() == pod.source
        rubyforge.activate_clip(collection, names[0])
    if folder.name in ("hiro", "clip_library"):
        test_authored_pod(collection, folder, duplicate=len(names) > 1)
        rubyforge.activate_clip(collection, names[0])
    if pod.meshes:
        edit_skinned_mesh(collection, folder, pod)
    else:
        edit_animation(collection, folder, pod)
else:
    assert bpy.ops.rubyforge.create_clip(name="glb_draft", mode="BLANK") == {"FINISHED"}
    result = rubyforge.publish(bpy.context)
    assert result["status"] == "ready"
    from rubyforge.gltf_tracks import read_glb
    document, _ = read_glb(folder / "output.glb")
    assert any("mesh" in node for node in document["nodes"])
    assert all(node.get("name") != marker.name for node in document["nodes"])
    assert document["extras"]["rubyforge_clip_state"]["active"] == "glb_draft"
    reopen = folder / "reopen"
    reopen.mkdir()
    (reopen / "request.json").write_text(json.dumps(dict(version=1, format="glb",
        source=str(folder / "output.glb"), name="Reopened GLB")))
    bpy.context.window.scene = bpy.data.scenes.new("Reopened GLB")
    reopened = rubyforge.open_session(bpy.context, reopen)
    assert reopened["rubyforge_active_clip"] == "glb_draft"
    actions = [strip.action for _, strip in rubyforge.named_tracks(reopened, "glb_draft")]
    assert actions and all(not rubyforge.action_has_keys(action) for action in actions)
assert marker.name in bpy.data.objects
rubyforge.unregister()
print(f"RubyForge round trip passed for {folder.name}")
