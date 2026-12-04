#!/usr/bin/env bash
set -euo pipefail

test_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root="$(cd "$test_dir/../../.." && pwd)"
blender="${1:?Pass the Blender executable}"
resources="${2:?Pass the game resources directory}"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

"${CC:-clang}" -O2 -I"$root/src" -c "$root/src/stb/stb_image_write_impl.c" -o "$work/stb.o"
"${CXX:-clang++}" -std=c++17 -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -I"$root/src" -I"$root/include" "$test_dir/export.cpp" \
    "$root/src/tools/pod_loader.cpp" "$root/src/tools/gltf_export.cpp" "$work/stb.o" \
    -o "$work/export"

for model in hiro bat hiro_stand; do
    dir="$work/$model"
    mkdir "$dir"
    cp "$resources/$model.POD" "$dir/source.pod"
    fps="$("$work/export" "$dir/source.pod" "$dir/input.glb")"
    printf '{"version":1,"format":"pod","fps":%s,"name":"%s.POD"}\n' "$fps" "$model" >"$dir/request.json"
    "$blender" -b --factory-startup --python-exit-code 1 --python "$test_dir/roundtrip.py" -- "$dir"
done
"$work/export" "$work/hiro/authored.pod" "$work/hiro/reopened.glb" >/dev/null
dir="$work/clip_library"
mkdir "$dir"
cp "$work/hiro_stand/source.pod" "$dir/source.pod"
cp "$work/hiro_stand/input.glb" "$dir/input.glb"
"$work/export" "$resources/hiro_run.POD" "$dir/run.glb" >/dev/null
printf '{"version":1,"format":"pod","fps":30,"name":"hiro_stand.POD","selected_clip":"hiro_stand","clips":[{"name":"hiro_run","file":"run.glb"}]}\n' >"$dir/request.json"
"$blender" -b --factory-startup --python-exit-code 1 --python "$test_dir/roundtrip.py" -- "$dir"

"$work/export" "$work/clip_library/authored.pod" "$work/clip_library/reopened.glb" >/dev/null

dir="$work/glb"
mkdir "$dir"
cp "$work/hiro/input.glb" "$dir/source.glb"
python3 - "$dir" <<'PY'
import json
import sys
from pathlib import Path
folder = Path(sys.argv[1])
(folder / "request.json").write_text(json.dumps(dict(
    version=1, format="glb", name="source.glb", source=str(folder / "source.glb"))))
PY
"$blender" -b --factory-startup --python-exit-code 1 --python "$test_dir/roundtrip.py" -- "$dir"
