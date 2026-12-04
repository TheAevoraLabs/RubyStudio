# SPDX-License-Identifier: GPL-3.0-or-later
"""RubyForge session bridge for Blender 4.2+."""

import hashlib
import json
import math
import os
import re
import textwrap
import time
from array import array
from contextlib import contextmanager
from pathlib import Path
from uuid import uuid4

import addon_utils
import bpy
from bpy.app.handlers import persistent
from mathutils import Matrix, Vector

from .gltf_tracks import assemble_clip_library, patch_animation, read_glb, sample, tracks, write_glb
from .pod_patch import Pod, close

bl_info = {
    "name": "RubyForge Bridge",
    "version": (1, 3, 0),
    "blender": (4, 2, 0),
    "category": "Import-Export",
}

SESSION = "rubyforge_session"
VERTEX_ID = "_RUBY_VERTEX_ID"


def atomic_write(path, data):
    temp = path.with_suffix(path.suffix + ".tmp")
    temp.write_bytes(data)
    os.replace(temp, path)


def request(path):
    path = Path(path).resolve()
    data = json.loads((path / "request.json").read_text(encoding="utf-8"))
    if data.get("version") != 1 or data.get("format") not in ("pod", "glb"):
        raise ValueError("Unsupported RubyForge session format.")
    return path, data


def collection_for(scene):
    return next((item for item in scene.collection.children if item.get(SESSION)), None)


def export_collection(context, collection, path, only_active=False, clip_export=False):
    layer = context.view_layer
    previous = layer.active_layer_collection
    layer.active_layer_collection = layer.layer_collection.children[collection.name]
    try:
        mode = "ACTIVE_ACTIONS" if only_active else "ACTIONS"
        options = {}
        if clip_export:
            mode = "SCENE"
            options = dict(export_frame_range=True, export_anim_slide_to_zero=True,
                           export_anim_scene_split_object=False)
        result = bpy.ops.export_scene.gltf(
            filepath=str(path), export_format="GLB", export_extras=True,
            use_active_collection=True, use_active_collection_with_nested=True,
            export_animations=True, export_cameras=True, export_lights=True,
            export_animation_mode=mode, **options)
        if "FINISHED" not in result:
            raise ValueError("Blender could not export the Ruby collection.")
    finally:
        layer.active_layer_collection = previous


def action_curves(action):
    if hasattr(action, "layers") and action.layers:
        for layer in action.layers:
            for strip in layer.strips:
                for bag in strip.channelbags:
                    yield from ((bag.fcurves, curve) for curve in bag.fcurves)
    elif hasattr(action, "fcurves"):
        yield from ((action.fcurves, curve) for curve in action.fcurves)


def action_has_keys(action):
    return any(curve.keyframe_points or curve.sampled_points for _, curve in action_curves(action))


def activate_clip(collection, name):
    for obj in collection.all_objects:
        animation = obj.animation_data
        if not animation:
            continue
        track = animation.nla_tracks.get(name)
        if track and track.strips:
            strip = track.strips[0]
            animation.action = strip.action
            if hasattr(animation, "action_slot"):
                animation.action_slot = strip.action_slot
        else:
            animation.action = None
    collection["rubyforge_active_clip"] = name
    for obj, strip in named_tracks(collection, name):
        if obj.type == "ARMATURE" and not action_has_keys(strip.action):
            for bone in obj.pose.bones:
                bone.matrix_basis.identity()


def clip_signature(collection, name):
    digest = hashlib.sha256()
    actions = {strip.action for _, strip in named_tracks(collection, name)}
    for action in sorted(actions, key=lambda item: item.name):
        for _, curve in action_curves(action):
            digest.update(f"{curve.data_path}:{curve.array_index}:{curve.extrapolation}:{curve.mute}".encode())
            for prop in ("co", "handle_left", "handle_right"):
                values = array("f", [0.0]) * (len(curve.keyframe_points) * 2)
                curve.keyframe_points.foreach_get(prop, values)
                digest.update(values.tobytes())
            digest.update("|".join(key.interpolation for key in curve.keyframe_points).encode())
            values = array("f", [0.0]) * (len(curve.sampled_points) * 2)
            curve.sampled_points.foreach_get("co", values)
            digest.update(values.tobytes())
    return digest.hexdigest()


def clip_status(context, collection, dirty=None):
    updates = {"clips": len(clip_names(collection)), "geometry": session_summary(context)}
    if dirty is not None:
        updates["dirty"] = dirty
    write_status(collection, **updates)


def clip_names(collection):
    return json.loads(collection.get("rubyforge_clips", "[]"))


def named_tracks(collection, name):
    for obj in collection.all_objects:
        data = obj.animation_data
        track = data.nla_tracks.get(name) if data else None
        if track and track.strips:
            yield obj, track.strips[0]


def register_clip_track(obj, name, action, slot, start):
    animation = obj.animation_data_create()
    track = animation.nla_tracks.new()
    track.name = name
    track.mute = True
    strip = track.strips.new(name, start, action)
    if slot is not None:
        strip.action_slot = slot
    return strip


def create_clip(context, name, duplicate=False):
    collection = collection_for(context.scene)
    if collection is None:
        raise ValueError("Open a RubyForge session first.")
    name = name.strip()
    if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_-]{0,47}", name):
        raise ValueError("Use 1–48 letters, digits, underscores or hyphens for the clip name.")
    names = clip_names(collection)
    if name.casefold() in {item.casefold() for item in names}:
        raise ValueError("A clip with this name already exists.")
    source = collection.get("rubyforge_active_clip", "")
    source_tracks = list(named_tracks(collection, source))
    if duplicate and not source_tracks:
        raise ValueError("Select an existing clip to duplicate.")
    if context.screen and context.screen.is_animation_playing:
        bpy.ops.screen.animation_cancel(restore_frame=False)
    if duplicate:
        copies = {}
        for obj, strip in source_tracks:
            original = strip.action
            if original not in copies:
                copies[original] = original.copy()
                copies[original].name = name
            action = copies[original]
            slot = next((s for s in action.slots if s.identifier == strip.action_slot.identifier), None) if (
                hasattr(action, "slots") and strip.action_slot) else None
            register_clip_track(obj, name, action, slot, math.floor(strip.frame_start))
    else:
        objects = [obj for obj in collection.all_objects if obj.type == "ARMATURE"]
        if not objects:
            members = set(collection.all_objects)
            objects = [obj for obj in members if obj.parent not in members]
        if not objects:
            raise ValueError("The session has no animation targets.")
        action = bpy.data.actions.new(name)
        action["rubyforge_draft_end"] = max(1, context.scene.frame_end - context.scene.frame_start)
        for obj in objects:
            slot = None
            if hasattr(action, "slots"):
                slot = action.slots.new(id_type="OBJECT", name=obj.name)
                layer = action.layers[0] if action.layers else action.layers.new("Keyframes")
                strip = layer.strips[0] if layer.strips else layer.strips.new(type="KEYFRAME")
                strip.channelbag(slot, ensure=True)
            register_clip_track(obj, name, action, slot, 0)
    collection["rubyforge_clips"] = json.dumps([*names, name])
    authored = json.loads(collection.get("rubyforge_authored_clips", "[]"))
    collection["rubyforge_authored_clips"] = json.dumps([*authored, name])
    activate_clip(collection, name)
    fit_clip_timeline(context.scene, collection)
    clip_status(context, collection, dirty=True)


def discover_clips(collection, declared):
    """Index glTF NLA strips and single-action imports through the same selector."""
    names = dict.fromkeys(declared)
    for obj in collection.all_objects:
        data = obj.animation_data
        if not data:
            continue
        current = data.action
        slot = getattr(data, "action_slot", None)
        for track in data.nla_tracks:
            if track.strips:
                names.setdefault(track.name)
                track.mute = True
        if current and not any(strip.action == current and getattr(strip, "action_slot", None) == slot
                               for track in data.nla_tracks for strip in track.strips):
            name = declared[0] if declared else current.name
            register_clip_track(obj, name, current, slot, math.floor(current.frame_range[0]))
            names.setdefault(name)
    collection["rubyforge_clips"] = json.dumps(list(names))
    if names:
        activate_clip(collection, next(iter(names)))
    return list(names)


@contextmanager
def selected_clip_for_export(collection):
    names = json.loads(collection.get("rubyforge_clips", "[]"))
    if len(names) < 2 or collection.get("rubyforge_active_clip") == names[0]:
        yield
        return
    saved = [(obj.animation_data, obj.animation_data.action, getattr(obj.animation_data, "action_slot", None))
             for obj in collection.all_objects if obj.animation_data]
    current = collection.get("rubyforge_active_clip", names[0])
    activate_clip(collection, names[0])
    try:
        yield
    finally:
        collection["rubyforge_active_clip"] = current
        for data, action, slot in saved:
            data.action = action
            if action is not None and hasattr(data, "action_slot"):
                data.action_slot = slot


_DIRTY = {}
_OWNED_MCP = None
_CHECKPOINTING = False
_PENDING_SAVES = set()
_SAVE_UI = {}


def session_summary(context):
    collection = collection_for(context.scene)
    if not collection:
        return {}
    meshes = [obj for obj in collection.all_objects if obj.type == "MESH"]
    rigs = [obj for obj in collection.all_objects if obj.type == "ARMATURE"]
    return {"model": collection.name, "mesh_objects": len(meshes),
            "vertices": sum(len(obj.data.vertices) for obj in meshes),
            "faces": sum(len(obj.data.polygons) for obj in meshes), "armatures": len(rigs),
            "bones": sum(len(obj.data.bones) for obj in rigs),
            "clip_names": json.loads(collection.get("rubyforge_clips", "[]")),
            "active_clip": collection.get("rubyforge_active_clip", ""),
            "file": bpy.data.filepath}


def fit_clip_timeline(scene, collection):
    actions = {obj.animation_data.action for obj in collection.all_objects
               if obj.animation_data and obj.animation_data.action}
    if not actions:
        return
    scene.frame_start = math.floor(min(action.frame_range[0] for action in actions))
    scene.frame_end = math.ceil(max(action.get("rubyforge_draft_end", 24) if not action_has_keys(action) else
                                    action.frame_range[1] for action in actions))
    scene.frame_set(scene.frame_start)


def write_status(collection, **updates):
    directory = Path(collection[SESSION])
    if not directory.is_dir():
        return
    status = directory / "session.json"
    state = json.loads(status.read_text(encoding="utf-8")) if status.is_file() else {}
    state.update(updates)
    atomic_write(status, json.dumps(state).encode())


@persistent
def model_changes(scene, graph):
    collection = collection_for(scene)
    if not collection:
        return
    watched = {obj.data for obj in collection.all_objects if obj.data is not None}
    static_objects = set()
    for obj in collection.all_objects:
        animation = obj.animation_data
        if animation:
            if animation.action:
                watched.add(animation.action)
            watched.update(strip.action for track in animation.nla_tracks
                           for strip in track.strips if strip.action)
        elif obj.parent is None:
            static_objects.add(obj)
    if any(update.id.original in watched or
           (update.is_updated_transform and update.id.original in static_objects)
           for update in graph.updates):
        _DIRTY[collection[SESSION]] = time.monotonic()


def publish_status_updates():
    cutoff = time.monotonic() - 0.6
    for scene in bpy.data.scenes:
        collection = collection_for(scene)
        if collection:
            key = collection[SESSION]
            instant = _DIRTY.get(key)
            if instant is not None and instant < cutoff:
                _DIRTY.pop(key, None)
                write_status(collection, dirty=True)
    for window in bpy.context.window_manager.windows:
        collection = collection_for(window.scene)
        if collection is None:
            continue
        key = collection[SESSION]
        status = Path(key) / "receipt.json"
        try:
            data = status.read_bytes()
        except OSError:
            data = b""
        old = _SAVE_UI.get(key, {})
        if old.get("pending") and not Path(key).is_dir():
            _SAVE_UI[key] = {"status": "error", "message": "Ruby closed this session. The Blender recovery file is still available."}
            for area in window.screen.areas:
                if area.type == "VIEW_3D":
                    area.tag_redraw()
        if data and data != old.get("data"):
            receipt = json.loads(data)
            if not old.get("pending") or old["pending"] == receipt.get("revision"):
                _SAVE_UI[key] = {**receipt, "data": data}
                for area in window.screen.areas:
                    if area.type == "VIEW_3D":
                        area.tag_redraw()
    if _OWNED_MCP and not Path(_OWNED_MCP[3]).is_dir():
        stop_mcp()
    return 0.5


@persistent
def sync_clip_history(_scene):
    context = bpy.context
    collection = collection_for(context.scene) if context.scene else None
    if collection:
        clip_status(context, collection, dirty=True)


def save_checkpoint(context, collection):
    global _CHECKPOINTING
    _, info = request(collection[SESSION])
    checkpoint = info.get("checkpoint")
    if not checkpoint:
        return
    current = bpy.data.filepath
    _CHECKPOINTING = True
    try:
        result = bpy.ops.wm.save_as_mainfile(filepath=checkpoint, check_existing=False,
            copy=bool(current and Path(current) != Path(checkpoint)))
        if "FINISHED" not in result:
            raise ValueError("Blender could not write the recovery file.")
    finally:
        _CHECKPOINTING = False
    write_status(collection, blend_file=checkpoint)


@persistent
def save_status(filepath):
    context = bpy.context
    collection = collection_for(context.scene) if context.scene else None
    if collection is None or not Path(collection[SESSION]).is_dir():
        return
    directory, info = request(collection[SESSION])
    write_status(collection, blend_file=str(filepath))
    checkpoint = info.get("checkpoint")
    if _CHECKPOINTING or not checkpoint or Path(filepath) != Path(checkpoint) or directory in _PENDING_SAVES:
        return
    scene = context.scene
    _PENDING_SAVES.add(directory)

    def send_saved_file():
        _PENDING_SAVES.discard(directory)
        if bpy.context.scene == scene and collection_for(scene) == collection and directory.is_dir():
            submit(bpy.context)
        return None

    bpy.app.timers.register(send_saved_file, first_interval=0.0)


def start_mcp(context, collection):
    global _OWNED_MCP
    if _OWNED_MCP:
        return
    if not bpy.app.online_access:
        raise ValueError("The Blender Lab bridge requires Blender Online Access. Enable the MCP option in Ruby before launch.")
    addon = next((module.__name__ for module in addon_utils.modules()
                  if module.__name__.startswith("bl_ext.") and module.__name__.endswith(".mcp")
                  and getattr(module, "__file__", None)
                  and (Path(module.__file__).parent / "mcp_to_blender_server.py").is_file()), None)
    if addon is None:
        raise ValueError("Install the official Blender Lab MCP extension in Blender.")
    previous = addon in context.preferences.addons
    if not previous and not addon_utils.enable(addon, default_set=True):
        raise ValueError("Blender could not enable the Blender Lab extension.")
    prefs = context.preferences.addons[addon].preferences
    prior = (prefs.host, prefs.port, prefs.use_autostart)
    prefs.use_autostart = False
    prefs.host, prefs.port = "127.0.0.1", 9876
    try:
        result = bpy.ops.blmcp.server_start()
        if "FINISHED" not in result:
            raise ValueError("Blender Lab did not start on port 9876.")
    except Exception:
        prefs.host, prefs.port, prefs.use_autostart = prior
        if not previous:
            addon_utils.disable(addon, default_set=True)
        raise
    _OWNED_MCP = addon, previous, prior, collection[SESSION]
    write_status(collection, mcp="127.0.0.1:9876")


def stop_mcp():
    global _OWNED_MCP
    if not _OWNED_MCP:
        return
    addon, previous, prior, _session = _OWNED_MCP
    bpy.ops.blmcp.server_stop()
    prefs = bpy.context.preferences.addons[addon].preferences
    prefs.host, prefs.port, prefs.use_autostart = prior
    if not previous:
        addon_utils.disable(addon, default_set=True)
    _OWNED_MCP = None


def normals_match(a, b):
    # Blender stores custom split normals in a compact, quantized encoding.
    # Reassigning an unchanged normal can move it by a few encoder steps.
    return (Vector(a) - Vector(b)).length_squared <= 2.5e-7


def read_geometry(obj):
    mesh = obj.data
    ids = mesh.attributes.get(VERTEX_ID)
    if ids is None or ids.domain != "POINT" or ids.data_type not in ("FLOAT", "INT"):
        raise ValueError(f"{obj.name} lost its POD vertex identifiers.")
    order = [int(item.value) for item in ids.data]
    if len(set(order)) != len(order) or any(item.value != index for item, index in zip(ids.data, order)):
        raise ValueError(f"{obj.name} has duplicated or invalid POD vertex identifiers.")
    if any(len(poly.vertices) != 3 for poly in mesh.polygons):
        raise ValueError(f"{obj.name} has non-triangle faces.")
    faces = []
    for polygon in mesh.polygons:
        face = tuple(order[index] for index in polygon.vertices)
        faces.append(min(face, face[1:] + face[:1], face[2:] + face[:2]))
    positions = {str(index): (v.co.x, v.co.z, -v.co.y) for index, v in zip(order, mesh.vertices)}
    texture_coordinates = {}
    if mesh.uv_layers:
        layer = mesh.uv_layers[0]
        for loop in mesh.loops:
            key = str(order[loop.vertex_index])
            value = tuple(layer.data[loop.index].uv)
            before = texture_coordinates.setdefault(key, value)
            if not close(before, value):
                raise ValueError(f"{obj.name} has a UV seam that needs a new POD vertex.")
    normals = {}
    split = set()
    for loop, normal in zip(mesh.loops, mesh.corner_normals):
        key = str(order[loop.vertex_index])
        v = normal.vector
        sample = (v.x, v.z, -v.y)
        if not normals_match(normals.setdefault(key, sample), sample):
            split.add(key)
    return {"faces": sorted(faces), "positions": positions, "uv": texture_coordinates,
            "normals": normals, "split_normals": sorted(split)}


def collect_bind_probes(obj):
    shape_keys = obj.data.shape_keys
    if shape_keys is None:
        return {}
    keys = shape_keys.key_blocks
    basis = keys[0]
    probes = [keys.get(name) for name in ("RubyBindX", "RubyBindY", "RubyBindZ")]
    if any(probe is None for probe in probes) or len(keys) != 4:
        raise ValueError(f"{obj.name} has unexpected POD bind probes.")
    result = {}
    ids = obj.data.attributes.get(VERTEX_ID)
    if ids is None:
        raise ValueError(f"{obj.name} is missing source vertex IDs for its bind probes.")
    for i, item in enumerate(ids.data):
        columns = []
        for probe in probes:
            delta = (probe.data[i].co - basis.data[i].co) / 16
            columns.append((delta.x, delta.z, -delta.y))
        mat = Matrix(columns).transposed()
        # Keep the viewport usable even if some bind transforms collapse.
        # Returning an edit to a collapsed vertex is rejected explicitly.
        if abs(mat.determinant()) > 1e-7:
            result[str(int(item.value))] = [list(row) for row in mat.inverted()]
        else:
            result[str(int(item.value))] = None
    return result


def inventory(collection):
    result = {}
    for obj in collection.all_objects:
        if obj.type != "MESH" or "rubyforge_mesh_slot" not in obj:
            continue
        node = str(obj["rubyforge_mesh_slot"])
        if node in result:
            raise ValueError("Duplicate POD mesh node. Return edits on the imported object.")
        result[node] = {"mesh": obj["ruby_pod_mesh"], "geometry": read_geometry(obj),
                        "transform": [list(row) for row in obj.matrix_basis]}
    return result


def changed_vertices(pod, baseline, current):
    changes = {}
    uvs = {}
    warnings = []
    if set(baseline) != set(current):
        raise ValueError("The set of POD mesh nodes changed. Return edits on the imported meshes.")
    for node, record in baseline.items():
        mesh = record["mesh"]
        old, new = record["geometry"], current[node]["geometry"]
        if (mesh != current[node]["mesh"] or old["faces"] != [list(face) for face in new["faces"]]
                or set(old["positions"]) != set(new["positions"])):
            raise ValueError("POD topology or vertex identity changed. Keep the original triangles and vertex IDs.")
        if record["transform"] != current[node]["transform"]:
            warnings.append(f"Object transform on POD node {node} was kept from the original.")
        for vertex, before in old["positions"].items():
            after = new["positions"][vertex]
            if close(before, after):
                continue
            index = int(vertex)
            source = pod.vertex(mesh, index)
            bridge = record.get("bind_inverse", {})
            if vertex in bridge and bridge[vertex] is not None:
                delta = Vector(after) - Vector(before)
                value = tuple(Vector(source) + Matrix(bridge[vertex]) @ delta)
            elif vertex not in bridge and close(source, before):
                value = after
            else:
                raise ValueError(f"POD mesh {mesh} has a non-reversible bind transform at vertex {index}.")
            key = (mesh, index)
            if key in changes and not close(changes[key], value):
                raise ValueError(f"Instances of POD mesh {mesh} contain conflicting vertex edits.")
            changes[key] = value
        if set(old["uv"]) != set(new["uv"]):
            raise ValueError("The first POD UV set was added or removed.")
        for vertex, before in old["uv"].items():
            after = new["uv"][vertex]
            if close(before, after):
                continue
            index = int(vertex)
            if not close(pod.vertex(mesh, index, 6010, 2), before):
                raise ValueError("Blender's UV set differs from the source POD.")
            key = (mesh, index)
            if key in uvs and not close(uvs[key], after):
                raise ValueError(f"Instances of POD mesh {mesh} contain conflicting UV edits.")
            uvs[key] = after
    return changes, uvs, warnings



def changed_normals(pod, before, after):
    changes = {}
    for node, record in before.items():
        mesh = record["mesh"]
        old, new = record["geometry"], after[node]["geometry"]
        for vertex, previous in old.get("normals", {}).items():
            current = new["normals"].get(vertex)
            if current is None or normals_match(previous, current):
                continue
            if vertex in new["split_normals"] or vertex in old.get("split_normals", []):
                raise ValueError("A custom normal split requires a separate POD vertex.")
            index = int(vertex)
            source = Vector(pod.vertex(mesh, index, 6007, 3))
            if source.length < 1e-7:
                raise ValueError("This POD vertex has a degenerate source normal.")
            maps = record.get("bind_inverse", {})
            if vertex in maps:
                if maps[vertex] is None:
                    raise ValueError("This vertex has a non-reversible bind transform.")
                inverse = Matrix(maps[vertex])
                expected = (inverse.inverted() @ source).normalized()
                value = tuple((inverse @ Vector(current)).normalized())
            else:
                expected = source.normalized()
                value = tuple(Vector(current).normalized())
            if not normals_match(previous, expected):
                raise ValueError("The Blender normal has no matching float normal in the source POD.")
            key = (mesh, index)
            if key in changes and not close(changes[key], value):
                raise ValueError("Instances contain conflicting normal edits.")
            changes[key] = value
    return changes

def open_session(context, directory):
    path, info = request(directory)
    if collection_for(context.scene):
        raise ValueError("This Blender scene already contains a RubyForge session.")
    if info["format"] == "pod":
        Pod((path / "source.pod").read_bytes())
    model = path / "input.glb" if info["format"] == "pod" else Path(info["source"])
    imported = []
    glb_clips = {}
    if info.get("clips"):
        library = path / "library.glb"
        imported = assemble_clip_library(model, info["selected_clip"],
            [(item["name"], path / item["file"]) for item in info["clips"]], library)
        model = library
    existing = set(bpy.data.objects)
    if info["format"] == "pod":
        fps = float(info["fps"])
        context.scene.render.fps = max(1, min(32767, round(fps)))
        context.scene.render.fps_base = context.scene.render.fps / fps
    result = bpy.ops.import_scene.gltf(filepath=str(model), merge_vertices=False,
                                      disable_bone_shape=True)
    objects = [obj for obj in bpy.data.objects if obj not in existing]
    if "FINISHED" not in result or not objects:
        raise ValueError("Blender could not import the model.")
    collection = bpy.data.collections.new("RubyForge · " + info["name"])
    context.scene.collection.children.link(collection)
    collection[SESSION] = str(path)
    if info.get("checkpoint"):
        collection["rubyforge_checkpoint"] = info["checkpoint"]
    collection["rubyforge_clips"] = json.dumps(imported)
    if imported:
        collection["rubyforge_active_clip"] = imported[0]
    for obj in objects:
        # Link before removing Blender's import collections to preserve hierarchy.
        collection.objects.link(obj)
        for linked in tuple(obj.users_collection):
            if linked != collection:
                linked.objects.unlink(obj)
    if not imported and info["format"] == "glb":
        document, _ = read_glb(model)
        imported = [item["name"] for item in document.get("animations", ()) if item.get("name")]
        glb_clips = document.get("extras", {}).get("rubyforge_clip_state", {})
        if isinstance(glb_clips, dict):
            ordered = glb_clips.get("order", [])
            if not isinstance(ordered, list):
                ordered = []
            imported = [n for n in ordered if n in imported] + [n for n in imported if n not in ordered]
        else:
            glb_clips = {}
    imported = discover_clips(collection, imported)
    drafts = glb_clips.get("drafts", {})
    for name, end in (drafts.items() if isinstance(drafts, dict) else ()):
        if name not in imported or type(end) is not int or not 1 <= end <= 10000:
            continue
        for action in {strip.action for _, strip in named_tracks(collection, name)}:
            action["rubyforge_draft_end"] = end
            for curves, curve in list(action_curves(action)):
                curves.remove(curve)
    selected = glb_clips.get("active")
    if selected in imported:
        activate_clip(collection, selected)
    if info["format"] == "pod":
        # Blender can move a skinned mesh out from under its glTF node.
        # Mesh data extras survive that relocation.
        bind_maps = {}
        for obj in collection.all_objects:
            if not info.get("motion_only") and obj.type == "MESH" and "ruby_pod_mesh" in obj.data:
                obj["ruby_pod_mesh"] = obj.data["ruby_pod_mesh"]
                obj["rubyforge_mesh_slot"] = len(bind_maps)
                bind_maps[str(len(bind_maps))] = collect_bind_probes(obj)
        for obj in collection.all_objects:
            if obj.type == "MESH" and "rubyforge_mesh_slot" in obj and obj.data.shape_keys:
                obj.shape_key_clear()
        geometry = inventory(collection)
        for node, transform in bind_maps.items():
            geometry[node]["bind_inverse"] = transform
        atomic_write(path / "geometry.json", json.dumps(geometry).encode())
        if tracks(path / "input.glb"):
            export_collection(context, collection, path / "baseline.glb", only_active=bool(imported))
    fit_clip_timeline(context.scene, collection)
    if info.get("checkpoint") and info["format"] == "pod":
        collection["rubyforge_source_signatures"] = json.dumps({
            name: clip_signature(collection, name) for name in imported
        })
    write_status(collection, clips=len(imported) or int((path / "baseline.glb").is_file()),
                 textures=info.get("textures", 0), mcp="off", dirty=False,
                 rig=info.get("rig", ""), texture_sources=info.get("texture_sources", 0),
                 missing_textures=info.get("missing_textures", []),
                 geometry=session_summary(context))
    if info.get("mcp"):
        try:
            start_mcp(context, collection)
        except (RuntimeError, ValueError) as error:
            write_status(collection, mcp=str(error))
    meshes = [obj for obj in collection.all_objects if obj.type == "MESH"]
    if meshes and not bpy.app.background:
        bpy.ops.object.select_all(action="DESELECT")
        for obj in meshes:
            obj.select_set(True)
        context.view_layer.objects.active = meshes[0]
        for area in context.window.screen.areas:
            if area.type != "VIEW_3D":
                continue
            region = next((item for item in area.regions if item.type == "WINDOW"), None)
            if region:
                with context.temp_override(area=area, region=region):
                    bpy.ops.view3d.view_selected(use_all_regions=False)
    save_checkpoint(context, collection)
    if info.get("motion_only") and not bpy.app.background and context.screen and not context.screen.is_animation_playing:
        if bpy.ops.screen.animation_play.poll():
            bpy.ops.screen.animation_play()
    return collection


def publish_pod_clip(context, collection, path, info, name, sibling=None, patched_source=None):
    scene = context.scene
    frames = scene.frame_end - scene.frame_start + 1
    if not 2 <= frames <= 10001:
        raise ValueError("Choose a clip range between 2 and 10,001 frames.")
    source_pod = Pod((path / "source.pod").read_bytes())
    pod = Pod((path / sibling["pod"]).read_bytes()) if sibling else (
        Pod(patched_source) if patched_source is not None else source_pod)
    fps = float(info["fps"])
    clip_rate = float(sibling.get("fps") or fps) if sibling else fps
    rate = scene.render.fps / scene.render.fps_base
    if not math.isclose(rate, fps, rel_tol=1e-5):
        raise ValueError(f"Set the timeline frame rate to the source POD rate ({fps:g} fps).")
    sample_count = max(2, round((frames - 1) * clip_rate / fps) + 1)
    if sample_count > 10001 or sample_count * len(pod.nodes) > 500_000:
        raise ValueError("This clip has too many samples. Shorten its frame range.")
    active = scene.frame_current
    preview = path / "clip-preview.glb"
    try:
        scene.frame_set(scene.frame_start)
        export_collection(context, collection, preview, clip_export=True)
    finally:
        scene.frame_set(active)
    document, _ = read_glb(preview)
    motion = tracks(preview)
    # Convert display frames to the target POD's native sample rate.
    times = [frame / clip_rate for frame in range(sample_count)]
    names = {}
    if sibling:
        for index in range(len(pod.nodes)):
            node_name = pod.node_name(index)
            names[node_name] = None if node_name in names else index
    channels = {}
    for node in document["nodes"]:
        source_index = node.get("extras", {}).get("ruby_pod_node")
        if type(source_index) is not int or not 0 <= source_index < len(source_pod.nodes):
            continue
        index = names.get(source_pod.node_name(source_index)) if sibling else source_index
        if index is None:
            continue
        if index in channels:
            raise ValueError("Multiple Blender nodes map to the same POD source node.")
        if "matrix" in node:
            raise ValueError(f"{node.get('name', index)} exports a matrix instead of a TRS transform.")
        channels[index] = {}
        for kind, identity in (("translation", (0, 0, 0)), ("rotation", (0, 0, 0, 1)), ("scale", (1, 1, 1))):
            animated = motion.get((source_index, kind))
            rotation = kind == "rotation"
            keys = ([sample(animated, t, rotation) for t in times] if animated else
                    [tuple(node.get(kind, identity))] * sample_count)
            if rotation:
                native = []
                for x, y, z, w in keys:
                    length = math.hypot(x, y, z, w)
                    if length <= 1e-8:
                        raise ValueError("The baked clip contains a zero-length rotation.")
                    q = (-x / length, -y / length, -z / length, w / length)
                    if native and sum(a * b for a, b in zip(native[-1], q)) < 0:
                        q = tuple(-v for v in q)
                    native.append(q)
                keys = native
            channels[index][kind] = keys
    output = pod.with_clip(sample_count, channels, motion_only=patched_source is None)
    if len(output) > 512 * 1024 * 1024:
        raise ValueError("The baked POD exceeds Ruby's asset size limit.")
    output_name = f"clip-{uuid4().hex}.pod"
    atomic_write(path / output_name, output)
    return {"status": "ready", "message": f"{name} · {sample_count} animation frames baked.",
            "clip": name, "clip_output": output_name, "frames": sample_count,
            "target": "sibling" if sibling else "new_clip" if patched_source is None else "source"}


def publish(context, include_normals=False):
    collection = collection_for(context.scene)
    if collection is None:
        raise ValueError("Open a RubyForge session first.")
    path, info = request(collection[SESSION])
    if context.screen and context.screen.is_animation_playing:
        bpy.ops.screen.animation_cancel(restore_frame=False)
    active_name = collection.get("rubyforge_active_clip", "")
    authored = json.loads(collection.get("rubyforge_authored_clips", "[]"))
    source_clip = info.get("selected_clip", "")
    sibling = next((item for item in info.get("clips", []) if item["name"] == active_name and "pod" in item), None)
    signatures = json.loads(collection.get("rubyforge_source_signatures", "{}"))
    active_changed = active_name in signatures and signatures[active_name] != clip_signature(collection, active_name)
    previous = path / "result.json"
    previous_clip = json.loads(previous.read_bytes()).get("clip_output") if previous.exists() else None
    for obj in collection.all_objects:
        if obj.type == "MESH" and obj.mode == "EDIT":
            obj.update_from_editmode()
    if info["format"] == "pod" and sibling:
        if active_changed:
            details = publish_pod_clip(context, collection, path, info, active_name, sibling)
        else:
            # Submitting the byte-exact snapshot also supports Undo back to
            # the first pose after this session has saved a sibling.
            output_name = f"clip-{uuid4().hex}.pod"
            atomic_write(path / output_name, (path / sibling["pod"]).read_bytes())
            details = {"status": "ready", "target": "sibling", "clip": active_name,
                       "clip_output": output_name, "message": "Restored the session's original clip."}
    elif info["format"] == "pod" and (active_name in authored or (
            info.get("checkpoint") and active_name and active_name != source_clip and
            not any(item["name"] == active_name for item in info.get("clips", ())) and
            active_name not in signatures)):
        details = publish_pod_clip(context, collection, path, info, active_name)
    elif info["format"] == "glb":
        preview = path / "preview.glb"
        export_collection(context, collection, preview)
        names = clip_names(collection)
        if names:
            document, binary = read_glb(preview)
            drafts = {}
            for name in names:
                actions = {strip.action for _, strip in named_tracks(collection, name)}
                if actions and all(not action_has_keys(action) for action in actions):
                    drafts[name] = max(action.get("rubyforge_draft_end", 24) for action in actions)
            document.setdefault("extras", {})["rubyforge_clip_state"] = {
                "order": names, "active": active_name, "drafts": drafts,
            }
            write_glb(preview, document, binary)
        os.replace(preview, path / "output.glb")
        details = {"status": "ready", "message": "GLB export is ready for review."}
    else:
        pod = Pod((path / "source.pod").read_bytes())
        before = json.loads((path / "geometry.json").read_text(encoding="utf-8"))
        current = inventory(collection)
        vertices, uvs, warnings = changed_vertices(pod, before, current)
        normals = changed_normals(pod, before, current) if include_normals else {}
        samples = {}
        skipped = []
        baseline = path / "baseline.glb"
        if baseline.is_file():
            with selected_clip_for_export(collection):
                export_collection(context, collection, path / "preview.glb",
                                  only_active=bool(json.loads(collection.get("rubyforge_clips", "[]"))))
            samples, skipped = patch_animation(pod, tracks(path / "input.glb"),
                                               tracks(baseline), tracks(path / "preview.glb"))
            warnings += skipped
        edits = path / "samples.json"
        if edits.is_file():
            for node, kind, index, value in json.loads(edits.read_text(encoding="utf-8")):
                samples[node, kind, index] = value
        output, mesh_count, animation_count, uv_count, normal_count = pod.apply(vertices, samples, uvs, normals)
        summary = [f"{count} {label}" for count, label in (
            (mesh_count, "positions"), (uv_count, "UVs"), (normal_count, "normals"),
            (animation_count, "animation samples")) if count]
        status = "ready" if summary else "blocked" if warnings else "unchanged"
        if summary:
            message = "Changed " + ", ".join(summary) + "."
        elif warnings:
            message = "No compatible POD changes could be saved. See the export details."
        else:
            message = "No source asset changes. Keyframe a pose or edit the source geometry."
        details = {"status": status, "message": message, "target": "source",
                   "clip": active_name, "report": {"positions": mesh_count, "uvs": uv_count,
                              "normals": normal_count, "samples": animation_count},
                   "warnings": warnings}
        if active_changed and active_name == source_clip and skipped and not edits.is_file():
            # Existing layout can only patch its indexed channels. Bake
            # changed timing and new channels while keeping the source mesh.
            details = publish_pod_clip(context, collection, path, info, active_name, patched_source=output)
            details["message"] += " " + message if summary else ""
            details["report"] = {"frames": details["frames"], "positions": mesh_count,
                                 "uvs": uv_count, "normals": normal_count}
            details["warnings"] = [w for w in warnings if w not in skipped]
        else:
            atomic_write(path / "output.pod", output)
    _DIRTY.pop(collection[SESSION], None)
    write_status(collection, dirty=details["status"] in ("blocked", "error"), last_review=details["status"],
                 geometry=session_summary(context))
    atomic_write(path / "result.json", json.dumps(details).encode())
    if previous_clip and re.fullmatch(r"clip-[a-f0-9]{32}\.pod", previous_clip):
        (path / previous_clip).unlink(missing_ok=True)
    return details


def submit(context, include_normals=False, checkpoint=False, as_glb=False):
    collection = collection_for(context.scene)
    if collection is None:
        raise ValueError("Open a RubyForge session first.")
    path, info = request(collection[SESSION])
    revision = f"{time.time_ns()}-{uuid4().hex}"
    try:
        if checkpoint:
            for obj in collection.all_objects:
                if obj.type == "MESH" and obj.mode == "EDIT":
                    obj.update_from_editmode()
            save_checkpoint(context, collection)
        if as_glb:
            if not info.get("checkpoint"):
                raise ValueError("Open the model from Ruby to save a GLB copy.")
            export_collection(context, collection, path / "copy.glb")
            result = {"status": "ready", "target": "glb_copy", "message": "Exported geometry and animation as GLB."}
        else:
            result = publish(context, include_normals)
    except (OSError, ValueError, KeyError, RuntimeError, OverflowError) as error:
        result = {"status": "error", "message": str(error)}
    if info.get("checkpoint"):
        if result["status"] == "unchanged" and info["format"] == "pod":
            result["status"] = "ready"  # Ruby compares against the last acknowledged write.
            result["message"] = "Restored the session's original asset."
        if result["status"] == "ready":
            ext = "pod" if info["format"] == "pod" and not as_glb else "glb"
            asset = "copy.glb" if as_glb else result.get("clip_output", f"output.{ext}")
            os.replace(path / asset, path / f"save-{revision}.{ext}")
        result.setdefault("target", "source")
        result["revision"] = revision
        _SAVE_UI[collection[SESSION]] = {"pending": revision, "status": "pending",
                                        "message": "Waiting for Ruby to acknowledge the save."}
        if context.screen:
            for area in context.screen.areas:
                if area.type == "VIEW_3D":
                    area.tag_redraw()
        write_status(collection, submitted=revision)
        atomic_write(path / f"save-{revision}.json", json.dumps(result).encode())
    atomic_write(path / "result.json", json.dumps(result).encode())
    return result


class RUBYFORGE_OT_open(bpy.types.Operator):
    bl_idname = "rubyforge.open_session"
    bl_label = "Open RubyForge Session"
    filepath: bpy.props.StringProperty(subtype="FILE_PATH")
    filter_glob: bpy.props.StringProperty(default="request.json", options={"HIDDEN"})

    def invoke(self, context, _event):
        context.window_manager.fileselect_add(self)
        return {"RUNNING_MODAL"}

    def execute(self, context):
        try:
            open_session(context, Path(self.filepath).parent)
        except (OSError, ValueError, KeyError, RuntimeError) as error:
            self.report({"ERROR"}, str(error))
            return {"CANCELLED"}
        return {"FINISHED"}


class RUBYFORGE_OT_publish(bpy.types.Operator):
    bl_idname = "rubyforge.publish"
    bl_label = "Save to Ruby"
    as_glb: bpy.props.BoolProperty(name="Save as GLB Copy", default=False)
    include_normals: bpy.props.BoolProperty(name="Include Changed POD Normals", default=False)

    @classmethod
    def poll(cls, context):
        return bool(context.scene and collection_for(context.scene))

    def execute(self, context):
        try:
            result = submit(context, self.include_normals, checkpoint=True, as_glb=self.as_glb)
        except (OSError, ValueError, KeyError, RuntimeError, OverflowError) as error:
            collection = collection_for(context.scene)
            if collection:
                try:
                    target = Path(collection[SESSION]) / "result.json"
                    atomic_write(target, json.dumps({"status": "error", "message": str(error)}).encode())
                except OSError:
                    pass
            self.report({"ERROR"}, str(error))
            return {"CANCELLED"}
        if result["status"] == "error":
            self.report({"ERROR"}, result["message"])
            return {"CANCELLED"}
        self.report({"WARNING"} if result.get("warnings") else {"INFO"}, result["message"])
        return {"FINISHED"}



def update_sample(operator, context):
    collection = collection_for(context.scene)
    if not collection:
        return
    try:
        path = Path(collection[SESSION])
        pod = Pod((path / "source.pod").read_bytes())
        values = pod.sample(operator.node, operator.channel, operator.index)
        edits = path / "samples.json"
        if edits.is_file():
            for node, channel, index, pending in json.loads(edits.read_text(encoding="utf-8")):
                if (node, channel, index) == (operator.node, operator.channel, operator.index):
                    values = pending
                    break
        operator.values = ", ".join(format(value, ".9g") for value in values)
    except (OSError, ValueError, IndexError, KeyError):
        operator.values = ""


class RUBYFORGE_OT_sample(bpy.types.Operator):
    bl_idname = "rubyforge.edit_pod_sample"
    bl_label = "Edit a POD Sample"
    bl_description = "Queue an edit in the original POD node's coordinate system"

    node: bpy.props.IntProperty(name="Source Node ID", min=0, update=update_sample)
    channel: bpy.props.EnumProperty(name="Channel", items=[
        ("translation", "Translation", "POD node-local translation"),
        ("rotation", "Rotation", "POD XYZW quaternion"),
        ("scale", "Scale", "POD node-local scale XYZ")], update=update_sample)
    index: bpy.props.IntProperty(name="Stored Sample Index", min=0, update=update_sample)
    values: bpy.props.StringProperty(name="Values")

    def invoke(self, context, _event):
        target = context.active_pose_bone or context.active_object
        if target and "ruby_pod_node" in target:
            self.node = target["ruby_pod_node"]
        update_sample(self, context)
        return context.window_manager.invoke_props_dialog(self)

    def draw(self, context):
        layout = self.layout
        for name in ("node", "channel", "index", "values"):
            layout.prop(self, name)
        layout.label(text="Source coordinates. Rotation uses XYZW.")
        layout.label(text="Send edits to Ruby to apply the queued sample.")

    def execute(self, context):
        try:
            path = Path(collection_for(context.scene)[SESSION])
            pod = Pod((path / "source.pod").read_bytes())
            previous = pod.sample(self.node, self.channel, self.index)
            values = tuple(float(value) for value in self.values.split(","))
            if len(previous) != len(values) or not all(math.isfinite(value) for value in values):
                raise ValueError("Enter the complete sample as finite comma-separated values.")
            if self.channel == "rotation" and not math.isclose(sum(value * value for value in values),
                                                               1.0, abs_tol=1e-4):
                raise ValueError("Enter a unit POD quaternion in XYZW order.")
            # Reuse the byte validator before accepting the edit into the queue.
            key = (self.node, self.channel, self.index)
            pod.apply({}, {key: values})
            edits = path / "samples.json"
            entries = json.loads(edits.read_text(encoding="utf-8")) if edits.is_file() else []
            entries = [entry for entry in entries if tuple(entry[:3]) != key]
            if not close(previous, values):
                entries.append([*key, values])
            atomic_write(edits, json.dumps(entries).encode())
        except (OSError, ValueError, IndexError, KeyError, OverflowError) as error:
            self.report({"ERROR"}, str(error))
            return {"CANCELLED"}
        return {"FINISHED"}

class RUBYFORGE_OT_mcp(bpy.types.Operator):
    bl_idname = "rubyforge.mcp"
    bl_label = "Toggle Blender MCP"

    @classmethod
    def poll(cls, context):
        return bool(context.scene and collection_for(context.scene))

    def execute(self, context):
        collection = collection_for(context.scene)
        try:
            if _OWNED_MCP:
                stop_mcp()
                write_status(collection, mcp="off")
            else:
                start_mcp(context, collection)
        except (ValueError, RuntimeError) as error:
            self.report({"ERROR"}, str(error))
            return {"CANCELLED"}
        return {"FINISHED"}


class RUBYFORGE_OT_clip(bpy.types.Operator):
    bl_idname = "rubyforge.activate_clip"
    bl_label = "Activate RubyForge Clip"
    name: bpy.props.StringProperty()

    @classmethod
    def poll(cls, context):
        return bool(context.scene and collection_for(context.scene))

    def execute(self, context):
        collection = collection_for(context.scene)
        if self.name not in json.loads(collection.get("rubyforge_clips", "[]")):
            return {"CANCELLED"}
        activate_clip(collection, self.name)
        fit_clip_timeline(context.scene, collection)
        clip_status(context, collection)
        return {"FINISHED"}


class RUBYFORGE_OT_create_clip(bpy.types.Operator):
    """Create an independent RubyForge animation on the current model"""
    bl_idname = "rubyforge.create_clip"
    bl_label = "Create Animation"
    bl_options = {"REGISTER", "UNDO"}

    name: bpy.props.StringProperty(name="Clip Name")
    mode: bpy.props.EnumProperty(items=(
        ("BLANK", "Blank from Rig", "Start with an empty action"),
        ("COPY", "Duplicate Selected", "Copy the selected clip and its keys"),
    ), options={"HIDDEN"})

    @classmethod
    def poll(cls, context):
        return bool(context.scene and collection_for(context.scene))

    def invoke(self, context, _event):
        return context.window_manager.invoke_props_dialog(self)

    def draw(self, _context):
        self.layout.prop(self, "name")

    def execute(self, context):
        try:
            create_clip(context, self.name, duplicate=self.mode == "COPY")
        except (OSError, ValueError, RuntimeError) as error:
            self.report({"ERROR"}, str(error))
            return {"CANCELLED"}
        return {"FINISHED"}


class RUBYFORGE_OT_copy_report(bpy.types.Operator):
    bl_idname = "rubyforge.copy_report"
    bl_label = "Copy Save Report"

    def execute(self, context):
        collection = collection_for(context.scene)
        if collection is None:
            return {"CANCELLED"}
        directory = Path(collection[SESSION])
        report = {}
        for name in ("session", "result", "receipt"):
            file = directory / (name + ".json")
            if file.is_file():
                report[name] = json.loads(file.read_bytes())
        context.window_manager.clipboard = json.dumps(report, indent=2)
        return {"FINISHED"}


class RUBYFORGE_MT_clips(bpy.types.Menu):
    bl_label = "POD Animation Clips"

    def draw(self, context):
        collection = collection_for(context.scene)
        for name in json.loads(collection.get("rubyforge_clips", "[]")):
            self.layout.operator("rubyforge.activate_clip", text=name).name = name


def draw_rubyforge_menu(self, _context):
    self.layout.operator("rubyforge.open_session")
    self.layout.operator("rubyforge.publish")
    self.layout.operator("rubyforge.mcp")


class RUBYFORGE_PT_bridge(bpy.types.Panel):
    bl_label = "RubyForge"
    bl_space_type = "VIEW_3D"
    bl_region_type = "UI"
    bl_category = "Ruby"

    def draw(self, context):
        layout = self.layout
        collection = collection_for(context.scene)
        if collection:
            directory = Path(collection[SESSION])
            layout.operator("rubyforge.publish", text="Save to Ruby", icon="FILE_TICK")
            save = _SAVE_UI.get(collection[SESSION])
            if save:
                box = layout.box()
                icon = "ERROR" if save["status"] in ("blocked", "error") else "INFO"
                for i, line in enumerate(textwrap.wrap(save["message"], width=40)):
                    box.label(text=line, icon=icon if i == 0 else "NONE")
                if save.get("warnings"):
                    box.label(text=f"{len(save['warnings'])} export warnings", icon="INFO")
            if clip_names(collection):
                layout.menu(RUBYFORGE_MT_clips, text=collection.get("rubyforge_active_clip", "Animation Clips"))
            row = layout.row(align=True)
            row.operator("rubyforge.create_clip", text="Blank Clip").mode = "BLANK"
            copy = row.row(align=True)
            copy.enabled = bool(clip_names(collection))
            copy.operator("rubyforge.create_clip", text="Duplicate Clip").mode = "COPY"
            if (directory / "source.pod").is_file():
                if not any("rubyforge_mesh_slot" in obj for obj in collection.all_objects):
                    layout.label(text="Motion only. Edit meshes on the base rig.")
                layout.operator("rubyforge.edit_pod_sample")
                layout.operator("rubyforge.publish", text="Save Including Normals").include_normals = True
            if collection.get("rubyforge_checkpoint"):
                layout.operator("rubyforge.publish", text="Save GLB Copy").as_glb = True
            layout.operator("rubyforge.copy_report")
            layout.operator("rubyforge.mcp", text="Stop Blender MCP" if _OWNED_MCP else "Start Blender MCP")
        else:
            layout.operator("rubyforge.open_session")


CLASSES = (RUBYFORGE_OT_open, RUBYFORGE_OT_publish, RUBYFORGE_OT_sample,
           RUBYFORGE_OT_mcp, RUBYFORGE_OT_clip, RUBYFORGE_OT_create_clip, RUBYFORGE_OT_copy_report, RUBYFORGE_MT_clips, RUBYFORGE_PT_bridge)


def register():
    for cls in CLASSES:
        bpy.utils.register_class(cls)
    bpy.types.VIEW3D_MT_object.append(draw_rubyforge_menu)
    bpy.app.handlers.depsgraph_update_post.append(model_changes)
    bpy.app.handlers.save_post.append(save_status)
    bpy.app.handlers.undo_post.append(sync_clip_history)
    bpy.app.handlers.redo_post.append(sync_clip_history)
    bpy.app.timers.register(publish_status_updates, persistent=True)


def unregister():
    stop_mcp()
    bpy.types.VIEW3D_MT_object.remove(draw_rubyforge_menu)
    bpy.app.handlers.depsgraph_update_post.remove(model_changes)
    bpy.app.handlers.save_post.remove(save_status)
    bpy.app.handlers.undo_post.remove(sync_clip_history)
    bpy.app.handlers.redo_post.remove(sync_clip_history)
    if bpy.app.timers.is_registered(publish_status_updates):
        bpy.app.timers.unregister(publish_status_updates)
    for cls in reversed(CLASSES):
        bpy.utils.unregister_class(cls)
