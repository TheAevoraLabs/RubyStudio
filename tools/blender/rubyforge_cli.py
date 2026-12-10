#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""RubyForge headless POD CLI and MCP stdio server."""

import argparse
import json
import math
import sys
from pathlib import Path

# Only the pure POD modules are loaded here. The Blender add-on package
# imports bpy, which is deliberately outside the headless tool.
sys.path.insert(0, str(Path(__file__).resolve().parent / "rubyforge"))
import pod_commands as commands


PATH = {"type": "string", "minLength": 1}
INDEX = {"type": "integer", "minimum": 0}
CHANNEL = {"type": "string", "enum": list(commands.CHANNELS)}
SPEED = {"type": "number", "exclusiveMinimum": 0}
VALUE = {"type": "array", "items": {"type": "number"}, "minItems": 3, "maxItems": 4}
WRITE = {"dry_run": {"type": "boolean", "default": True},
         "expected_sha256": {"type": "string", "pattern": "^[0-9a-f]{64}$"}}


def capabilities():
    return {"version": 1, "publish_modes": ["patch", "clip"],
            "recaver_playback_fps": commands.RUNTIME_FPS, "blender_required": False}


def definition(command, description, handler, required=None, optional=None):
    required, optional = required or {}, optional or {}
    return {"command": command, "description": description, "handler": handler,
            "inputSchema": {"type": "object", "properties": {**required, **optional},
                            "required": list(required), "additionalProperties": False}}


TOOLS = {
    "ruby.capabilities": definition(("capabilities",), "Report available headless operations.", capabilities),
    "ruby.pod_info": definition(("pod", "info"), "Inspect POD geometry, nodes, and timing.",
                                commands.pod_info, {"pod": PATH}),
    "ruby.pod_validate": definition(("pod", "validate"), "Check POD structure and parent chains.",
                                    commands.pod_validate, {"pod": PATH}),
    "ruby.pod_diff": definition(("pod", "diff"), "Compare POD structure and changed bytes.",
                                commands.pod_diff, {"before": PATH, "after": PATH}),
    "ruby.pod_vertex": definition(("pod", "vertex"), "Read a stored mesh vertex.",
                                  commands.pod_vertex, {"pod": PATH, "mesh": INDEX, "index": INDEX}),
    "ruby.pod_vertex_move": definition(("pod", "vertex-move"), "Preview or apply a byte-local POD vertex edit.",
         commands.pod_vertex_move, {"pod": PATH, "mesh": INDEX, "index": INDEX, "value": {**VALUE, "maxItems": 3}},
         {"relative": {"type": "boolean", "default": False}, **WRITE}),
    "ruby.sample_get": definition(("sample", "get"), "Read one stored sample, not a timeline frame.",
         commands.sample_get, {"pod": PATH, "node": PATH, "channel": CHANNEL, "index": INDEX}),
    "ruby.sample_set": definition(("sample", "set"), "Preview or patch one stored POD sample.",
         commands.sample_set, {"pod": PATH, "node": PATH, "channel": CHANNEL, "index": INDEX, "value": VALUE}, WRITE),
    "ruby.clip_list": definition(("clip", "list"), "Find motion-only siblings of a base POD.",
                                 commands.clip_list, {"pod": PATH}),
    "ruby.clip_copy": definition(("clip", "copy"), "Publish a new motion-only POD. Optionally retime it.",
         commands.clip_copy, {"pod": PATH, "destination": PATH},
         {"speed": {**SPEED, "default": 1.0}, "dry_run": WRITE["dry_run"]}),
    "ruby.clip_retime": definition(("clip", "retime"), "Resample a motion-only POD to change its gameplay duration.",
         commands.clip_retime, {"pod": PATH, "speed": SPEED}, WRITE),
}


def validate(value, schema, key):
    import re
    kind = schema["type"]
    if kind == "object":
        if not isinstance(value, dict):
            raise ValueError(f"{key} must be an object.")
        unknown = value.keys() - schema["properties"].keys()
        missing = set(schema["required"]) - value.keys()
        if unknown or missing:
            raise ValueError(f"Unexpected arguments: {sorted(unknown)}. Missing arguments: {sorted(missing)}.")
        for name, item in value.items():
            validate(item, schema["properties"][name], name)
    elif kind == "string":
        if (not isinstance(value, str) or len(value) < schema.get("minLength", 0) or
                ("enum" in schema and value not in schema["enum"]) or
                ("pattern" in schema and not re.fullmatch(schema["pattern"], value))):
            raise ValueError(f"{key} is not a supported string value.")
    elif kind == "boolean":
        if type(value) is not bool:
            raise ValueError(f"{key} must be true or false.")
    elif kind == "array":
        if not isinstance(value, list) or not schema["minItems"] <= len(value) <= schema["maxItems"]:
            raise ValueError(f"{key} has the wrong number of items.")
        for item in value:
            validate(item, schema["items"], key)
    elif kind in ("integer", "number"):
        if (type(value) not in ((int,) if kind == "integer" else (int, float)) or
                (kind == "number" and (abs(value) > sys.float_info.max or not math.isfinite(value))) or
                value < schema.get("minimum", -math.inf) or
                value <= schema.get("exclusiveMinimum", -math.inf)):
            raise ValueError(f"{key} is out of range or has the wrong numeric type.")


def invoke(name, args):
    try:
        tool = TOOLS.get(name)
        if tool is None:
            raise ValueError(f"Unknown RubyForge tool {name!r}.")
        validate(args, tool["inputSchema"], "arguments")
        return {"ok": True, "result": tool["handler"](**args)}
    except commands.CommandError as error:
        return {"ok": False, "error": error.details}
    except (ValueError, OverflowError, IndexError) as error:
        return {"ok": False, "error": {"code": "validation", "message": str(error),
                "hint": "Check the file, indices, and input values with pod info or sample get.",
                "retryable": False}}
    except OSError as error:
        return {"ok": False, "error": {"code": "io", "message": str(error),
                "hint": "Check the path and directory permissions.", "retryable": False}}


def serve_mcp():
    for line in sys.stdin:
        request = None
        try:
            request = json.loads(line)
        except ValueError:
            print(json.dumps({"jsonrpc": "2.0", "id": None,
                              "error": {"code": -32700, "message": "Invalid JSON."}}), flush=True)
            continue
        if not isinstance(request, dict) or request.get("jsonrpc") != "2.0":
            print(json.dumps({"jsonrpc": "2.0", "id": None,
                              "error": {"code": -32600, "message": "Invalid JSON-RPC request."}}), flush=True)
            continue
        if "id" not in request:
            continue
        method = request.get("method")
        params = request.get("params", {})
        response = {"jsonrpc": "2.0", "id": request["id"]}
        if method == "initialize":
            response["result"] = {"protocolVersion": "2024-11-05", "capabilities": {"tools": {}},
                                  "serverInfo": {"name": "RubyForge POD", "version": "1.0.0"}}
        elif method == "ping":
            response["result"] = {}
        elif method == "tools/list":
            response["result"] = {"tools": [
                {"name": name, "description": tool["description"], "inputSchema": tool["inputSchema"]}
                for name, tool in TOOLS.items()]}
        elif method == "tools/call" and isinstance(params, dict) and isinstance(params.get("name"), str):
            result = invoke(params["name"], params.get("arguments", {}))
            response["result"] = {"isError": not result["ok"],
                                  "content": [{"type": "text", "text": json.dumps(result)}]}
        else:
            response["error"] = {"code": -32602 if method == "tools/call" else -32601,
                                 "message": "Invalid call." if method == "tools/call" else "Unknown method."}
        print(json.dumps(response, allow_nan=False), flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json", action="store_true", help="Compact machine-readable output.")
    subcommands = parser.add_subparsers(required=True)
    subcommands.add_parser("mcp", help="Serve typed MCP tools over stdio.").set_defaults(mcp=True)
    families = {}
    for name, tool in TOOLS.items():
        parts = tool["command"]
        if len(parts) == 2:
            if parts[0] not in families:
                families[parts[0]] = subcommands.add_parser(parts[0]).add_subparsers(required=True)
            branch = families[parts[0]]
        else:
            branch = subcommands
        command = branch.add_parser(parts[-1], help=tool["description"], description=tool["description"])
        command.set_defaults(tool=name)
        schema = tool["inputSchema"]
        for key, field in schema["properties"].items():
            if key == "dry_run":
                st = command.add_mutually_exclusive_group()
                st.add_argument("--dry-run", dest=key, action="store_true", default=argparse.SUPPRESS)
                st.add_argument("--write", dest=key, action="store_false", default=argparse.SUPPRESS,
                                help="Commit the previewed change.")
                continue
            options = {"required": key in schema["required"], "default": argparse.SUPPRESS}
            if field["type"] == "boolean":
                options["action"] = "store_true"
            elif field["type"] == "array":
                options.update(nargs="+", type=float)
            else:
                options["type"] = {"integer": int, "number": float, "string": str}[field["type"]]
            if "enum" in field:
                options["choices"] = field["enum"]
            command.add_argument("--" + key.replace("_", "-"), **options)
    args = vars(parser.parse_args())
    if args.pop("mcp", False):
        serve_mcp()
        return 0
    compact = args.pop("json")
    result = invoke(args.pop("tool"), args)
    print(json.dumps(result, indent=None if compact else 2, allow_nan=False))
    return 0 if result["ok"] else {"asset_changed": 4, "asset_busy": 4,
        "io": 5, "verification_failed": 5}.get(result["error"]["code"], 2)


if __name__ == "__main__":
    raise SystemExit(main())
