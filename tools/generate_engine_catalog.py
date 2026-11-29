#!/usr/bin/env python3
"""Deterministic CaverEngine / FileRift / ReCaver-SDK catalog generator.

Generates:
  - src/ruby/database/generated/ruby_engine_catalog.json
  - src/ruby/docs/generated/lua_api_reference.md
  - src/ruby/docs/generated/cpp_plugins_reference.md
  - src/ruby/docs/generated/filerift_components_reference.md
  - src/ruby/database/generated/catalog.qrc

Contains workspace-relative provenance and verified signatures without
embedding private C++ implementation bodies.
"""

import argparse
import json
import os
import re
import sys
from pathlib import Path
from typing import Any, Dict, List, Optional, Tuple


# ---------------------------------------------------------------------------
# Pure-Python Protobuf Wire Decoder for FileDescriptorSet
# ---------------------------------------------------------------------------

def _read_varint(buf: bytes, pos: int) -> Tuple[int, int]:
    result = 0
    shift = 0
    while True:
        b = buf[pos]
        pos += 1
        result |= (b & 0x7F) << shift
        if not (b & 0x80):
            return result, pos
        shift += 7


def _parse_proto_msg(buf: bytes) -> Dict[int, List[Tuple[int, Any]]]:
    fields: Dict[int, List[Tuple[int, Any]]] = {}
    pos = 0
    n = len(buf)
    while pos < n:
        tag, pos = _read_varint(buf, pos)
        field_num = tag >> 3
        wire_type = tag & 0x7
        if wire_type == 0:
            val, pos = _read_varint(buf, pos)
        elif wire_type == 1:
            val = buf[pos:pos + 8]
            pos += 8
        elif wire_type == 2:
            length, pos = _read_varint(buf, pos)
            val = buf[pos:pos + length]
            pos += length
        elif wire_type == 5:
            val = buf[pos:pos + 4]
            pos += 4
        else:
            raise ValueError(f"Unsupported wire type {wire_type} at {pos}")
        fields.setdefault(field_num, []).append((wire_type, val))
    return fields


def _get_str(f: Dict[int, List[Tuple[int, Any]]], num: int, default: str = "") -> str:
    vals = f.get(num)
    if not vals:
        return default
    return vals[0][1].decode("utf-8", errors="replace")


def _get_int(f: Dict[int, List[Tuple[int, Any]]], num: int, default: int = 0) -> int:
    vals = f.get(num)
    if not vals:
        return default
    v = vals[0][1]
    if v >= (1 << 63):
        v -= (1 << 64)
    return v


PROTO_FIELD_TYPES = {
    1: "double",
    2: "float",
    3: "int64",
    4: "uint64",
    5: "int32",
    6: "fixed64",
    7: "fixed32",
    8: "bool",
    9: "string",
    10: "group",
    11: "message",
    12: "bytes",
    13: "uint32",
    14: "enum",
    15: "sfixed32",
    16: "sfixed64",
    17: "sint32",
    18: "sint64",
}

PROTO_WIRE_TYPES = {
    1: "64-bit",
    2: "32-bit",
    3: "varint",
    4: "varint",
    5: "varint",
    6: "64-bit",
    7: "32-bit",
    8: "varint",
    9: "length-delimited",
    10: "group",
    11: "length-delimited",
    12: "length-delimited",
    13: "varint",
    14: "varint",
    15: "32-bit",
    16: "64-bit",
    17: "varint",
    18: "varint",
}

PROTO_LABELS = {1: "optional", 2: "required", 3: "repeated"}


def parse_filerift_descriptors(header_path: Path) -> Dict[str, Any]:
    text = header_path.read_text(encoding="utf-8")
    hex_bytes = re.findall(r"0x([0-9a-fA-F]{2})", text)
    raw = bytes(int(h, 16) for h in hex_bytes)
    fds = _parse_proto_msg(raw)

    messages: Dict[str, Any] = {}
    enums: Dict[str, Any] = {}
    extensions: List[Dict[str, Any]] = []

    def parse_enum(ebytes: bytes, pkg: str, prefix: str = "") -> Dict[str, Any]:
        ef = _parse_proto_msg(ebytes)
        name = _get_str(ef, 1)
        fqn = f"{prefix}.{name}" if prefix else (f"{pkg}.{name}" if pkg else name)
        short = f"{prefix}.{name}" if prefix else name
        values = []
        for _, vbytes in ef.get(2, []):
            vf = _parse_proto_msg(vbytes)
            values.append({
                "name": _get_str(vf, 1),
                "number": _get_int(vf, 2),
            })
        enums[short] = {"name": short, "fqn": fqn, "values": values}
        return enums[short]

    def parse_field(fbytes: bytes) -> Dict[str, Any]:
        ff = _parse_proto_msg(fbytes)
        ftype_id = _get_int(ff, 5, 0)
        label_id = _get_int(ff, 4, 1)
        type_name = _get_str(ff, 6)
        if type_name.startswith("."):
            type_name = type_name[1:]
        if type_name.startswith("Caver.Proto."):
            type_name = type_name[len("Caver.Proto."):]
        return {
            "name": _get_str(ff, 1),
            "tag": _get_int(ff, 3),
            "label": PROTO_LABELS.get(label_id, "optional"),
            "proto_type": PROTO_FIELD_TYPES.get(ftype_id, "unknown"),
            "wire_type": PROTO_WIRE_TYPES.get(ftype_id, "unknown"),
            "type_name": type_name,
            "default_value": _get_str(ff, 7),
            "extendee": _get_str(ff, 2),
        }

    def parse_msg(mbytes: bytes, pkg: str, prefix: str = ""):
        mf = _parse_proto_msg(mbytes)
        name = _get_str(mf, 1)
        short = f"{prefix}.{name}" if prefix else name
        fqn = f"{pkg}.{short}" if pkg else short
        fields = [parse_field(fb) for _, fb in mf.get(2, [])]
        nested_exts = [parse_field(eb) for _, eb in mf.get(6, [])]
        for ex in nested_exts:
            ex["declared_in"] = short
            extensions.append(ex)
        for _, nm in mf.get(3, []):
            parse_msg(nm, pkg, short)
        for _, ne in mf.get(4, []):
            parse_enum(ne, pkg, short)
        messages[short] = {
            "name": short,
            "fqn": fqn,
            "fields": fields,
        }

    for _, file_bytes in fds.get(1, []):
        ff = _parse_proto_msg(file_bytes)
        pkg = _get_str(ff, 2)
        for _, mb in ff.get(4, []):
            parse_msg(mb, pkg)
        for _, eb in ff.get(5, []):
            parse_enum(eb, pkg)
        for _, exb in ff.get(7, []):
            ex = parse_field(exb)
            ex["declared_in"] = _get_str(ff, 1)
            extensions.append(ex)

    return {"messages": messages, "enums": enums, "extensions": extensions}


# ---------------------------------------------------------------------------
# ComponentFactory & Runtime Defaults Extraction
# ---------------------------------------------------------------------------

def parse_component_factory(caver_root: Path) -> List[Dict[str, str]]:
    cf_path = caver_root / "engine/caver/component/ComponentFactory.cpp"
    text = cf_path.read_text(encoding="utf-8")
    comps = []
    for m in re.finditer(r'REGISTER_COMP\(\s*"([^"]+)"\s*,\s*([A-Za-z0-9_]+)\s*\)', text):
        short_name, class_name = m.group(1), m.group(2)
        line = text[:m.start()].count("\n") + 1
        comps.append({
            "short_name": short_name,
            "class_name": class_name,
            "provenance": f"CaverEngine/engine/caver/component/ComponentFactory.cpp:{line}",
        })
    return comps


def extract_component_runtime_defaults(caver_root: Path, class_name: str) -> Dict[str, str]:
    """Extract constructor member initializers from *Component.cpp as runtime defaults."""
    cpp_path = caver_root / "engine/caver/component" / f"{class_name}.cpp"
    if not cpp_path.exists():
        return {}
    text = cpp_path.read_text(encoding="utf-8", errors="replace")
    # Find constructor initializer list
    ctor_re = re.compile(rf"{re.escape(class_name)}::{re.escape(class_name)}\s*\([^)]*\)\s*:\s*(.*?)\{{", re.DOTALL)
    m = ctor_re.search(text)
    defaults: Dict[str, str] = {}
    if not m:
        return defaults
    init_list = m.group(1)
    for im in re.finditer(r"\bm_([A-Za-z0-9_]+)\s*\(([^()]*)\)", init_list):
        field = im.group(1)
        val = im.group(2).strip()
        if val:
            defaults[field] = val
    return defaults


# ---------------------------------------------------------------------------
# Lua C Function Signature & Return Inference
# ---------------------------------------------------------------------------

def strip_comments(code: str) -> str:
    code = re.sub(r"/\*.*?\*/", "", code, flags=re.DOTALL)
    code = re.sub(r"//[^\n]*", "", code)
    return code


def extract_cpp_function_body(text: str, func_name: str) -> Optional[Tuple[str, int]]:
    """Find C++ function definition `func_name(lua_State* ...)` and return (body, 1-based line)."""
    pat = re.compile(
        rf"(?:static\s+|inline\s+)?(?:int|void)\s+(?:[A-Za-z0-9_]+::)?{re.escape(func_name)}\s*\(\s*lua_State\s*\*(?:\s*[A-Za-z0-9_]+)?\s*\)\s*(?:const\s*)?\{{",
        re.MULTILINE,
    )
    m = pat.search(text)
    if not m:
        return None
    line = text[:m.start()].count("\n") + 1
    start = m.end()
    depth = 1
    i = start
    n = len(text)
    in_str = False
    str_ch = ""
    while i < n and depth > 0:
        ch = text[i]
        if in_str:
            if ch == "\\" and i + 1 < n:
                i += 2
                continue
            if ch == str_ch:
                in_str = False
        else:
            if ch in ('"', "'"):
                in_str = True
                str_ch = ch
            elif ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
        i += 1
    return text[start:i - 1], line


def infer_lua_cfunc_signature(body: str, is_method: bool = False) -> Dict[str, Any]:
    """Infer required/optional parameters, return count/types, guards from C++ binding body."""
    clean = strip_comments(body)
    params_by_idx: Dict[int, Dict[str, Any]] = {}

    def record_param(idx: int, ptype: str, optional: bool, default_val: str = ""):
        if idx < 1:
            return
        if is_method and idx == 1:
            return
        adj_idx = idx - 1 if is_method else idx
        existing = params_by_idx.get(adj_idx)
        if not existing:
            params_by_idx[adj_idx] = {
                "name": f"arg{adj_idx}",
                "type": ptype,
                "optional": optional,
                "default": default_val,
            }
        else:
            if existing["type"] == "unknown" and ptype != "unknown":
                existing["type"] = ptype
            if not optional:
                existing["optional"] = False

    # Required luaL_check*
    check_map = [
        (r"luaL_checknumber\s*\([^,]+,\s*(\d+)\s*\)", "number", False),
        (r"luaL_checkinteger\s*\([^,]+,\s*(\d+)\s*\)", "integer", False),
        (r"luaL_checkint\s*\([^,]+,\s*(\d+)\s*\)", "integer", False),
        (r"luaL_checkl?string\s*\([^,]+,\s*(\d+)", "string", False),
        (r"luaL_checkudata\s*\([^,]+,\s*(\d+)\s*,\s*([^)]+)\)", "userdata", False),
        (r"luaL_checktype\s*\([^,]+,\s*(\d+)\s*,\s*LUA_T([A-Z]+)\)", "type", False),
        (r"luaL_optnumber\s*\([^,]+,\s*(\d+)\s*,\s*([^)]+)\)", "number", True),
        (r"luaL_optinteger\s*\([^,]+,\s*(\d+)\s*,\s*([^)]+)\)", "integer", True),
        (r"luaL_optint\s*\([^,]+,\s*(\d+)\s*,\s*([^)]+)\)", "integer", True),
        (r"luaL_optl?string\s*\([^,]+,\s*(\d+)\s*,\s*([^,)]+)", "string", True),
        (r"lua_tonumber\s*\([^,]+,\s*(\d+)\s*\)", "number", False),
        (r"lua_tointeger\s*\([^,]+,\s*(\d+)\s*\)", "integer", False),
        (r"lua_tol?string\s*\([^,]+,\s*(\d+)", "string", False),
        (r"lua_toboolean\s*\([^,]+,\s*(\d+)\s*\)", "boolean", False),
        (r"CheckSceneObject\s*\([^,]+,\s*(\d+)\s*\)", "SceneObject", False),
        (r"CheckVector2\s*\([^,]+,\s*(\d+)\s*\)", "Vector2", False),
        (r"CheckVector3\s*\([^,]+,\s*(\d+)\s*\)", "Vector3", False),
        (r"CheckQuaternion\s*\([^,]+,\s*(\d+)\s*\)", "Quaternion", False),
        (r"CheckMatrix\s*\([^,]+,\s*(\d+)\s*\)", "Matrix", False),
        (r"ToSceneObject\s*\([^,]+,\s*(\d+)\s*\)", "SceneObject", False),
    ]

    for pat, ptype, opt in check_map:
        for m in re.finditer(pat, clean):
            idx = int(m.group(1))
            t = ptype
            dflt = ""
            if ptype == "userdata" and m.lastindex and m.lastindex >= 2:
                ud = m.group(2).strip().strip('"')
                t = ud.replace("_METATABLE", "").replace("k", "").replace("Metatable", "") or "userdata"
            elif ptype == "type" and m.lastindex and m.lastindex >= 2:
                t = m.group(2).lower()
            elif opt and m.lastindex and m.lastindex >= 2:
                dflt = m.group(2).strip()
            record_param(idx, t, opt, dflt)

    # Check lua_gettop guards that make later arguments optional
    opt_from = 999
    for m in re.finditer(r"lua_gettop\s*\([^)]+\)\s*>=\s*(\d+)", clean):
        opt_from = min(opt_from, int(m.group(1)))
    for m in re.finditer(r"lua_is(?:none|nil|noneornil)\s*\([^,]+,\s*(\d+)\s*\)", clean):
        idx = int(m.group(1))
        adj = idx - 1 if is_method else idx
        if adj in params_by_idx:
            params_by_idx[adj]["optional"] = True
    for adj, p in params_by_idx.items():
        raw_idx = adj + 1 if is_method else adj
        if raw_idx >= opt_from:
            p["optional"] = True

    params = [params_by_idx[k] for k in sorted(params_by_idx.keys())]

    # Infer return count & pushed types
    ret_counts = sorted(set(int(m.group(1)) for m in re.finditer(r"\breturn\s+(\d+)\s*;", clean)))
    if not ret_counts:
        ret_counts = []
    # Check pushed types
    pushed_types: List[str] = []
    push_patterns = [
        (r"lua_pushnumber\b", "number"),
        (r"lua_pushinteger\b", "integer"),
        (r"lua_pushboolean\b", "boolean"),
        (r"lua_pushl?string\b|lua_pushfstring\b", "string"),
        (r"lua_newtable\b|lua_createtable\b", "table"),
        (r"PushSceneObject\b", "SceneObject"),
        (r"PushVector2\b", "Vector2"),
        (r"PushVector3\b", "Vector3"),
        (r"PushQuaternion\b", "Quaternion"),
        (r"PushMatrix\b", "Matrix"),
        (r"PushVectorFields\b", "table{x,y,z}"),
    ]
    for pat, rt in push_patterns:
        if re.search(pat, clean):
            pushed_types.append(rt)

    if ret_counts == [0]:
        return_shape = "void"
    elif len(ret_counts) == 1 and ret_counts[0] == 1:
        if len(pushed_types) == 1:
            return_shape = pushed_types[0]
        elif len(pushed_types) > 1:
            return_shape = " | ".join(sorted(set(pushed_types)))
        else:
            return_shape = "unknown"
    elif len(ret_counts) == 1 and ret_counts[0] > 1:
        return_shape = f"tuple<{ret_counts[0]}>"
    elif len(ret_counts) > 1:
        nonzero = [c for c in ret_counts if c > 0]
        if len(nonzero) == 1 and len(pushed_types) == 1:
            return_shape = f"{pushed_types[0]}?"
        else:
            return_shape = "unknown"
    else:
        return_shape = "unknown"

    # Runtime guards
    guards: List[str] = []
    if "EngineContext" in clean or "ActiveScene" in clean:
        guards.append("requires_active_scene")
    if "World3D" in clean or "World3DSession" in clean or "IsWorld3D" in clean:
        guards.append("requires_world3d")
    if "luaL_error" in clean:
        guards.append("may_raise_lua_error")

    return {
        "params": params,
        "return_counts": ret_counts,
        "return_type": return_shape,
        "guards": sorted(set(guards)),
    }


# ---------------------------------------------------------------------------
# Registration Graph Tracer
# ---------------------------------------------------------------------------

def parse_reg_tables(text: str) -> Dict[str, Tuple[int, List[Tuple[str, str, int, str]]]]:
    """Parse static/const LibFunction or luaL_Reg tables using brace-balanced scanning."""
    tables: Dict[str, Tuple[int, List[Tuple[str, str, int, str]]]] = {}
    pat = re.compile(
        r"(?:static\s+)?(?:const\s+)?(?:LibFunction|luaL_Reg)\s+([A-Za-z0-9_]+)\s*\[\s*\]\s*=\s*\{"
    )
    for m in pat.finditer(text):
        tname = m.group(1)
        tline = text[:m.start()].count("\n") + 1
        start = m.end()
        depth = 1
        i = start
        n = len(text)
        in_str = False
        str_ch = ""
        while i < n and depth > 0:
            ch = text[i]
            if in_str:
                if ch == "\\" and i + 1 < n:
                    i += 2
                    continue
                if ch == str_ch:
                    in_str = False
            else:
                if ch in ('"', "'"):
                    in_str = True
                    str_ch = ch
                elif ch == "{":
                    depth += 1
                elif ch == "}":
                    depth -= 1
            i += 1
        body = text[start:i - 1]
        entries: List[Tuple[str, str, int, str]] = []
        # Walk top-level `{ ... }` entries in table body
        j = 0
        bn = len(body)
        while j < bn:
            if body[j] == "{":
                edepth = 1
                estart = j + 1
                j += 1
                ein_str = False
                estr_ch = ""
                while j < bn and edepth > 0:
                    c = body[j]
                    if ein_str:
                        if c == "\\" and j + 1 < bn:
                            j += 2
                            continue
                        if c == estr_ch:
                            ein_str = False
                    else:
                        if c in ('"', "'"):
                            ein_str = True
                            estr_ch = c
                        elif c == "{":
                            edepth += 1
                        elif c == "}":
                            edepth -= 1
                    j += 1
                ebody = body[estart:j - 1]
                eline = tline + body[:estart].count("\n")
                fm = re.match(r'\s*"([^"]+)"\s*,\s*&?([A-Za-z0-9_:]+)\s*$', ebody)
                if fm:
                    entries.append((fm.group(1), fm.group(2), eline, ""))
                else:
                    lm = re.match(r'\s*"([^"]+)"\s*,\s*\[\s*\]\s*\([^)]*\)[^{]*\{(.*)\}\s*$', ebody, re.DOTALL)
                    if lm:
                        entries.append((lm.group(1), "<lambda>", eline, lm.group(2)))
            else:
                j += 1
        tables[tname] = (tline, entries)
    return tables


def active_ifdef_stack(lines: List[str], target_line_1based: int) -> List[str]:
    stack: List[str] = []
    for i in range(min(target_line_1based - 1, len(lines))):
        s = lines[i].strip()
        if s.startswith("#if "):
            stack.append(s[4:].strip())
        elif s.startswith("#ifdef "):
            stack.append(f"defined({s[7:].strip()})")
        elif s.startswith("#ifndef "):
            stack.append(f"!defined({s[8:].strip()})")
        elif s.startswith("#elif "):
            if stack:
                stack[-1] = s[6:].strip()
        elif s.startswith("#else"):
            if stack:
                stack[-1] = f"!({stack[-1]})"
        elif s.startswith("#endif"):
            if stack:
                stack.pop()
    # Filter out include guards
    return [g for g in stack if not g.endswith("_H") and not g.startswith("!defined(CAVER_")]


def trace_lua_registrations(caver_root: Path) -> Tuple[List[Dict[str, Any]], List[Dict[str, Any]]]:
    caver_dir = caver_root / "engine/caver"
    entries: List[Dict[str, Any]] = []
    unresolved: List[Dict[str, Any]] = []

    cpp_files = sorted(caver_dir.rglob("*.cpp"))
    for cpp in cpp_files:
        rel = f"CaverEngine/{cpp.relative_to(caver_root)}"
        text = cpp.read_text(encoding="utf-8", errors="replace")
        lines = text.splitlines()
        tables = parse_reg_tables(text)

        # Determine default context for this translation unit
        is_mod_tu = "/mod/" in rel or "LuaMathBinding" in rel
        default_ctx = "mod_lua" if is_mod_tu else "scene_lua"

        def add_entry(symbol: str, receiver: str, cfunc: str, reg_line: int,
                      call_style: str, context: str, build_flags: List[str], inline_body: str = ""):
            if inline_body:
                sig = infer_lua_cfunc_signature(inline_body, is_method=(call_style == "method"))
                impl_prov = f"{rel}:{reg_line}"
            else:
                body_info = extract_cpp_function_body(text, cfunc.split("::")[-1])
                if body_info:
                    body, impl_line = body_info
                    sig = infer_lua_cfunc_signature(body, is_method=(call_style == "method"))
                    impl_prov = f"{rel}:{impl_line}"
                else:
                    sig = {"params": [], "return_counts": [], "return_type": "unknown", "guards": []}
                    impl_prov = ""
                    if cfunc not in ("luaopen_base", "luaopen_string", "luaopen_table", "luaopen_math"):
                        unresolved.append({
                            "symbol": symbol,
                            "cfunc": cfunc,
                            "registration": f"{rel}:{reg_line}",
                            "reason": "C++ binding body not in same translation unit",
                        })

            param_str = ", ".join(
                f"{p['name']}: {p['type']}{'?' if p['optional'] else ''}"
                for p in sig["params"]
            )
            sep = ":" if call_style == "method" else "."
            full_name = f"{receiver}{sep}{symbol}" if receiver else symbol
            signature = f"{full_name}({param_str}) -> {sig['return_type']}"

            entries.append({
                "id": f"lua:{context}:{full_name}",
                "name": symbol,
                "full_name": full_name,
                "receiver": receiver,
                "call_style": call_style,
                "context": context,
                "availability": ["scene_lua", "mod_lua"] if (is_mod_tu or context == "shared_mod_scene") else [context],
                "signature": signature,
                "params": sig["params"],
                "return_type": sig["return_type"],
                "return_counts": sig["return_counts"],
                "build_flags": build_flags,
                "runtime_guards": sig["guards"],
                "registration_provenance": f"{rel}:{reg_line}",
                "implementation_provenance": impl_prov,
                "c_function": cfunc,
            })

        # 1. RegisterLibrary("Name", Table)
        for m in re.finditer(r'RegisterLibrary\s*\(\s*"([^"]+)"\s*,\s*([A-Za-z0-9_]+)\s*\)', text):
            lib_name, tname = m.group(1), m.group(2)
            rline = text[:m.start()].count("\n") + 1
            bflags = active_ifdef_stack(lines, rline)
            if tname in tables:
                for fname, cfunc, eline, ibody in tables[tname][1]:
                    add_entry(fname, lib_name, cfunc, eline, "dot", default_ctx, bflags, ibody)

        # 2. RegisterFunctions(Table) -> global functions
        for m in re.finditer(r'RegisterFunctions\s*\(\s*([A-Za-z0-9_]+)\s*\)', text):
            tname = m.group(1)
            rline = text[:m.start()].count("\n") + 1
            bflags = active_ifdef_stack(lines, rline)
            if tname in tables:
                for fname, cfunc, eline, ibody in tables[tname][1]:
                    add_entry(fname, "", cfunc, eline, "dot", default_ctx, bflags, ibody)

        # 3. RegisterClass("Name", classFuncs, instanceFuncs)
        for m in re.finditer(r'RegisterClass\s*\(\s*"([^"]+)"\s*,\s*([A-Za-z0-9_]+)\s*,\s*([A-Za-z0-9_]+)\s*\)', text):
            cname, cls_tbl, inst_tbl = m.group(1), m.group(2), m.group(3)
            rline = text[:m.start()].count("\n") + 1
            bflags = active_ifdef_stack(lines, rline)
            if cls_tbl in tables:
                for fname, cfunc, eline, ibody in tables[cls_tbl][1]:
                    add_entry(fname, cname, cfunc, eline, "dot", default_ctx, bflags, ibody)
            if inst_tbl in tables:
                for fname, cfunc, eline, ibody in tables[inst_tbl][1]:
                    if not fname.startswith("__"):
                        add_entry(fname, cname, cfunc, eline, "method", default_ctx, bflags, ibody)

        # 4. luaL_register(L, "Name" or NULL, table)
        for m in re.finditer(r'luaL_register\s*\([^,]+,\s*(?:"([^"]+)"|0|NULL)\s*,\s*(?:\([^)]*\)\s*)?([A-Za-z0-9_]+)\s*\)', text):
            lib_name = m.group(1) or ""
            tname = m.group(2)
            rline = text[:m.start()].count("\n") + 1
            bflags = active_ifdef_stack(lines, rline)
            if lib_name and tname in tables:
                for fname, cfunc, eline, ibody in tables[tname][1]:
                    add_entry(fname, lib_name, cfunc, eline, "dot", default_ctx, bflags, ibody)

        # 5. ModLuaApi / ModLuaFs SetTableFunctions & RegisterMetatable
        if cpp.name == "ModLuaApi.cpp":
            mod_table_map = [
                ("kSceneObjectMethods", "SceneObject", "method"),
                ("kSceneObject3DMethods", "SceneObject", "method"),
                ("kWorld3DFunctions", "World3D", "dot"),
                ("kEntity3DFunctions", "Entity3D", "dot"),
                ("kInput3DFunctions", "Input3D", "dot"),
                ("kMiniFunctions", "Mini", "dot"),
                ("kCharacterFunctions", "Mini.Character", "dot"),
                ("kHealthFunctions", "Component.Health", "dot"),
                ("kManaFunctions", "Component.Mana", "dot"),
                ("kEntityFunctions", "Component.Entity", "dot"),
                ("kPhysicsFunctions", "Component.Physics", "dot"),
                ("kModDataFunctions", "ModData", "dot"),
            ]
            for tname, receiver, style in mod_table_map:
                if tname in tables:
                    for fname, cfunc, eline, ibody in tables[tname][1]:
                        add_entry(fname, receiver, cfunc, eline, style, "shared_mod_scene", ["CAVER_MOD_ENABLED"], ibody)

        if cpp.name == "ModLuaFs.cpp":
            fs_table_map = [
                ("kFsLib", "Fs", "dot"),
                ("kDirMeta", "Fs.Dir", "method"),
                ("kButtonMethods", "Button", "method"),
                ("kOverlayMethods", "Overlay", "method"),
                ("kDrawerMethods", "Drawer", "method"),
                ("kSeekBarMethods", "SeekBar", "method"),
                ("kTextInputMethods", "TextInput", "method"),
                ("kOverlayController", "OverlayController", "dot"),
                ("kLegacyButtonController", "ButtonController", "dot"),
            ]
            for tname, receiver, style in fs_table_map:
                if tname in tables:
                    for fname, cfunc, eline, ibody in tables[tname][1]:
                        if not fname.startswith("__"):
                            add_entry(fname, receiver, cfunc, eline, style, "mod_lua", [], ibody)

        # 6. ProgramGeometry2D direct SetTableFunctions / lua_pushcfunction
        if cpp.name == "ProgramGeometry2D.cpp":
            if "kGeo2DFunctions" in tables:
                for fname, cfunc, eline, ibody in tables["kGeo2DFunctions"][1]:
                    add_entry(fname, "Geometry2D", cfunc, eline, "dot", "scene_lua", [], ibody)

        # 7. LuaMathBinding.cpp explicit registrations
        if cpp.name == "LuaMathBinding.cpp":
            math_blocks = [
                ("Vector2", "method", 688, 725),
                ("Vector2", "dot", 726, 732),
                ("Vector3", "method", 736, 776),
                ("Vector3", "dot", 777, 784),
                ("Quaternion", "method", 788, 808),
                ("Quaternion", "dot", 809, 820),
                ("Matrix", "method", 824, 836),
                ("Matrix", "dot", 837, 858),
                ("Math", "dot", 878, 895),
                ("Math3D", "dot", 925, 936),
            ]
            for lidx, line in enumerate(lines, start=1):
                pm = re.search(r'lua_pushcfunction\s*\(\s*L\s*,\s*([A-Za-z0-9_]+)\s*\)', line)
                if not pm:
                    continue
                cfunc = pm.group(1)
                # look ahead 2 lines for lua_setfield
                field_name = None
                for look in range(lidx - 1, min(lidx + 2, len(lines))):
                    fm = re.search(r'lua_setfield\s*\([^,]+,\s*-\d+\s*,\s*"([^"]+)"\s*\)', lines[look])
                    if fm:
                        field_name = fm.group(1)
                        break
                if not field_name or field_name.startswith("__"):
                    continue
                for rec, style, sline, eline in math_blocks:
                    if sline <= lidx <= eline:
                        add_entry(field_name, rec, cfunc, lidx, style, "shared_mod_scene", [])
                        if rec == "Math3D":
                            add_entry(field_name, "m3d", cfunc, lidx, style, "shared_mod_scene", [])
                        break

    # 8. Console-only globals from TerminalServer.cpp
    term_cpp = caver_root / "engine/caver/terminal/TerminalServer.cpp"
    if term_cpp.exists():
        ttext = term_cpp.read_text(encoding="utf-8", errors="replace")
        for gname, gtype, gloc in [
            ("hero", "SceneObject", "CaverEngine/engine/caver/terminal/TerminalServer.cpp:508"),
            ("hiro", "SceneObject", "CaverEngine/engine/caver/terminal/TerminalServer.cpp:510"),
        ]:
            entries.append({
                "id": f"lua:console_only:{gname}",
                "name": gname,
                "full_name": gname,
                "receiver": "",
                "call_style": "global",
                "context": "console_only",
                "availability": ["console_only"],
                "signature": f"{gname}: {gtype}",
                "params": [],
                "return_type": gtype,
                "return_counts": [],
                "build_flags": [],
                "runtime_guards": ["requires_active_scene", "console_only"],
                "registration_provenance": gloc,
                "implementation_provenance": gloc,
                "c_function": "TerminalServer::ExecuteCommand",
            })

    # Deduplicate deterministically by id
    by_id: Dict[str, Dict[str, Any]] = {}
    for e in entries:
        if e["id"] not in by_id:
            by_id[e["id"]] = e

    return sorted(by_id.values(), key=lambda x: x["id"]), unresolved


# ---------------------------------------------------------------------------
# OnX Event Dispatch Tracer
# ---------------------------------------------------------------------------

def trace_lua_events(caver_root: Path) -> List[Dict[str, Any]]:
    events: Dict[str, Dict[str, Any]] = {}
    caver_dir = caver_root / "engine/caver"
    # 1. Program m_on* declarations in headers + Execute(N) in corresponding .cpp
    for hdr in sorted(caver_dir.rglob("*.h")):
        rel_h = f"CaverEngine/{hdr.relative_to(caver_root)}"
        htext = hdr.read_text(encoding="utf-8", errors="replace")
        cpp = hdr.with_suffix(".cpp")
        ctext = cpp.read_text(encoding="utf-8", errors="replace") if cpp.exists() else ""
        rel_c = f"CaverEngine/{cpp.relative_to(caver_root)}" if cpp.exists() else rel_h
        owner = hdr.stem
        for m in re.finditer(r"(?:Program|boost::shared_ptr<Program>)\s+m_on([A-Z][A-Za-z0-9_]*)\s*;", htext):
            ev_name = "On" + m.group(1)
            hline = htext[:m.start()].count("\n") + 1
            nargs = None
            prov = f"{rel_h}:{hline}"
            if ctext:
                em = re.search(rf"m_on{re.escape(m.group(1))}.*?Execute\s*\(\s*(\d+)\s*\)", ctext, re.DOTALL)
                if em and len(em.group(0)) < 1200:
                    nargs = int(em.group(1))
                    cline = ctext[:em.start()].count("\n") + 1
                    prov = f"{rel_c}:{cline}"
            key = f"{owner}:{ev_name}"
            if key not in events:
                events[key] = {
                    "id": f"event:scene_lua:{owner}.{ev_name}",
                    "name": ev_name,
                    "owner": owner,
                    "context": "scene_lua",
                    "arg_count": nargs if nargs is not None else -1,
                    "provenance": prov,
                }

    # 2. ModLoader hooks
    mod_loader = caver_root / "engine/caver/mod/ModLoader.cpp"
    if mod_loader.exists():
        mtext = mod_loader.read_text(encoding="utf-8", errors="replace")
        for m in re.finditer(r'"(On[A-Z][A-Za-z0-9_]*)"', mtext):
            ev_name = m.group(1)
            line = mtext[:m.start()].count("\n") + 1
            key = f"ModLoader:{ev_name}"
            if key not in events:
                events[key] = {
                    "id": f"event:mod_lua:{ev_name}",
                    "name": ev_name,
                    "owner": "ModHost",
                    "context": "mod_lua",
                    "arg_count": 1 if ev_name in ("OnFrameUpdate", "OnSceneLoad") else 0,
                    "provenance": f"CaverEngine/engine/caver/mod/ModLoader.cpp:{line}",
                }

    return sorted(events.values(), key=lambda x: x["id"])


# ---------------------------------------------------------------------------
# ReCaver-SDK C++ Plugin API & Event Extractor
# ---------------------------------------------------------------------------

def parse_recaver_sdk(sdk_root: Path) -> List[Dict[str, Any]]:
    items: List[Dict[str, Any]] = []
    if not sdk_root.exists():
        return items

    mod_events_h = sdk_root / "include/caver/mod/ModEvents.h"
    if mod_events_h.exists():
        text = mod_events_h.read_text(encoding="utf-8", errors="replace")
        for m in re.finditer(r"void\s+(On[A-Za-z0-9_]+)\s*\(\s*std::function<\s*([^>]+)>\s*callback\s*\)\s*;", text):
            name = m.group(1)
            sig_inner = m.group(2).strip()
            line = text[:m.start()].count("\n") + 1
            items.append({
                "id": f"cpp:Caver::Mod::Events::{name}",
                "name": name,
                "namespace": "Caver::Mod::Events",
                "kind": "event_callback",
                "signature": f"void Caver::Mod::Events::{name}(std::function<{sig_inner}> callback)",
                "provenance": f"ReCaver-SDK/include/caver/mod/ModEvents.h:{line}",
            })

    # Parse other public mod headers in include/caver/mod/
    mod_dir = sdk_root / "include/caver/mod"
    if mod_dir.exists():
        for h in sorted(mod_dir.glob("*.h")):
            if h.name == "ModEvents.h":
                continue
            text = h.read_text(encoding="utf-8", errors="replace")
            rel = f"ReCaver-SDK/include/caver/mod/{h.name}"
            for m in re.finditer(r"^\s*(?:inline\s+|static\s+|virtual\s+)?([A-Za-z0-9_:<> *&]+?)\s+([A-Za-z0-9_]+)\s*\(([^)]*)\)\s*(?:const)?\s*[;{]", text, re.MULTILINE):
                ret, fname, args = m.group(1).strip(), m.group(2).strip(), " ".join(m.group(3).split())
                if fname in ("if", "for", "while", "switch", "return"):
                    continue
                line = text[:m.start()].count("\n") + 1
                items.append({
                    "id": f"cpp:{h.stem}::{fname}",
                    "name": fname,
                    "namespace": f"Caver::Mod ({h.stem})",
                    "kind": "cpp_api",
                    "signature": f"{ret} {fname}({args})",
                    "provenance": f"{rel}:{line}",
                })

    by_id = {x["id"]: x for x in items}
    return sorted(by_id.values(), key=lambda x: x["id"])


# ---------------------------------------------------------------------------
# Catalog Assembly & Markdown Generation
# ---------------------------------------------------------------------------

def build_catalog(caver_root: Path, sdk_root: Path, overlay_path: Optional[Path]) -> Tuple[Dict[str, Any], Dict[str, Any]]:
    overlay: Dict[str, Any] = {}
    if overlay_path and overlay_path.exists():
        overlay = json.loads(overlay_path.read_text(encoding="utf-8"))

    desc = parse_filerift_descriptors(caver_root / "engine/caver/editor/FileRiftDescriptors.h")
    factory_comps = parse_component_factory(caver_root)
    lua_apis, unresolved_lua = trace_lua_registrations(caver_root)
    lua_events = trace_lua_events(caver_root)
    cpp_plugins = parse_recaver_sdk(sdk_root)

    # Map Component extensions from protobuf descriptors by lowercase/normalized name
    comp_ext_by_name: Dict[str, Dict[str, Any]] = {}
    for ex in desc["extensions"]:
        if "Component" in ex.get("extendee", ""):
            tname = ex["type_name"]
            comp_ext_by_name[tname] = ex

    components: List[Dict[str, Any]] = []
    for fc in factory_comps:
        short_name = fc["short_name"]
        class_name = fc["class_name"]
        msg = desc["messages"].get(class_name) or desc["messages"].get(short_name)
        runtime_defaults = extract_component_runtime_defaults(caver_root, class_name)
        fields_out: List[Dict[str, Any]] = []
        if msg:
            for fld in msg["fields"]:
                # Match runtime default heuristically by camelCase of snake_case field name
                camel = "".join(w.capitalize() if i > 0 else w for i, w in enumerate(fld["name"].split("_")))
                rt_def = runtime_defaults.get(camel, runtime_defaults.get(fld["name"], ""))
                fields_out.append({
                    "name": fld["name"],
                    "tag": fld["tag"],
                    "label": fld["label"],
                    "proto_type": fld["proto_type"],
                    "wire_type": fld["wire_type"],
                    "type_name": fld["type_name"],
                    "schema_default": fld["default_value"],
                    "runtime_default": rt_def,
                })
        ext_info = comp_ext_by_name.get(class_name) or comp_ext_by_name.get(short_name)
        ov = overlay.get(f"component:{short_name}", {})
        components.append({
            "id": f"component:{short_name}",
            "short_name": short_name,
            "class_name": class_name,
            "aliases": [short_name, class_name],
            "extension_tag": ext_info["tag"] if ext_info else 0,
            "fields": fields_out,
            "summary": ov.get("summary", ""),
            "description": ov.get("description", ""),
            "example": ov.get("example", ""),
            "provenance": fc["provenance"],
        })

    # Apply overlay prose/examples to Lua APIs & C++ plugins
    for entry in lua_apis:
        ov = overlay.get(entry["id"]) or overlay.get(f"lua:{entry['full_name']}", {})
        if ov:
            entry["summary"] = ov.get("summary", "")
            entry["description"] = ov.get("description", "")
            entry["example"] = ov.get("example", "")
            entry["overlay_provenance"] = ov.get("provenance", "catalog_overlay.json")

    for entry in cpp_plugins:
        ov = overlay.get(entry["id"], {})
        if ov:
            entry["summary"] = ov.get("summary", "")
            entry["description"] = ov.get("description", "")
            entry["example"] = ov.get("example", "")

    enums_out = sorted(desc["enums"].values(), key=lambda x: x["name"])

    catalog = {
        "catalog_version": "2.0.0",
        "schema_version": "1.0",
        "counts": {
            "lua_apis": len(lua_apis),
            "lua_events": len(lua_events),
            "components": len(components),
            "enums": len(enums_out),
            "messages": len(desc["messages"]),
            "cpp_plugins": len(cpp_plugins),
            "unresolved_lua_registrations": len(unresolved_lua),
        },
        "lua_apis": lua_apis,
        "lua_events": lua_events,
        "components": components,
        "enums": enums_out,
        "cpp_plugins": cpp_plugins,
    }
    report = {
        "counts": catalog["counts"],
        "unresolved_lua_registrations": unresolved_lua,
    }
    return catalog, report


def generate_markdown_docs(catalog: Dict[str, Any], out_dir: Path) -> None:
    out_dir.mkdir(parents=True, exist_ok=True)

    # 1. Lua API Reference
    lua_lines = [
        "# CaverEngine Lua API Reference (Generated)",
        "",
        f"Total verified Lua bindings: **{catalog['counts']['lua_apis']}** | Events: **{catalog['counts']['lua_events']}**",
        "",
    ]
    by_receiver: Dict[str, List[Dict[str, Any]]] = {}
    for api in catalog["lua_apis"]:
        rec = api["receiver"] or "Global"
        by_receiver.setdefault(rec, []).append(api)
    for rec in sorted(by_receiver.keys()):
        lua_lines.append(f"## {rec}")
        lua_lines.append("")
        for api in by_receiver[rec]:
            ctx = ", ".join(api["availability"])
            lua_lines.append(f"### `{api['signature']}`")
            lua_lines.append(f"- **Context**: `{ctx}` | **Call**: `{api['call_style']}` | **Provenance**: `{api['registration_provenance']}`")
            if api.get("runtime_guards"):
                lua_lines.append(f"- **Guards**: `{', '.join(api['runtime_guards'])}`")
            if api.get("description"):
                lua_lines.append(f"- **Notes**: {api['description']}")
            lua_lines.append("")
    (out_dir / "lua_api_reference.md").write_text("\n".join(lua_lines), encoding="utf-8")

    # 2. C++ Plugins Reference
    cpp_lines = [
        "# ReCaver C++ Plugin SDK Reference (Generated)",
        "",
        f"Total verified C++ plugin symbols: **{catalog['counts']['cpp_plugins']}**",
        "",
    ]
    for item in catalog["cpp_plugins"]:
        cpp_lines.append(f"### `{item['name']}` ({item['namespace']})")
        cpp_lines.append(f"```cpp\n{item['signature']}\n```")
        cpp_lines.append(f"- **Kind**: `{item['kind']}` | **Provenance**: `{item['provenance']}`")
        if item.get("description"):
            cpp_lines.append(f"- {item['description']}")
        cpp_lines.append("")
    (out_dir / "cpp_plugins_reference.md").write_text("\n".join(cpp_lines), encoding="utf-8")

    # 3. FileRift Components Reference
    comp_lines = [
        "# FileRift Components & Schema Reference (Generated)",
        "",
        f"Total registered components: **{catalog['counts']['components']}** | Enums: **{catalog['counts']['enums']}**",
        "",
    ]
    for comp in catalog["components"]:
        comp_lines.append(f"## {comp['short_name']} (`{comp['class_name']}`)")
        comp_lines.append(f"- **Extension Tag**: `{comp['extension_tag']}` | **Provenance**: `{comp['provenance']}`")
        if comp["fields"]:
            comp_lines.append("")
            comp_lines.append("| Field | Tag | Type | Wire | Schema Default | Runtime Default |")
            comp_lines.append("|---|---|---|---|---|---|")
            for f in comp["fields"]:
                t = f["type_name"] or f["proto_type"]
                comp_lines.append(f"| `{f['name']}` | {f['tag']} | `{t}` | {f['wire_type']} | `{f['schema_default'] or '-'}` | `{f['runtime_default'] or '-'}` |")
        comp_lines.append("")
    (out_dir / "filerift_components_reference.md").write_text("\n".join(comp_lines), encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description="Generate deterministic RubyGX engine catalog.")
    parser.add_argument("--caver", default="/home/quantumcreeper/CaverEngine")
    parser.add_argument("--sdk", default="/home/quantumcreeper/ReCaver-SDK")
    parser.add_argument("--ruby", default="/home/quantumcreeper/RubyNeo")
    parser.add_argument("--report", action="store_true", help="Print coverage & unresolved report")
    args = parser.parse_args()

    caver_root = Path(args.caver).resolve()
    sdk_root = Path(args.sdk).resolve()
    ruby_root = Path(args.ruby).resolve()

    overlay_path = ruby_root / "src/ruby/database/catalog_overlay.json"
    catalog, report = build_catalog(caver_root, sdk_root, overlay_path)

    gen_db_dir = ruby_root / "src/ruby/database/generated"
    gen_docs_dir = ruby_root / "src/ruby/docs/generated"
    gen_db_dir.mkdir(parents=True, exist_ok=True)
    gen_docs_dir.mkdir(parents=True, exist_ok=True)

    json_path = gen_db_dir / "ruby_engine_catalog.json"
    json_path.write_text(json.dumps(catalog, indent=2, sort_keys=True) + "\n", encoding="utf-8")

    generate_markdown_docs(catalog, gen_docs_dir)

    report_path = gen_db_dir / "catalog_coverage_report.json"
    report_path.write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")

    qrc_path = gen_db_dir / "catalog.qrc"
    qrc_content = """<RCC>
    <qresource prefix="/catalog">
        <file alias="ruby_engine_catalog.json">ruby_engine_catalog.json</file>
        <file alias="lua_api_reference.md">../../docs/generated/lua_api_reference.md</file>
        <file alias="cpp_plugins_reference.md">../../docs/generated/cpp_plugins_reference.md</file>
        <file alias="filerift_components_reference.md">../../docs/generated/filerift_components_reference.md</file>
    </qresource>
</RCC>
"""
    qrc_path.write_text(qrc_content, encoding="utf-8")

    if args.report:
        print(json.dumps(report["counts"], indent=2))
        print(f"Unresolved Lua registrations: {len(report['unresolved_lua_registrations'])}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
