# RubyForge Blender bridge

In Ruby Studio, open a model and choose **Open in Blender**. The Asset Browser
context menu and Sketch panel open the same bridge. Ruby uses the Blender path
from **Tools → Blender**, searches PATH, or prompts for an executable. It starts
a dedicated Blender session with the bundled Python add-on.

Edit the imported collection in Blender. Open **3D View →
Sidebar → Ruby → Save to Ruby**, or press **Ctrl+S** in a Ruby-launched session.
Ruby refreshes the affected asset and acknowledges each save in the Blender
sidebar. Use **Copy Save Report** for the full diagnostics. The session creates
a same-named recovery `.blend` in Ruby's local app data folder. Ruby preserves a
copy of the original asset there before the first overwrite and detects outside
edits and unsaved Ruby sketches before writing.

**Save GLB Copy** creates a separate asset for edits such as POD topology or
material changes. Blender's **Save As** can still write a standalone .blend.
The ordinary copy shortcut stays **Ctrl+C**.

## Model formats

- **GLB** opens directly in Blender. Ruby receives a GLB export of the session
  collection. Blender's glTF exporter defines which features survive the
  round trip.
- **WorldMesh** stages geometry, normals, UV scale, vertex colors and basic
  materials. Save the edited mesh as native WorldMesh or GLB. A native return
  uses the Caver importer and rebuilds collision triangles when the original
  had collision enabled. WorldMesh materials use external texture references,
  so use GLB to keep new textures embedded.
- **POD 2.0** opens through Ruby's native POD/GLB exporter. The preview
  includes the skeleton, textures when found, and available animation. A
  motion-only POD can use a companion model for preview when Ruby's POD
  loader resolves one in the active asset folder. Sibling clips matching the
  companion rig appear as Blender Actions and the requested clip plays first.
  Use the Ruby clip menu to preview another action. Edits to existing POD
  assets target the active source clip, including sibling clips.

## Create an animation

In Blender's Ruby sidebar, choose **Blank Clip** to start on the base rig
with an empty action, or **Duplicate Clip** to copy the selected action's
keys. Use the clip menu to switch clips. **Copy Save Report** includes the active
clip and count.

Select a new POD clip and save. Ruby assigns a rig-prefixed filename so it can
discover the motion asset alongside the other clips when you reopen the rig.
The POD is sampled over the Blender playback range at the source asset's frame
rate. An unkeyed POD clip is saved as a held pose. GLB saves the model and its
clip library together, and RubyForge restores blank drafts on reopen.

With Blender Lab MCP, call the same operators using its
`execute_blender_code` tool. Pass a unique name to either creation command.

```python
import bpy

bpy.ops.rubyforge.create_clip(name="hiro_new", mode="BLANK")
bpy.ops.rubyforge.create_clip(name="hiro_variant", mode="COPY")
bpy.ops.rubyforge.clip(name="hiro_new")
bpy.ops.rubyforge.publish()
```

## POD edit contract

- Vertex positions and the first UV set are mapped by stable source vertex ID.
  A bind-space edit on a skinned mesh is converted back into source mesh space.
  Topology, vertex splitting and creating a new UV seam require GLB or the
  separate game POD converter.
- The bridge compares Blender's animation before and after editing. It
  updates compatible existing translation, rotation and scale samples in
  the POD frame grid. A changed basis, clip range, missing channel, or
  conflicting shared key is reported. **Edit a POD Sample** queues a direct
  edit to an existing source sample using POD coordinates. Quaternion order
  is XYZW. Queued edits appear in the returned asset after reopening it.
- The patcher copies the original data and changes only the edited fields.
  It preserves texture references, material records, bone weights, index
  streams, unknown blocks and unedited samples. Packed vertex streams,
  unpack matrices, matrix animation and topology-changing edits are outside
  the return path. The source remains available for conversion through the
  normal Ruby POD export tool. **Send Including Normals** can also patch
  compatible existing float normal streams without introducing vertex splits.

The patch layout follows PowerVR's `PVRTModelPOD.cpp` and `PVRTVertex.h` in the
Caver checkout. Ruby's native POD loader and the older SwordigoDesktop
RubyForge tools supplied the existing asset and round-trip conventions.

## Standalone Blender extension

Ruby starts the bundled bridge without installing an extension in your
Blender profile. To install it separately, build a ZIP with Blender 4.2+
and install that ZIP from disk in Blender's Preferences.

```sh
blender --command extension build --source-dir tools/blender/rubyforge
```

The installed extension can open an existing Ruby session by selecting
its `request.json`. Keep the Ruby session open while Blender publishes results.

## Blender Lab MCP

The bridge integrates with the official Blender Lab MCP add-on. Enable
**Start Blender Lab MCP for RubyForge sessions** in Ruby's Blender tools.
Ruby starts a session with Blender's online-access option, and RubyForge
binds the official bridge to `127.0.0.1:9876`. RubyForge stops its listener
when the session ends. The official MCP client uses stdio and connects to
that port. One RubyForge Blender session at a time can use this endpoint.

The add-on exposes the staged model to Blender Python through the normal MCP
tools. In a Ruby-launched session, `rubyforge.session_summary(bpy.context)`
returns geometry and active-clip metadata. `bpy.ops.rubyforge.publish()`
submits a save to Ruby. Read `receipt.json` in the active staging directory
for the final status and the path Ruby wrote.

## Regression checks

```sh
tools/blender/tests/run.sh /path/to/blender /path/to/game/resources
```

The tests cover byte-identical POD returns, vertex and UV fields on skinned
assets, a one-sample animation edit, rejection of a missing vertex ID, and GLB
export scoped to the imported collection. They also cover new POD clips and
reopening GLB drafts.
