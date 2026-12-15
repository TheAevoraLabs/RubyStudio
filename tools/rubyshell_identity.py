"""Reserve a checkout-wide RubyShell build number and generate RubyShellBuildIdentity.h."""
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


def generate(output):
    metadata = json.loads((ROOT / "config/rubyshell_metadata.json").read_text())
    number = reserve_local_number(ROOT / ".rubyshell-build-number", metadata["absolute_build"])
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

    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(
        "#pragma once\n"
        f"#define RUBYSHELL_BUILD_IDENTITY {json.dumps(identity)}\n"
        f"#define RUBYSHELL_VERSION_STR {json.dumps(version_short)}\n"
        '#define RUBYSHELL_RUNTIME_BANNER "RubyShell, Powered by Aevora\'s ReCaver RUNTIME"\n'
        '#define RUBYSHELL_EDITION_STR "ReCaver edition RUBY"\n'
    )


if __name__ == "__main__":
    generate(Path(sys.argv[1]))
