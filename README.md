# IMPORTANT INSTALLATION NOTICE

Since this is my first time creating an installer for an application, there is currently a small installation limitation.

**Before starting the installation:**

1. Create a new folder named `ForgeEngine` in your preferred installation location.
2. When the installer asks you to choose an installation directory, select the `ForgeEngine` folder you just created.

**Why is this necessary?**

Without a separate folder, all four required Forge Engine files may be placed directly into the selected directory instead of inside their own folder.

Sorry for the inconvenience, and thank you for trying Forge Engine!

*This limitation may be addressed in a future release.*

**View the roadmap by going to the bottom!**

# Forge Engine

<img width="1920" height="1048" alt="{6928A097-C49D-4458-880C-3900162C7D7A}" src="https://github.com/user-attachments/assets/7f01f367-4dac-4366-8f62-a0bbb44fed9f" />

**An open-source 3D game engine and editor built with C++ and raylib.**

Forge Engine is a custom game engine designed to provide an accessible and flexible environment for creating 3D games. It includes a customizable editor, scene management, asset browsing, model importing, lighting, materials, and more.

The project is actively developed and welcomes community contributions, improvements, and independent forks.

## 🚀 Current Features

<img width="1920" height="1048" alt="{C0FAA785-F4C4-4C9F-9F82-6EBA33BC4B85}" src="https://github.com/user-attachments/assets/520b54eb-00b4-4044-a90f-f28818c6db9d" />

### Editor
- Customizable dockable editor interface.
- Scene hierarchy and object management.
- Inspector for editing object properties.
- Built-in console and logging.
- Asset browser with filesystem integration.
- Drag-and-drop asset importing.

### 3D Viewport
- Perspective camera with orbit, pan, and zoom.
- Move, rotate, and scale gizmos.
- Object selection and highlighting.
- World grid and axis visualization.
- Support for primitive objects and imported models.

### Rendering
- OpenGL rendering through raylib.
- Blinn-Phong lighting.
- Directional, point, and spot lights.
- Ambient lighting.
- Albedo colors and textures.
- Specular, shininess, and emissive materials.
- Transparency support.

### Model and Asset Support
- OBJ
- glTF / GLB
- IQM
- VOX
- M3D

## 🛠️ Technology

- **Language:** C++17
- **Graphics:** OpenGL 3.3
- **Windowing and rendering:** raylib
- **Build system:** CMake
- **Build tool:** Ninja
- **Compiler:** GCC / MinGW-w64

## 📦 Building From Source

Forge Engine currently uses the MSYS2 UCRT64 environment for development.

### Requirements

Install MSYS2 and open the UCRT64 terminal.

Install the required packages:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-raylib git
```

CMake can also automatically download and build raylib 5.5 if it isn't installed.

### Compile

Navigate to the Forge Engine source directory:

```bash
cd /path/to/ForgeEngine
```

Configure the project:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
```

Build the engine:

```bash
cmake --build build
```

Run the editor:

```bash
./build/ForgeEditor
```

### Run Tests

Forge Engine includes automated tests for several engine systems.

```bash
ctest --test-dir build --output-on-failure
```

## 🎮 Controls

| Input | Action |
|---|---|
| Right mouse drag | Orbit camera |
| Middle mouse drag | Pan camera |
| Shift + right mouse drag | Pan camera |
| Mouse wheel | Zoom |
| Left click | Select object |
| F | Focus selected object |
| Q | Select tool |
| W | Move tool |
| E | Rotate tool |
| R | Scale tool |
| Delete | Delete selected object |
| F2 | Rename selected hierarchy item |
| Esc | Cancel docking drag |

Additional controls and editor functionality are available through the interface.

## 🗺️ Development Roadmap

<img width="1672" height="941" alt="ForgeEngineRoadmap" src="https://github.com/user-attachments/assets/0a6b99d5-5cfe-40ea-8193-a3d2d6f21519" />

Forge Engine is still in active development. Planned features include:

- Bullet Physics integration.
- ForgeScript scripting language.
- Project and scene saving.
- Prefab support.
- Play mode.
- Additional rendering features.
- Further editor improvements.
- Additional graphics backends, including Vulkan.

Planned features are not necessarily available in the current release.

## 🌍 Open Source and Contributions

Forge Engine is intended to be an open-source project that anyone can explore, improve, and build upon.

You are welcome to:

- Report bugs and suggest improvements.
- Submit contributions and pull requests.
- Improve existing systems.
- Experiment with new features.
- Create your own forks and independent versions.

Community contributions are welcome.

## ⚠️ Development Status

Forge Engine is currently in its **Alpha stage**.

Features are still being developed, and bugs, incomplete functionality, and breaking changes should be expected.

Use the issue tracker to report problems or suggest improvements.

## About

Forge Engine is an independently developed project built with the goal of creating a flexible and approachable game development environment.

**Built to be shared, improved, and expanded by the community.**
