# Ruby desktop UI policy

RubyGX uses one palette across the desktop workspace. The palette covers the window chrome, docks, inspector, terminal, source editor, Options and desktop authoring dialogs. Keep the editor visually distinct while borrowing interaction patterns from other tools.

## Appearance

| Theme | Intended use |
| --- | --- |
| Code Dark | Default for new settings. Neutral work surfaces with a blue navigation accent. |
| Ruby Blue | Original blue-gray workspace with a rose accent. Existing theme ID 0. |
| Graphite | Neutral charcoal workspace with muted highlights, informed by Blender. |
| Full Black | Near-black panels with stronger separators and brighter focus indicators. |
| Light Studio | Experimental. Some icons and overlays have limited contrast. Dark themes are the recommended choice. Existing theme ID 1. |

Keep persisted theme IDs stable. Apply changes immediately from Ruby Options → Appearance. Rendered game colors, asset previews and gizmo axis colors belong to their respective viewport modes.

## Qt Widgets and QML

- The shared desktop color source is [ruby_theme.h](../src/ruby/theme/ruby_theme.h). Use semantic brushes from `QPalette` in widget painters, semantic roles in shared QSS, and the `qml_tokens()` map in desktop QML. Supply the map before loading a `QQuickWidget` source so its first frame uses the active theme.
- Use the canvas for documents and output, the surface for panels, and the raised surface for controls and headers. Separate regions with one subdued divider. Use compact, consistent spacing for adjacent controls and reserve larger gaps for page-level grouping.
- Give hover, keyboard focus, selection, disclosure, disabled state and validation distinct treatments. Reserve danger colors for destructive intent and errors. An expanded Inspector section stays neutral and shows its state through the chevron; a selected component row uses the selection color. Use text or an icon alongside color when communicating status.
- Keep text, actions and keyboard paths usable in narrow docks. Let long document and path labels elide, wrap or scroll as appropriate. Use the OS text scaling and verify the work area at normal and high display density.
- Use the native Source editor for scene hooks so line numbers, completion, hover documentation and compiler feedback follow the same behavior.
- In the code editor, keep regular text, syntax colors, selected text, the active line, gutters, completion and diagnostics distinct. Draw editor chrome from the shared palette. Preserve the language-specific source highlighter and check contrast in each supported dark preset.
- Ruby Options owns persistent editor preferences and desktop integration. External entry points open its relevant page. Place contextual commands, like editing a component or launching a model handoff, alongside the work that uses them.
- Ruby Touch retains its mobile layout and theme lifecycle. Follow the same visual role vocabulary for mobile QML without importing desktop dimensions or window behavior.

## Local design references

- **Blender** — `blender-main/source/blender/editors/interface/interface_widgets.cc`, widget color state handling around line 3330. Its distinction between default, selected and active controls informed the charcoal palette and neutral section headers.
- **Godot** — `godot-4.7.2-stable/editor/themes/editor_theme_manager.cpp`, CodeEdit theme wiring around lines 516 and 608. Its separate roles for caret, selection, line numbers and completion informed Source editor chrome.
- **VS Code** — Use the general desktop conventions of restrained chrome, docked workspace tools and a single navigable settings entry point. Use Ruby’s own layout, typography and branding.

## Desktop verification

Check theme persistence across reopening, keyboard navigation through Options and Inspector headers, and matching colors across the workspace, the QML Add Object picker and the native Script Hooks dialog. Open a populated scene and verify that identity, transform, Lua hooks, inherited fields, asset links and component actions remain usable with the Inspector dock narrowed.
