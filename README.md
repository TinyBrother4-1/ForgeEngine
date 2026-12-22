# Forge Engine

A custom C++17 3D game engine and editor (raylib + OpenGL, Bullet Physics planned, CMake, GCC) with its own
visual scripting language, **Forge**. Not based on Unreal, Unity or Godot.

**Current status: Stage 4 (rendering and viewport tools) complete.** See the feature list below.

## Required MSYS2 packages (UCRT64 shell)

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc \
                   mingw-w64-ucrt-x86_64-cmake \
                   mingw-w64-ucrt-x86_64-ninja \
                   mingw-w64-ucrt-x86_64-raylib \
                   git
```

If `raylib` is not installed, CMake downloads and builds raylib 5.5 from GitHub automatically
(needs internet; disable with `-DFORGE_FETCH_RAYLIB=OFF`).
Bullet Physics (`mingw-w64-ucrt-x86_64-bullet`) is not needed until Stage 5.

## Build

```bash
cd ForgeEngine
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
ctest --test-dir build --output-on-failure
```

## Run

```bash
./build/ForgeEditor                 # open the editor window
./build/ForgeEditor --smoke-test 120   # run 120 frames then exit (exit code 0 = OK)
./build/ForgeEditor --assets path/to/Assets   # asset folder to browse (default ./Assets, created if missing)
./build/ForgeEditor --config path/to/Config    # where the editor layout is saved (default ./Config)
./build/ForgeEditor --smoke-test 30 --screenshot out.png   # save the last frame as PNG
```

## Controls

| Where | Input | Action |
|---|---|---|
| Viewport | Right mouse drag | Orbit (hold W/A/S/D and Q/E to fly while held) |
| Viewport | Shift + right drag, or middle drag | Pan |
| Viewport | Mouse wheel | Zoom |
| Viewport | Left click | Select object (click empty space to deselect) |
| Viewport | F | Focus selected object |
| Viewport | Q / W / E / R (or toolbar) | Select / Move / Rotate / Scale tool |
| Viewport | Drag a gizmo handle | Move along a world axis / rotate about a world axis / scale along the object's own axis |
| Assets -> Viewport | Drag a model file onto the ground | Place the model at the drop point |
| Assets -> Viewport / Inspector | Drag a texture file onto an object / the texture field | Assign the albedo texture |
| Anywhere | Delete | Delete selected object (not while typing) |
| Hierarchy | Click / double-click / F2 | Select / rename / rename |
| Hierarchy | Drag onto another row | Make child (keeps world position); drop on empty space = scene root |
| Hierarchy | Eye dot | Show / hide (hides children too) |
| Inspector | Drag a number field | Scrub the value; click without moving to type one (Enter applies, Esc cancels) |
| Assets | Double-click folder | Open |
| Assets | Drop files from the OS onto the panel | Import (copies into the current folder) |
| Console | Level buttons | Filter; Clear; Auto-scroll |
| Dock | Drag a tab | Move that panel (a preview shows where it will land) |
| Dock | Drop on another panel's tab bar | Insert into that tab group at the marked position |
| Dock | Drop in the middle of a panel | Add as a tab |
| Dock | Drop near a panel's left/right/top/bottom edge | Split that panel and dock on that side |
| Dock | Drop within 18 px of the window edge | Dock along the whole editor edge |
| Dock | Drag empty tab-bar space | Move the whole tab group |
| Dock | Drag the strip between panels | Resize (min pane size enforced) |
| Dock | Esc while dragging | Cancel the drag |
| Title bar | Reset Layout | Restore the default layout |

The layout is saved to `Config/EditorLayout.forgelayout` after every change and on exit, and loaded on start.
An invalid or outdated file is ignored with a console warning and the default layout is used.

## Layout

```
CMakeLists.txt
main.cpp                      entry point, command-line parsing
Engine/Core/                  Log, Application (window + main loop), Version
Engine/Scene/                 Scene: objects, hierarchy, transforms, lights, materials (no rendering/UI code)
Engine/Rendering/             SceneRenderer: lit shader, primitives, model/texture caches, transparency (no editor code)
Engine/Assets/                AssetType: file extension classification
Editor/                       EditorApplication (frame loop), EditorContext (scene + selection)
Editor/Docking/               DockModel (layout tree, move/dock/serialize; no drawing), DockSpace (tab bars, drag previews, splitters)
Editor/UI/                    Theme, Ui (immediate-mode widgets: buttons, text/number fields, scrolling)
Editor/Panels/                Panel base, Hierarchy, Inspector, Console, AssetBrowser
Editor/Viewport/              EditorCamera, ViewportPanel (picking, outline, light icons), Gizmo + GizmoMath
Tests/                        test_log.cpp, test_scene.cpp, test_dock.cpp, test_gizmo.cpp (CTest)
Resources/ Tools/             reserved for later stages
```

Dependency direction: `main.cpp -> Editor -> Engine -> raylib`. Engine code never includes Editor code.

## Feature list

### Done
- Stage 1: CMake build, raylib window + OpenGL 3.3, thread-safe log, `--smoke-test`
- Stage 2:
  - Fixed-layout editor: viewport, hierarchy, inspector, console, asset browser
  - Viewport: perspective orbit/pan/zoom camera, grid, colored world axes, click picking (ray vs. object-space shape), selection outline, focus (F), simple fixed lighting for readability
  - Scene: create / delete (with children) / rename / reparent (cycle-safe, keeps world transform) / show-hide
  - Inspector: name, visible, position / rotation / scale, mesh type (None, Cube, Sphere, Cylinder, Plane), color
  - Console: live engine log with level filters, counts, clear, auto-scroll
  - Asset browser: real folder on disk, navigation, new folder, rename, delete (two-click confirm), import by drag-and-drop, type-colored tiles
  - Tests: log, scene (hierarchy, cycles, transform round-trip, reparent), asset classification

- Stage 3:
  - Real dock tree: every panel is owned by exactly one tab group; the tree is validated after each change
  - Drag tabs between groups, reorder, merge into tabs, split left/right/top/bottom, dock at window edges, move whole groups
  - Live drop previews; splitter resizing with minimum pane size
  - Versioned layout file, saved on change and exit, restored on start; bad files are rejected safely
  - Reset Layout button
  - Tests: dock model (moves, splits, collapse, invalid moves, resize, serialization, rejection of bad files)

- Stage 4:
  - SceneRenderer: Blinn-Phong shader with up to 8 directional / point / spot lights (built-in default light when the scene has none), ambient light, albedo color + texture, specular / shininess / emissive, transparency (sorted, no depth write)
  - Model loading (OBJ, glTF/GLB, IQM, VOX, M3D via raylib) with caching; drag a model from the asset browser into the viewport
  - Texture assignment by dragging a texture onto an object or the inspector's texture field
  - Move / rotate / scale gizmos with constant on-screen size; W/E/R/Q hotkeys
  - Camera: orbit, pan, zoom, focus, WASD fly; click picking for primitives, models (bounding box), groups and lights; light icons and direction lines
  - Inspector sections for materials and lights; Sun / Point / Spot buttons in the hierarchy
  - Tests: gizmo math (ray/axis, ray/plane, angles vs. rotation matrices, world-matrix edits through rotated/scaled parents)

### Not done yet
- Stage 4 leftovers: shadows, skybox, fog, post-processing, frustum culling, instancing, PBR, snapping, a material asset type (materials live on objects for now), model/texture paths are absolute (project-relative paths arrive in Stage 7), loaded models stay in memory until exit, FBX is not supported by raylib
- Stage 3 leftovers: floating (detached) windows, closing/re-opening panels, multiple viewports
- Stage 5: Bullet | Stage 6: Forge scripting | Stage 7: projects/scenes/prefabs saving | Stage 8: play mode | Stage 9: expansion
- Not implemented: undo/redo, multi-select, sibling reordering, asset previews/thumbnails, dragging assets into the scene, play/pause/stop, physics/script inspector sections, scene saving (the starter scene is rebuilt on every launch)
