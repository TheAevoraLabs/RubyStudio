# SPDX-License-Identifier: GPL-3.0-or-later
"""Byte-preserving edits to the little-endian PowerVR POD 2.0 layout.

Only the known scene, mesh, node and CPODData containers are traversed.
Unknown payloads and their closing markers are retained in the source copy.
The block IDs and stream layout follow PVRTModelPOD.cpp and Ruby's POD reader.
"""

import math
import struct
from collections import defaultdict

END = 0x80000000
IDENTITY = (1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)
CHANNELS = {"translation": (5007, 3, 1), "rotation": (5008, 4, 2), "scale": (5009, 3, 4)}


def close(a, b):
    return len(a) == len(b) and all(math.isclose(x, y, abs_tol=2e-5, rel_tol=1e-6)
                                    for x, y in zip(a, b))


class Pod:
    def __init__(self, data):
        self.source = bytes(data)
        self.meshes = []
        self.nodes = []
        self._bounds = {}
        root, _ = self._blocks(0, None)
        if self._bytes(root, 1000, required=True).rstrip(b"\0") != b"AB.POD.2.0":
            raise ValueError("RubyForge supports little-endian POD 2.0.")
        scene = self._entry(root, 1001, required=True)
        if not isinstance(scene, dict):
            raise ValueError("Invalid POD scene.")
        self.scene = scene
        self.meshes = scene.get(2012, [])
        self.nodes = scene.get(2013, [])
        self.frames = self._integer(scene, 2009, default=0)
        self.fixed_point = bool(self._integer(scene, 2016, default=0) & 1)
        if (len(self.meshes) != self._integer(scene, 2004, default=0) or
                len(self.nodes) != self._integer(scene, 2005, default=0)):
            raise ValueError("POD object counts do not match its block table.")

    def _blocks(self, offset, parent):
        blocks = defaultdict(list)
        while offset < len(self.source):
            if len(self.source) - offset < 8:
                raise ValueError("Truncated POD header.")
            tag, length = struct.unpack_from("<II", self.source, offset)
            offset += 8
            if tag & END:
                if length:
                    raise ValueError("Invalid POD closing marker.")
                if tag == (parent or 0) | END:
                    return blocks, offset
                # PowerVR also emits a closing marker for scalar payloads.
                if not blocks.get(tag & ~END):
                    raise ValueError("Unexpected POD closing marker.")
                continue
            if length > len(self.source) - offset:
                raise ValueError("Truncated POD payload.")
            container = ((parent is None and tag == 1001)
                         or (parent == 1001 and 2010 <= tag <= 2015)
                         or (parent == 2012 and (tag == 6003 or 6006 <= tag <= 6013)))
            if container:
                if length:
                    raise ValueError("Unsupported length-prefixed POD container.")
                start = offset
                child, offset = self._blocks(offset, tag)
                self._bounds[id(child)] = (start, offset - 8)
                blocks[tag].append(child)
            else:
                blocks[tag].append((offset, length))
                offset += length
        if parent is not None:
            raise ValueError("Unterminated POD container.")
        return blocks, offset

    @staticmethod
    def _entry(block, tag, required=False):
        entries = block.get(tag, [])
        if len(entries) > 1 or (required and not entries):
            raise ValueError(f"Ambiguous or missing POD tag {tag}.")
        return entries[0] if entries else None

    def _bytes(self, block, tag, required=False):
        entry = self._entry(block, tag, required)
        return self.source[entry[0]:entry[0] + entry[1]] if entry is not None else b""

    def _integer(self, block, tag, default=None):
        data = self._bytes(block, tag, default is None)
        if not data and default is not None:
            return default
        if len(data) != 4:
            raise ValueError(f"Invalid integer at POD tag {tag}.")
        return struct.unpack("<I", data)[0]

    def node_name(self, node):
        return self._bytes(self.nodes[node], 5001).rstrip(b"\0").decode("utf-8", "replace")

    def vertex_stream(self, mesh_index, tag=6006, components=3):
        mesh = self.meshes[mesh_index]
        entries = mesh.get(tag, [])
        if not entries:
            raise ValueError("This POD mesh has no matching source vertex stream.")
        info = entries[0]  # The bridge exports the first UV set only.
        count = self._integer(mesh, 6000)
        if self._integer(info, 9000) != 1 or self._integer(info, 9001) != components:
            raise ValueError("This POD mesh uses a packed or incompatible vertex stream.")
        if tag == 6006:
            unpack = self._bytes(mesh, 6020)
            if unpack and (len(unpack) != 64 or struct.unpack("<16f", unpack) not in (IDENTITY, (0,) * 16)):
                raise ValueError("This POD mesh uses an unpack matrix.")
        start, length = self._entry(info, 9003, required=True)
        stride = self._integer(info, 9002)
        width = components * 4
        interleaved = self._entry(mesh, 6014)
        if interleaved is not None:
            offset = self._integer(info, 9003)
            start, length = interleaved
            if offset + width > stride or offset > length:
                raise ValueError("POD vertex data crosses its stride.")
            start += offset
            length -= offset
        if stride < width or (count and (count - 1) * stride + width > length):
            raise ValueError("POD vertex stream exceeds its payload.")
        return start, stride, count

    def vertex(self, mesh_index, vertex_index, tag=6006, components=3):
        start, stride, count = self.vertex_stream(mesh_index, tag, components)
        if not 0 <= vertex_index < count:
            raise ValueError("POD vertex ID is out of range.")
        return struct.unpack_from(f"<{components}f", self.source, start + vertex_index * stride)

    def channel(self, node_index, name):
        if self.fixed_point:
            return None
        node = self.nodes[node_index]
        tag, components, flag = CHANNELS[name]
        data = self._entry(node, tag)
        if data is None:
            return None
        if self._entry(node, 5011) is not None:
            return None  # Matrix tracks override TRS.
        offset, length = data
        stride = 7 if name == "scale" and length % 28 == 0 else components
        if length == 0 or length % (stride * 4):
            raise ValueError("Malformed POD animation sample stream.")
        count = length // (stride * 4)
        animated = bool(self._integer(node, 5012, default=0) & flag) and count > 1
        indices = self._bytes(node, 5013 + tag - 5007)
        if len(indices) % 4:
            raise ValueError("Malformed POD animation index stream.")
        keys = tuple(key for key, in struct.iter_unpack("<I", indices))
        return offset, stride * 4, components, count, animated, keys

    def sample(self, node_index, name, sample_index):
        value = self.channel(node_index, name)
        if value is None or not 0 <= sample_index < value[3]:
            raise ValueError("POD animation sample does not exist.")
        offset, stride, components = value[:3]
        return struct.unpack_from(f"<{components}f", self.source, offset + sample_index * stride)

    def with_clip(self, frames, channels, motion_only=True):
        """Write independent float TRS streams while retaining unrelated POD data."""
        if self.fixed_point or not channels or not 2 <= frames <= 10001:
            raise ValueError("This POD or clip frame range cannot be baked.")
        if not channels.keys() <= set(range(len(self.nodes))):
            raise ValueError("Clip channels do not match the source POD nodes.")

        def block(tag, payload):
            return struct.pack("<II", tag, len(payload)) + payload + struct.pack("<II", tag | END, 0)

        def replace(start, end, tags, replacements):
            output = bytearray()
            cursor = start
            while cursor < end:
                tag, size = struct.unpack_from("<II", self.source, cursor)
                stop = cursor + 8 + size
                if stop + 8 <= end and self.source[stop:stop + 8] == struct.pack("<II", tag | END, 0):
                    stop += 8
                if tag not in tags:
                    output.extend(self.source[cursor:stop])
                cursor = stop
            return output + replacements

        changes = []
        strip_geometry = motion_only and bool(self.meshes)
        if strip_geometry:
            # A new animation is a sibling motion asset even if it was
            # authored by opening the base model. Keep its node hierarchy.
            for tag in (2010, 2011, 2012, 2014, 2015):
                for item in self.scene.get(tag, ()):
                    first, last = self._bounds[id(item)]
                    changes.append((first - 8, last + 8, b""))
            for tag in (2002, 2003, 2004, 2006, 2007, 2008):
                count = self._entry(self.scene, tag)
                if count:
                    first, size = count
                    if size != 4:
                        raise ValueError(f"Invalid POD count at tag {tag}.")
                    changes.append((first, first + size, b"\0" * 4))
        for i, node in enumerate(self.nodes):
            values = channels.get(i)
            start, end = self._bounds[id(node)]
            tags = {5000, 5002} if strip_geometry else set()
            payload = bytearray()
            for tag in sorted(tags):
                payload.extend(block(tag, struct.pack("<i", -1)))
            if values is None:
                # A static, unmapped helper can retain its original local transform.
                if self._integer(node, 5012, 0) & 15:
                    raise ValueError(f"Animated POD node {self.node_name(i)} is missing from the Blender export.")
                if tags:
                    changes.append((start, end, replace(start, end, tags, payload)))
                continue
            if self._bytes(node, 5011):
                raise ValueError(f"POD node {self.node_name(i)} uses a matrix transform.")
            flags = self._integer(node, 5012, 0) & ~7
            for kind, (tag, width, flag) in CHANNELS.items():
                keys = values[kind]
                if len(keys) != frames or any(len(key) != width or not all(map(math.isfinite, key)) for key in keys):
                    raise ValueError("Invalid baked POD transform.")
                if all(close(keys[0], key) for key in keys[1:]):
                    keys = keys[:1]
                else:
                    flags |= flag
                if kind == "scale":
                    keys = [(*key, 0, 0, 0, 1) for key in keys]
                data = struct.pack(f"<{sum(map(len, keys))}f", *(v for key in keys for v in key))
                payload.extend(block(tag, data))
            payload.extend(block(5012, struct.pack("<I", flags)))
            tags.update((5007, 5008, 5009, 5012, 5013, 5014, 5015))
            changes.append((start, end, replace(start, end, tags, payload)))

        count = self._entry(self.scene, 2009)
        if count:
            start, size = count
            if size != 4:
                raise ValueError("Invalid POD frame count.")
            changes.append((start, start + size, struct.pack("<I", frames)))
        else:
            start = self._bounds[id(self.scene)][0]
            changes.append((start, start, block(2009, struct.pack("<I", frames))))
        output = bytearray(self.source)
        for start, end, data in sorted(changes, reverse=True):
            output[start:end] = data
        return bytes(output)

    def apply(self, vertices, samples, uvs=None, normals=None):
        output = bytearray(self.source)
        changed_vertices = changed_samples = changed_uvs = changed_normals = 0

        def write(offset, values, size):
            if len(values) != size or not all(math.isfinite(value) for value in values):
                raise ValueError("Edit contains invalid coordinates.")
            encoded = struct.pack(f"<{size}f", *values)
            if self.source[offset:offset + len(encoded)] == encoded:
                return False
            output[offset:offset + len(encoded)] = encoded
            return True

        for (mesh, vertex), values in vertices.items():
            start, stride, count = self.vertex_stream(mesh)
            if not 0 <= vertex < count:
                raise ValueError("POD vertex ID is out of range.")
            changed_vertices += write(start + vertex * stride, values, 3)
        for (mesh, vertex), values in (uvs or {}).items():
            start, stride, count = self.vertex_stream(mesh, 6010, 2)
            if not 0 <= vertex < count:
                raise ValueError("POD vertex ID is out of range.")
            changed_uvs += write(start + vertex * stride, values, 2)
        for (mesh, vertex), values in (normals or {}).items():
            start, stride, count = self.vertex_stream(mesh, 6007, 3)
            if not 0 <= vertex < count:
                raise ValueError("POD vertex ID is out of range.")
            changed_normals += write(start + vertex * stride, values, 3)
        for (node, name, sample), values in samples.items():
            stream = self.channel(node, name)
            if stream is None or not 0 <= sample < stream[3]:
                raise ValueError("POD animation sample does not exist.")
            start, stride, components = stream[:3]
            changed_samples += write(start + sample * stride, values, components)
        return output, changed_vertices, changed_samples, changed_uvs, changed_normals
