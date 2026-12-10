# SPDX-License-Identifier: GPL-3.0-or-later
"""Shared operations for the RubyForge CLI and typed MCP server."""

import hashlib
import math
import os
import stat
import tempfile
from contextlib import contextmanager
from datetime import datetime, timezone
from pathlib import Path
from uuid import uuid4

if __package__:
    from .pod_patch import CHANNELS, Pod
else:
    from pod_patch import CHANNELS, Pod


MAX_BYTES = 512 * 1024 * 1024
RUNTIME_FPS = 24
DEFAULTS = {"translation": (0, 0, 0), "rotation": (0, 0, 0, 1), "scale": (1, 1, 1)}


class CommandError(Exception):
    def __init__(self, code, message, hint, retryable=False):
        super().__init__(message)
        self.details = {"code": code, "message": message, "hint": hint, "retryable": retryable}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def read_pod(path):
    path = Path(path).expanduser()
    if not path.is_file():
        if not path.exists():
            raise FileNotFoundError(f"POD file does not exist: {path}")
        raise ValueError("Expected a regular POD file.")
    with path.open("rb") as stream:
        if not stat.S_ISREG(os.fstat(stream.fileno()).st_mode):
            raise ValueError("Expected a regular POD file.")
        data = stream.read(MAX_BYTES + 1)
    if len(data) > MAX_BYTES:
        raise ValueError("POD exceeds the RubyForge asset size limit.")
    return Pod(data)


@contextmanager
def asset_lock(path):
    # Keep the lock file inode stable across writers. The OS releases the
    # advisory lock if the publishing process exits before commit.
    with path.with_name("." + path.name + ".rubyforge.lock").open("a+b") as lock:
        try:
            if os.name == "nt":
                import msvcrt
                lock.seek(0)
                msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
            else:
                import fcntl
                fcntl.flock(lock.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError as error:
            raise CommandError("asset_busy", "Another process is publishing this asset.",
                               "Wait for that publish to finish, then retry.", True) from error
        yield


def atomic_write(path, data, mode):
    descriptor, name = tempfile.mkstemp(prefix="." + path.name + "-", dir=path.parent)
    try:
        with os.fdopen(descriptor, "wb") as output:
            output.write(data)
            output.flush()
            os.fsync(output.fileno())
        os.chmod(name, mode)
        os.replace(name, path)
    finally:
        Path(name).unlink(missing_ok=True)


def summary(pod):
    nodes = [node_summary(pod, i) for i in range(len(pod.nodes))]
    meshes = [{"index": i, "vertices": pod._integer(mesh, 6000, 0),
               "faces": pod._integer(mesh, 6001, 0)} for i, mesh in enumerate(pod.meshes)]
    authored_fps = pod._integer(pod.scene, 2017, 0) or None
    return {"sha256": digest(pod.source), "bytes": len(pod.source), "frames": pod.frames,
            "authored_fps": authored_fps, "recaver_playback_fps": RUNTIME_FPS,
            "recaver_duration_seconds": max(0, pod.frames - 1) / RUNTIME_FPS,
            "fixed_point": pod.fixed_point, "nodes": nodes, "meshes": meshes,
            "materials": len(pod.scene.get(2015, ())),
            "textures": [pod._bytes(block, 4000).rstrip(b"\0").decode(errors="replace")
                         for block in pod.scene.get(2014, ())]}


def parent_index(pod, index):
    value = pod._integer(pod.nodes[index], 5003, 0xFFFFFFFF)
    return -1 if value == 0xFFFFFFFF else value


def node_summary(pod, index):
    return {"index": index, "name": pod.node_name(index),
            "parent": parent_index(pod, index)}


def validate_pod(pod):
    checked = {-1}
    for index in range(len(pod.nodes)):
        current = index
        visited = set()
        while current not in checked:
            if not 0 <= current < len(pod.nodes) or current in visited:
                raise ValueError(f"POD node {index} has an invalid parent chain.")
            visited.add(current)
            current = parent_index(pod, current)
        checked.update(visited)
    return summary(pod)


def resolve_node(pod, name):
    matches = [i for i in range(len(pod.nodes)) if pod.node_name(i) == name]
    if len(matches) != 1:
        raise ValueError(f"Expected exactly one POD node named {name!r}, found {len(matches)}.")
    return matches[0]


def pod_info(pod):
    return summary(read_pod(pod))


def pod_validate(pod):
    return {"valid": True, **validate_pod(read_pod(pod))}


def pod_vertex(pod, mesh, index):
    return {"mesh": mesh, "index": index, "value": read_pod(pod).vertex(mesh, index)}


def sample_get(pod, node, channel, index):
    asset = read_pod(pod)
    return {"node": node, "channel": channel, "stored_sample_index": index,
            "value": asset.sample(resolve_node(asset, node), channel, index)}


def clip_list(pod):
    path = Path(pod).resolve()
    selected = read_pod(path)
    clips = []
    if selected.frames > 1:
        clips.append({"path": str(path), "name": path.stem, "frames": selected.frames,
                      "motion_only": not selected.meshes})
    for candidate in sorted(path.parent.iterdir(), key=lambda item: item.name.casefold()):
        if (candidate.suffix.lower() != ".pod" or
                not candidate.stem.casefold().startswith(path.stem.casefold() + "_")):
            continue
        try:
            clip = read_pod(candidate)
        except (OSError, ValueError):
            continue
        if not clip.meshes and clip.frames > 1:
            clips.append({"path": str(candidate), "name": candidate.stem, "frames": clip.frames,
                          "motion_only": True})
    return {"clips": clips, "recaver_playback_fps": RUNTIME_FPS}


def publish(path, transform, dry_run, expected_sha256=None, new=False):
    requested = Path(path).expanduser().absolute()
    if new and requested.is_symlink():
        raise ValueError("Choose a new, regular POD destination.")
    target = requested.resolve()
    if target.suffix.lower() != ".pod":
        raise ValueError("The destination must have a .pod extension.")
    if not target.parent.is_dir():
        raise ValueError("The destination directory does not exist.")

    def prepare():
        before = None if new else read_pod(target)
        if new and (target.exists() or requested.is_symlink()):
            raise ValueError("The clip destination already exists.")
        before_hash = digest(before.source) if before else None
        if expected_sha256 is not None and expected_sha256 != before_hash:
            raise CommandError("asset_changed", "The destination changed after review.",
                               "Inspect the asset and create a new preview.", True)
        output, changes = transform(before)
        validated = validate_pod(Pod(output))
        report = {"path": str(target), "dry_run": dry_run, "before_sha256": before_hash,
                  "after_sha256": validated["sha256"], "changes": changes,
                  "revision": None, "backup": None}
        return before, output, report

    if dry_run:
        return prepare()[2]

    with asset_lock(target):
        before, output, report = prepare()
        if before and output == before.source:
            return report
        revision = (datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ") +
                    "-" + uuid4().hex)
        report["revision"] = revision
        mode = stat.S_IMODE(target.stat().st_mode) if before else 0o644
        if before:
            if digest(read_pod(target).source) != report["before_sha256"]:
                raise CommandError("asset_changed", "The destination changed during publishing.",
                                   "Inspect the asset and create a new preview.", True)
            backup = target.with_name(f"{target.name}.{revision}.original")
            atomic_write(backup, before.source, mode)
            report["backup"] = str(backup)
            atomic_write(target, output, mode)
        else:
            # Atomic no-clobber publish even if an external tool creates the
            # file after the preview. A hard link keeps the temp file hidden.
            descriptor, temp = tempfile.mkstemp(prefix="." + target.name + "-", dir=target.parent)
            try:
                with os.fdopen(descriptor, "wb") as stream:
                    stream.write(output)
                    stream.flush()
                    os.fsync(stream.fileno())
                os.chmod(temp, mode)
                os.link(temp, target)
            finally:
                Path(temp).unlink(missing_ok=True)
        if digest(read_pod(target).source) != report["after_sha256"]:
            raise CommandError("verification_failed", "The published POD changed before verification.",
                               "Inspect the destination and its original backup.")
        return report


def pod_vertex_move(pod, mesh, index, value, relative=False, dry_run=True, expected_sha256=None):
    def transform(asset):
        before = asset.vertex(mesh, index)
        target = tuple(a + b for a, b in zip(before, value)) if relative else value
        output, *_ = asset.apply({(mesh, index): target}, {})
        after = Pod(output).vertex(mesh, index)
        return output, {"mesh": mesh, "index": index, "before": before, "after": after}

    return publish(pod, transform, dry_run, expected_sha256)


def sample_set(pod, node, channel, index, value, dry_run=True, expected_sha256=None):
    def transform(asset):
        key = (resolve_node(asset, node), channel, index)
        before = asset.sample(*key)
        output, *_ = asset.apply({}, {key: value})
        return output, {"node": node, "channel": channel, "stored_sample_index": index,
                        "before": before, "after": Pod(output).sample(*key)}

    return publish(pod, transform, dry_run, expected_sha256)


def rotation_between(a, b, t):
    # Shortest-path slerp in native POD quaternion order.
    na, nb = math.hypot(*a), math.hypot(*b)
    if min(na, nb) < 1e-8:
        raise ValueError("A clip rotation contains a zero-length quaternion.")
    a, b = tuple(v / na for v in a), tuple(v / nb for v in b)
    dot = sum(x * y for x, y in zip(a, b))
    if dot < 0:
        b, dot = tuple(-v for v in b), -dot
    if dot > 0.9995:
        result = tuple(x + (y - x) * t for x, y in zip(a, b))
        norm = math.hypot(*result)
        return tuple(v / norm for v in result)
    angle = math.acos(max(-1.0, min(1.0, dot)))
    return tuple((x * math.sin((1 - t) * angle) + y * math.sin(t * angle)) / math.sin(angle)
                 for x, y in zip(a, b))


def resample_clip(asset, speed):
    if asset.frames < 2 or not math.isfinite(speed) or speed <= 0:
        raise ValueError("Retiming needs an animated POD and a positive finite speed.")
    requested = (asset.frames - 1) / speed
    if not math.isfinite(requested) or requested > 10000:
        raise ValueError("The retimed clip exceeds 10,001 frames.")
    frames = max(2, round(requested) + 1)
    if frames * len(asset.nodes) > 500_000:
        raise ValueError("The retimed clip exceeds the sampling budget.")
    channels = {}
    for i, node in enumerate(asset.nodes):
        if asset._entry(node, 5011) is not None or asset._integer(node, 5012, 0) & 8:
            raise ValueError(f"Matrix animation cannot be retimed for {asset.node_name(i)!r}.")
        channels[i] = {}
        for kind in CHANNELS:
            stream = asset.channel(i, kind)
            if not stream:
                static_tag = {"translation": 5004, "rotation": 5005, "scale": 5006}[kind]
                if asset._entry(node, static_tag) is not None:
                    raise ValueError(f"Legacy static {kind} needs a conversion for {asset.node_name(i)!r}.")
                channels[i][kind] = [DEFAULTS[kind]] * frames
                continue
            _, _, _, count, animated, keys = stream

            def value(frame):
                sample = (keys[frame] if frame < len(keys) else frame) if animated else 0
                return asset.sample(i, kind, min(sample, count - 1))

            samples = []
            for frame in range(frames):
                time = frame * (asset.frames - 1) / (frames - 1)
                index = int(time)
                a, b = value(index), value(min(index + 1, asset.frames - 1))
                t = time - index
                result = rotation_between(a, b, t) if kind == "rotation" else tuple(
                    x + (y - x) * t for x, y in zip(a, b))
                if kind == "rotation" and samples and sum(x * y for x, y in zip(samples[-1], result)) < 0:
                    result = tuple(-v for v in result)
                samples.append(result)
            channels[i][kind] = samples
    return asset.with_clip(frames, channels, motion_only=True), frames


def clip_copy(pod, destination, speed=1.0, dry_run=True):
    def transform(_):
        source = read_pod(pod)
        if source.frames < 2:
            raise ValueError("Select an animated base POD or a motion-only sibling.")
        output, frames = ((source.source, source.frames) if not source.meshes and speed == 1
                          else resample_clip(source, speed))
        return output, {"source_sha256": digest(source.source), "before_frames": source.frames,
                        "after_frames": frames, "requested_speed": speed,
                        "actual_recaver_speed": (source.frames - 1) / (frames - 1)}

    return publish(destination, transform, dry_run, new=True)


def clip_retime(pod, speed, dry_run=True, expected_sha256=None):
    def transform(source):
        if source.meshes:
            raise ValueError("Use clip copy to extract a retimed sibling without changing the base.")
        if speed <= 0 or not math.isfinite(speed):
            raise ValueError("Clip speed must be positive and finite.")
        output, frames = resample_clip(source, speed) if speed != 1 else (source.source, source.frames)
        if frames < 2:
            raise ValueError("Select an animated POD.")
        return output, {"before_frames": source.frames, "after_frames": frames,
                        "requested_speed": speed,
                        "actual_recaver_speed": (source.frames - 1) / (frames - 1)}

    return publish(pod, transform, dry_run, expected_sha256)


def pod_diff(before, after):
    left, right = read_pod(before), read_pod(after)
    a, b = summary(left), summary(right)
    result = {"before_sha256": a["sha256"], "after_sha256": b["sha256"],
              "same_mesh_counts": a["meshes"] == b["meshes"], "same_node_hierarchy": a["nodes"] == b["nodes"],
              "frames_before": left.frames, "frames_after": right.frames,
              "changed_bytes_at_same_offsets": (sum(x != y for x, y in zip(left.source, right.source))
                                                if len(left.source) == len(right.source) else None)}
    changes, skipped = {}, []
    if result["same_mesh_counts"]:
        for label, tag, width in (("positions", 6006, 3), ("normals", 6007, 3), ("uvs", 6010, 2)):
            total = 0
            for i in range(len(left.meshes)):
                if tag not in left.meshes[i] and tag not in right.meshes[i]:
                    continue
                try:
                    x, y = left.vertex_stream(i, tag, width), right.vertex_stream(i, tag, width)
                    total += stream_diff(left.source, x, right.source, y, width * 4)
                except ValueError:
                    skipped.append(f"mesh {i} {label}")
            changes[label] = total
    if result["same_node_hierarchy"]:
        changes["samples"] = 0
        for i in range(len(left.nodes)):
            for channel in CHANNELS:
                x, y = left.channel(i, channel), right.channel(i, channel)
                if x is None and y is None:
                    continue
                if x is None or y is None:
                    changes["samples"] += (x or y)[3]
                else:
                    changes["samples"] += stream_diff(left.source, (x[0], x[1], x[3]),
                                                      right.source, (y[0], y[1], y[3]), x[2] * 4)
    result.update(changed_stream_values=changes, skipped_streams=skipped)
    return result


def stream_diff(left, a, right, b, width):
    a_start, a_stride, a_count = a
    b_start, b_stride, b_count = b
    return abs(a_count - b_count) + sum(
        left[x:x + width] != right[y:y + width]
        for x, y in zip(range(a_start, a_start + a_stride * a_count, a_stride),
                        range(b_start, b_start + b_stride * b_count, b_stride)))
