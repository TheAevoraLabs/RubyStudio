# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare Blender and Ruby GLB animation channels in the source POD basis."""

import bisect
import json
import math
import struct
from pathlib import Path

from .pod_patch import close


def read_glb(path):
    data = path.read_bytes()
    version, length = struct.unpack_from("<II", data, 4)
    if data[:4] != b"glTF" or version != 2 or length != len(data):
        raise ValueError("Expected a GLB 2.0 session asset.")
    json_len, chunk = struct.unpack_from("<I4s", data, 12)
    if chunk != b"JSON" or 20 + json_len > length:
        raise ValueError("Invalid GLB JSON chunk.")
    document = json.loads(data[20:20 + json_len])
    return document, memoryview(data)[28 + json_len:]


def write_glb(path, document, binary):
    encoded = json.dumps(document, separators=(",", ":")).encode()
    encoded += b" " * (-len(encoded) % 4)
    binary_length = len(binary) + (-len(binary) % 4)
    with Path(path).open("wb") as output:
        output.write(struct.pack("<4sII", b"glTF", 2, 28 + len(encoded) + binary_length))
        output.write(struct.pack("<I4s", len(encoded), b"JSON"))
        output.write(encoded)
        output.write(struct.pack("<I4s", binary_length, b"BIN\0"))
        output.write(binary)
        output.write(b"\0" * (binary_length - len(binary)))


def accessor(document, binary, index):
    desc = document["accessors"][index]
    components = {"SCALAR": 1, "VEC3": 3, "VEC4": 4}[desc["type"]]
    if desc["componentType"] != 5126 or "sparse" in desc:
        raise ValueError("Unexpected Blender animation accessor format.")
    view = document["bufferViews"][desc["bufferView"]]
    start = view.get("byteOffset", 0) + desc.get("byteOffset", 0)
    stride = view.get("byteStride", components * 4)
    return tuple(struct.unpack_from(f"<{components}f", binary, start + i * stride)
                 for i in range(desc["count"]))


def tracks(path):
    document, binary = read_glb(path)
    found = {}
    for clip in document.get("animations", ()):
        for channel in clip["channels"]:
            target = channel["target"]
            node = document["nodes"][target["node"]]
            node_id = node.get("extras", {}).get("ruby_pod_node")
            if type(node_id) is not int:
                continue
            kind = target["path"]
            key = (node_id, kind)
            sampler = clip["samplers"][channel["sampler"]]
            mode = sampler.get("interpolation", "LINEAR")
            if key in found or mode not in ("LINEAR", "STEP"):
                raise ValueError("Animation edits need one clip per POD node and linear or step sampling.")
            times = tuple(t for t, in accessor(document, binary, sampler["input"]))
            values = accessor(document, binary, sampler["output"])
            if not times or len(times) != len(values) or any(a >= b for a, b in zip(times, times[1:])):
                raise ValueError("Invalid Blender animation timeline.")
            found[key] = (times, values, mode)
    return found


def sample(track, t, rotation):
    times, values, mode = track
    index = bisect.bisect_right(times, t + 1e-6) - 1
    if index < 0:
        return values[0]
    if index >= len(times) - 1 or mode == "STEP":
        return values[index]
    amount = max(0, (t - times[index]) / (times[index + 1] - times[index]))
    a, b = values[index], values[index + 1]
    if rotation:
        dot = sum(x * y for x, y in zip(a, b))
        if dot < 0:
            dot, b = -dot, tuple(-x for x in b)
        if dot < 0.9995:
            angle = math.acos(max(-1, min(1, dot)))
            return tuple((x * math.sin((1 - amount) * angle) + y * math.sin(amount * angle))
                         / math.sin(angle) for x, y in zip(a, b))
    value = tuple(x + (y - x) * amount for x, y in zip(a, b))
    if rotation:
        length = math.sqrt(sum(x * x for x in value))
        if length:
            value = tuple(x / length for x in value)
    return value


def matches(a, b, rotation):
    return close(a, b) or (rotation and close(a, tuple(-x for x in b)))


def quat_product(a, b):
    x, y, z, w = a
    i, j, k, h = b
    return (w*i + x*h + y*k - z*j, w*j - x*k + y*h + z*i,
            w*k + x*j - y*i + z*h, w*h - x*i - y*j - z*k)


def apply_sample_delta(native, baseline, edited, kind):
    if kind == "rotation":
        x, y, z, w = baseline
        delta = quat_product(edited, (-x, -y, -z, w))
        value = quat_product(delta, native)
        length = math.hypot(*value)
        return tuple(component / length for component in value) if length else native
    if kind == "scale" and all(abs(v) > 1e-8 for v in baseline):
        return tuple(n * e / b for n, b, e in zip(native, baseline, edited))
    return tuple(n + e - b for n, b, e in zip(native, baseline, edited))


def comparable_basis(expected, baseline, kind):
    if kind == "rotation":
        return min(math.dist(expected, baseline), math.dist(expected, tuple(-v for v in baseline))) < 0.01
    tolerance = 0.03 if kind == "translation" else 0.005
    return math.dist(expected, baseline) < tolerance


def patch_animation(pod, original, baseline, edited):
    changes = {}
    skipped = []
    for key in sorted(set(baseline) | set(edited)):
        before, after = baseline.get(key), edited.get(key)
        ref = original.get(key)
        node, kind = key
        rotation = kind == "rotation"

        def changed_at(times):
            return any(not matches(sample(before, t, rotation), sample(after, t, rotation), rotation)
                       for t in times)

        if before is None or after is None:
            skipped.append(f"Node {node} {kind} has an added or removed animation channel.")
            continue
        if not changed_at(sorted(set(before[0]) | set(after[0]))):
            continue
        channel = pod.channel(node, kind) if 0 <= node < len(pod.nodes) and kind in (
            "translation", "rotation", "scale") else None
        if channel is None or ref is None:
            skipped.append(f"Node {node} {kind} has no editable POD sample stream.")
            continue
        _, _, _, count, animated, native_keys = channel
        source_times, reference, _ = ref
        if (not matches((before[0][0], before[0][-1]), (after[0][0], after[0][-1]), False) or
                any(not comparable_basis(value, sample(before, t, rotation), kind)
                    for t, value in zip(source_times, reference))):
            skipped.append(f"Node {node} {kind} changed its clip range or uses a different rig basis.")
            continue
        patch = {}
        valid = True
        for frame, (t, expected) in enumerate(zip(source_times, reference)):
            key_index = min(native_keys[frame] if frame < len(native_keys) else frame, count - 1) if animated else 0
            raw = pod.sample(node, kind, key_index)
            game = (-raw[0], -raw[1], -raw[2], raw[3]) if rotation else raw
            if not matches(game, expected, rotation):
                valid = False
                break
            initial = sample(before, t, rotation)
            value = sample(after, t, rotation)
            raw_value = raw
            if not matches(value, initial, rotation):
                if rotation and sum(x * y for x, y in zip(value, initial)) < 0:
                    value = tuple(-x for x in value)
                adjusted = apply_sample_delta(game, initial, value, kind)
                raw_value = (-adjusted[0], -adjusted[1], -adjusted[2], adjusted[3]) if rotation else adjusted
            if key_index in patch and not close(raw_value, patch[key_index]):
                valid = False
                break
            patch[key_index] = raw_value
        if valid:
            # Changes that vanish when sampled at the original times cannot be
            # represented by the existing frame grid.
            if all(close(value, pod.sample(node, kind, index)) for index, value in patch.items()):
                skipped.append(f"Node {node} {kind} changed between original POD frames.")
            else:
                changes.update({(node, kind, i): value for i, value in patch.items()})
        else:
            skipped.append(f"Node {node} {kind} would need new samples or a different shared-key layout.")
    return changes, skipped


def assemble_clip_library(source, selected, clips, destination):
    """Append only animation accessors to a single, textured character rig."""
    from copy import deepcopy

    document, primary = read_glb(source)
    binary = bytearray(primary)
    if len(document["buffers"]) != 1:
        raise ValueError("Expected a self-contained Ruby POD export.")

    def parents(nodes):
        return {child: parent for parent, node in enumerate(nodes)
                for child in node.get("children", ())}

    nodes = document["nodes"]
    primary_parents = parents(nodes)
    by_name = {}
    for index, node in enumerate(nodes):
        name = node.get("name")
        if name:
            by_name[name] = index if name not in by_name else None
    animations = document.setdefault("animations", [])
    if animations:
        animations[0]["name"] = selected
    imported = [selected] if animations else []
    for name, path in clips:
        donor, payload = read_glb(path)
        donor_nodes = donor["nodes"]
        donor_parents = parents(donor_nodes)
        mapping = {}
        for index, node in enumerate(donor_nodes):
            primary_index = by_name.get(node.get("name"))
            if primary_index is None:
                continue
            parent = donor_parents.get(index)
            primary_parent = primary_parents.get(primary_index)
            donor_parent_name = donor_nodes[parent].get("name") if parent is not None else None
            primary_parent_name = nodes[primary_parent].get("name") if primary_parent is not None else None
            if donor_parent_name == primary_parent_name:
                mapping[index] = primary_index
        for clip in donor.get("animations", [])[:1]:
            channels = [deepcopy(channel) for channel in clip["channels"]
                        if channel["target"]["node"] in mapping]
            if not channels:
                continue
            accessor_ids = {}

            def append_accessor(index):
                if index not in accessor_ids:
                    item = deepcopy(donor["accessors"][index])
                    buf = deepcopy(donor["bufferViews"][item["bufferView"]])
                    start = buf.get("byteOffset", 0)
                    end = start + buf["byteLength"]
                    if buf["buffer"] != 0 or end > len(payload) or "sparse" in item:
                        raise ValueError("Invalid animation buffer in a Ruby POD export.")
                    binary.extend(b"\0" * (-len(binary) % 4))
                    buf["byteOffset"] = len(binary)
                    binary.extend(payload[start:end])
                    item["bufferView"] = len(document["bufferViews"])
                    document["bufferViews"].append(buf)
                    accessor_ids[index] = len(document["accessors"])
                    document["accessors"].append(item)
                return accessor_ids[index]

            samplers = []
            for channel in channels:
                channel["target"]["node"] = mapping[channel["target"]["node"]]
                sampler = deepcopy(clip["samplers"][channel["sampler"]])
                channel["sampler"] = len(samplers)
                for key in ("input", "output"):
                    sampler[key] = append_accessor(sampler[key])
                samplers.append(sampler)
            animations.append({"name": name, "channels": channels, "samplers": samplers})
            imported.append(name)
    binary.extend(b"\0" * (-len(binary) % 4))
    document["buffers"][0]["byteLength"] = len(binary)
    write_glb(destination, document, binary)
    return imported
