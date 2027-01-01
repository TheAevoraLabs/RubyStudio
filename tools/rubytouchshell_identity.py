"""Reserve a checkout-wide RubyTouchShell build number and generate RubyTouchShellBuildIdentity.h."""
import json
from pathlib import Path
import subprocess
import sys

if sys.platform == "win32":
    import msvcrt

    def lock_counter(stream):
        stream.seek(0)
        msvcrt.locking(stream.fileno(), msvcrt.LK_LOCK, 1)
else:
    import fcntl

    def lock_counter(stream):
        fcntl.flock(stream, fcntl.LOCK_EX)


ROOT = Path(__file__).resolve().parents[1]


def reserve_local_number(state, floor=0):
    with state.with_suffix(".lock").open("a+b") as lock:
        lock_counter(lock)
        previous = state.read_text().splitlines() if state.exists() else []
        number = max([floor, *(int(value) for value in previous)]) + 1
        pending = state.with_suffix(".tmp")
        pending.write_text(f"{number}\n")
        pending.replace(state)
    return number


def generate(output, caver_root=None, viewport_backend="legacy"):
    metadata = json.loads((ROOT / "config/rubytouchshell_metadata.json").read_text())
    number = reserve_local_number(ROOT / ".rubytouchshell-build-number", metadata["absolute_build"])
    try:
        commit = subprocess.check_output(
            ["git", "rev-parse", "--short", "HEAD"], cwd=ROOT, text=True,
            stderr=subprocess.DEVNULL
        ).strip()
    except (OSError, subprocess.CalledProcessError):
        commit = "revision unavailable"

    identity = (
        f'{metadata["name"]} {metadata["version"]} build {metadata["release_build"]}'
        f' (absolute {number}, {commit})'
    )
    version_short = f'{metadata["version"]} build {metadata["release_build"]}'

    caver_identity = "RubyCaver unavailable"
    caver_short = "unavailable"
    if caver_root:
        caver_path = Path(caver_root)
        caver_meta_path = caver_path / "build/engine_metadata.json"
        if caver_meta_path.exists():
            caver_meta = json.loads(caver_meta_path.read_text())
            ver = caver_meta.get("version", "unknown")
            if ver.startswith("1.0-"):
                ver = ver[4:]
            try:
                caver_commit = subprocess.check_output(
                    ["git", "rev-parse", "--short", "HEAD"], cwd=caver_path, text=True,
                    stderr=subprocess.DEVNULL
                ).strip()
            except (OSError, subprocess.CalledProcessError):
                caver_commit = "revision unavailable"
            caver_inc = output.parent / "CaverBuildIdentity.inc"
            builder = caver_path / "tools/build_identity.py"
            if builder.exists():
                subprocess.check_call(
                    [sys.executable, str(builder), str(caver_inc), "--ruby"],
                    cwd=caver_path,
                )
                caver_identity = json.loads(caver_inc.read_text().strip())
            else:
                caver_identity = (
                    f'RubyCaver {ver} build {caver_meta.get("release_build", 0)}'
                    f' (Swordigo baseline {caver_meta.get("swordigo_baseline", "unknown")}, {caver_commit})'
                )
            caver_short = f"ReCaver {ver}"

    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(
        "#pragma once\n"
        f"#define RUBYTOUCHSHELL_BUILD_IDENTITY {json.dumps(identity)}\n"
        f"#define RUBYTOUCHSHELL_VERSION_STR {json.dumps(version_short)}\n"
        f"#define RUBYTOUCHSHELL_VERSION_NAME {json.dumps(metadata['version'])}\n"
        '#define RUBYTOUCHSHELL_RUNTIME_BANNER "RubyTouchShell, Powered by Aevora\'s ReCaver RUNTIME"\n'
        '#define RUBYTOUCHSHELL_EDITION_STR "ReCaver edition RUBY TOUCH"\n'
        f"#define RUBY_CAVER_BUILD_IDENTITY {json.dumps(caver_identity)}\n"
        f"#define RUBY_CAVER_VERSION_SHORT {json.dumps(caver_short)}\n"
        f"#define RUBY_TOUCH_VIEWPORT_BACKEND_STR {json.dumps(viewport_backend)}\n"
    )


if __name__ == "__main__":
    out_path = Path(sys.argv[1])
    caver_dir = sys.argv[2] if len(sys.argv) > 2 else None
    backend = sys.argv[3] if len(sys.argv) > 3 else "legacy"
    generate(out_path, caver_root=caver_dir, viewport_backend=backend)
