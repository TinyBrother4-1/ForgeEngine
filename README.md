# Forge Engine

⚠️ Important Installation Notice

Since this is one of my first application installers, there is currently a small installation limitation.

Before Installing

Create a new folder named ForgeEngine in your preferred installation location.

When the installer asks you to choose an installation directory, select the ForgeEngine folder you just created.

Continue with the installation.

**Why is this necessary?**

Without a separate folder, the four required Forge Engine files may be placed directly into the selected directory instead of being organized inside their own folder.

I apologize for the inconvenience, and thank you for trying Forge Engine!

This limitation may be addressed in a future release.

Thank you for supporting Forge Engine!

**View the roadmap by scrolling down!**

An open-source 3D game engine and editor built with C++ and raylib.

Forge Engine is an independently developed game engine designed to provide an accessible and flexible environment for creating 3D games.

It features a customizable editor, scene management, asset browsing, model importing, lighting, materials, and more.

Forge Engine is actively developed, and community contributions, improvements, and independent forks are welcome.

## 🚀 Current Features

<img width="1920" height="1048" alt="image" src="https://github.com/user-attachments/assets/6e5bf10f-54fd-48d2-84bf-874b67f81f10" />

### Editor
- Customizable, dockable editor interface.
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

| Component | Technology |
|---|---|
| Programming language | C++17 |
| Graphics API | OpenGL 3.3 |
| Windowing and rendering | raylib |
| Build system | CMake |
| Build tool | Ninja |
| Compiler | GCC / MinGW-w64 |

## 📦 Building From Source

Forge Engine currently uses the MSYS2 UCRT64 environment for development.

### Requirements

1. Install [MSYS2](https://www.msys2.org/).
2. Open the **UCRT64 terminal**.
3. Install the required packages:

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

<img width="1672" height="941" alt="ForgeEngineRoadmap" src="https://github.com/user-attachments/assets/ff290179-5b7c-4767-a27a-11c411f108a0" />

Forge Engine is actively evolving. Its roadmap outlines planned development stages, upcoming features, and long-term goals.

Planned features include:

- Bullet Physics integration.
- ForgeScript scripting language.
- Project and scene saving.
- Prefab support.
- Play mode.
- Additional rendering features.
- Further editor improvements.
- Additional graphics backends, including Vulkan.

**Important:** Planned features are not necessarily available in the current release. Check the roadmap for development progress and status updates.

## 🌍 Open Source and Contributions

Forge Engine is intended to be an open-source project that anyone can explore, improve, and build upon.

You are welcome to:

- Report bugs and suggest improvements.
- Submit contributions and pull requests.
- Improve existing systems.
- Experiment with new features.
- Create your own forks and independent versions.

Community contributions are appreciated and help Forge Engine grow.

## ⚠️ Development Status

Forge Engine is currently in its **Alpha stage**.

The engine is still under active development. Bugs, incomplete functionality, and breaking changes should be expected.

Please use the GitHub issue tracker to report problems or suggest improvements.

## 📄 License

Forge Engine is licensed under the **MIT License**.

You are free to use, modify, distribute, and fork the project under the terms of the license.

See the [LICENSE](LICENSE) file for the full license text.

## About Forge Engine

Forge Engine is an independently developed project built with the goal of creating a flexible and approachable game development environment.

**Built to be shared, improved, and expanded by the community.**
