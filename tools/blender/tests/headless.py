#!/usr/bin/env python3
"""Run against extracted assets. All changes happen in a temporary folder."""

import json
import subprocess
import sys
import tempfile
from pathlib import Path


TOOL = Path(__file__).resolve().parents[1] / "rubyforge_cli.py"
RESOURCES = Path(sys.argv[1]).resolve(strict=True)


def cli(*args, success=True):
    result = subprocess.run([sys.executable, str(TOOL), "--json", *map(str, args)],
                            capture_output=True, text=True)
    output = json.loads(result.stdout)
    assert output["ok"] == success and (result.returncode == 0) == success, output
    return output["result" if success else "error"]


with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    wall_source = RESOURCES / "wall_window.POD"
    wall = root / wall_source.name
    wall.write_bytes(wall_source.read_bytes())
    original = root / "original.POD"
    original.write_bytes(wall.read_bytes())
    command = ("pod", "vertex-move", "--pod", wall, "--mesh", 0, "--index", 0,
               "--value", 1, 0, 0, "--relative")
    preview = cli(*command)
    assert wall.read_bytes() == original.read_bytes()
    assert not list(root.glob("*.original"))
    write = cli(*command, "--write", "--expected-sha256", preview["before_sha256"])
    assert Path(write["backup"]).read_bytes() == original.read_bytes()
    assert write["after_sha256"] == preview["after_sha256"]
    assert cli("pod", "validate", "--pod", wall)["valid"]
    diff = cli("pod", "diff", "--before", original, "--after", wall)
    assert diff["same_mesh_counts"] and diff["same_node_hierarchy"]
    assert diff["changed_stream_values"] == {"positions": 1, "normals": 0, "uvs": 0, "samples": 0}
    stale = cli(*command, "--write", "--expected-sha256", preview["before_sha256"], success=False)
    assert stale["code"] == "asset_changed"
    assert wall_source.read_bytes() == original.read_bytes()
    print(f"wall_window.POD: changed one position, {diff['changed_bytes_at_same_offsets']} bytes")

    base, run, copy = (root / name for name in ("hiro.POD", "hiro_run.POD", "hiro_rubyforge_test.POD"))
    base.write_bytes((RESOURCES / base.name).read_bytes())
    run.write_bytes((RESOURCES / run.name).read_bytes())
    before = base.read_bytes(), run.read_bytes()
    args = ("clip", "copy", "--pod", run, "--destination", copy, "--speed", 1.5)
    preview = cli(*args)
    assert not copy.exists()
    clip = cli(*args, "--write")
    assert preview["after_sha256"] == clip["after_sha256"]
    assert clip["changes"]["actual_recaver_speed"] == 1.5
    assert not cli("pod", "info", "--pod", copy)["meshes"]
    assert any(entry["name"] == copy.stem for entry in cli("clip", "list", "--pod", base)["clips"])
    assert (base.read_bytes(), run.read_bytes()) == before
    print(f"hiro_run.POD: {clip['changes']['before_frames']} to {clip['changes']['after_frames']} frames, base and source unchanged")

    # The registered MCP schema and CLI reach the same stored-sample commands.
    tail = cli("pod", "info", "--pod", copy)
    for node in tail["nodes"]:
        params = {"pod": str(copy), "node": node["name"], "channel": "translation", "index": 0}
        try_read = subprocess.run([sys.executable, str(TOOL), "--json", "sample", "get",
                                   "--pod", str(copy), "--node", node["name"], "--channel",
                                   "translation", "--index", "0"], capture_output=True, text=True)
        if try_read.returncode == 0:
            value = json.loads(try_read.stdout)["result"]["value"]
            break
    else:
        raise AssertionError("No editable sample in the retimed clip.")
    new_value = [value[0] + 1, *value[1:]]
    requests = [
        ("initialize", {"protocolVersion": "2024-11-05", "capabilities": {}}),
        ("tools/list", {}),
        ("tools/call", {"name": "ruby.sample_set",
                        "arguments": {**params, "value": new_value, "dry_run": False}}),
        ("tools/call", {"name": "ruby.sample_get", "arguments": params}),
        ("tools/call", {"name": "ruby.sample_get", "arguments": {**params, "unexpected": True}}),
    ]
    process = subprocess.run([sys.executable, str(TOOL), "mcp"], check=True, text=True,
                             capture_output=True, input="".join(json.dumps(
                                 {"jsonrpc": "2.0", "id": i, "method": method, "params": args}) + "\n"
                                 for i, (method, args) in enumerate(requests)))
    init, listing, change, readback, invalid = [json.loads(line)["result"] for line in process.stdout.splitlines()]
    assert init["protocolVersion"] == "2024-11-05"
    assert any(t["name"] == "ruby.sample_set" and not t["inputSchema"]["additionalProperties"]
               for t in listing["tools"])
    assert not change["isError"] and not readback["isError"] and invalid["isError"]
    changes = json.loads(change["content"][0]["text"])["result"]["changes"]
    returned = json.loads(readback["content"][0]["text"])["result"]["value"]
    assert changes["before"] == value and returned == changes["after"] and returned != value
    assert (base.read_bytes(), run.read_bytes()) == before
    print(f"MCP: {len(listing['tools'])} typed tools, sample patched and read back, extra field rejected")
