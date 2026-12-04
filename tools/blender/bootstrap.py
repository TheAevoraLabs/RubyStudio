"""Load the bundled RubyForge extension in a Blender instance launched by Ruby."""

import json
import sys
from pathlib import Path

import bpy

directory = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
sys.path.insert(0, str(directory))
import rubyforge

bpy.ops.wm.read_factory_settings(use_empty=True)
rubyforge.register()


def open_request():
    try:
        # Default objects in a factory-started Blender are outside this session.
        rubyforge.open_session(bpy.context, directory)
    except Exception as error:
        rubyforge.atomic_write(directory / "startup-error.json", json.dumps(
            {"status": "error", "message": str(error)}).encode())
        raise
    return None


bpy.app.timers.register(open_request, first_interval=0.1)
