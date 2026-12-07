# DXI

Deferred Direct3D 12 renderer, written to learn the API.

A frame is `ShadowPass` (depth per light into a shared atlas), `BasePass` (scene into a
G-buffer), `LightPass` (shades it with a full screen triangle), then the ImGui panel.

- Directional, point and area lights, 4 at once (`MAX_LIGHTS`)
- Shadow atlas, 2048 per slice and 512 per point light cube face
- Six material slots: diffuse, normal, specular, metalness, roughness, AO. Mips on upload
- Primitives: cube, plane, UV sphere with adjustable density
- Scenes: a built in test set, Sponza, and the Cornell Box
- Loaders: Wavefront OBJ, glTF 2.0
- Constant buffers defined once and shared by C++ and HLSL, `DXI/shaders/SharedTypes.h`
- PIX markers per pass and per object
- Debug panel spawns primitives and lights from assets found on disk
- Click to select, with tint and box highlight. Move and rotate gizmos (`1`/`2`, Ctrl snaps)
- Resizable window. The renderer draws into any `HWND`, so other hosts can embed it
- `import dxi` Python module and a PySide6 editor, see [Python](#python)

Covers the `DXI` project only. Sibling folders in the repository are older experiments.

## Quick start

```sh
setup.bat            # download assets, configure into build\
build.bat            # Debug
build.bat Release
```

Run `build\bin\Debug\DXIApp.exe`. `setup.bat` calls `download_assets.bat`, and `build.bat`
configures first if there is no build tree, so either script alone works on a fresh clone.

## Scenes

```sh
DXIApp.exe                     # built in: cubes, ground, sphere, Spot
DXIApp.exe -scene sponza       # Sponza alone, at the origin
DXIApp.exe -scene cornell      # Cornell Box, one ceiling light
DXIApp.exe -sponza -cornell    # shorthands for the two above
DXIApp.exe -scene both         # built in and Sponza, Sponza 40 units along +Z
```

In `both`, Sponza is offset clear of the ground plane, and the sun's shadow box stays sized
to the built in scene, so Sponza goes unshadowed. Use `-scene sponza` for shadows on it.

The Cornell Box is built to the measurements published at
[graphics.cornell.edu](https://www.graphics.cornell.edu/online/box/data.html), divided by 100
and mirrored on X for our left handed space. **No colour bleeding**: the famous red and green
cast onto the white walls is indirect light, and this renderer only does direct.

The scene is fixed at startup; there is no runtime teardown path.

## Command line

`-name`, `--name` or `/name`, case insensitive. Values as `-width 1920` or `-width=1920`.
Output goes to the debug output, not a console, so attach a debugger or use DebugView.

| Switch | Effect |
| --- | --- |
| `-scene default\|sponza\|both\|cornell` | Which scene to build. Default `default`. |
| `-sponza`, `-cornell` | Shorthand for the matching `-scene`. |
| `-gpuvalidation` | GPU based validation. Commonly 10x slower. |
| `-nodebuglayer` | Skip the debug layer. Needed without Graphics Tools. |
| `-nobreak` | Do not break into the debugger on debug layer messages. |
| `-warp` | WARP software adapter, to tell a driver bug from an engine bug. |
| `-vsync` | Sync interval 1. Off by default. |
| `-width N`, `-height N` | Window size in pixels. |
| `-help`, `-?` | This list. |

## Python

The engine runs in-process as the `dxi` module (pybind11) and draws into a window you own.
Python 3.12 for both the module and the editor.

```sh
cmake --build build --config Debug --target DXIPython
py -3.12 -m venv python\.venv
python\.venv\Scripts\pip install -r python\requirements.txt
python\.venv\Scripts\python python\editor\main.py [--config Release] [--engine-args "-scene sponza"]
```

- Output: `build/bin/<config>/dxi.cp312-win_amd64.pyd`, next to the DLLs. CMake looks for exactly
  Python 3.12. Point it at another 3.12 install with `-DPython_EXECUTABLE=...`. Skip with `-DDXI_BUILD_PYTHON=OFF`.
- Visual Studio: right click `DXIEditor` > Set as Startup Project, then F5. It builds the module
  and runs the editor with `python/.venv` (else the Python CMake found), so engine C++
  breakpoints work. Re-run `cmake` after creating the venv. Switches: `-DDXI_EDITOR_ARGS=...`,
  Python: `-DDXI_EDITOR_PYTHON=...`.
- Use: `r = dxi.Renderer(hwnd, w, h)`, then `r.tick()`, `r.resize(w, h)`, `r.shutdown()`.
  Also input, objects, transforms, selection, gizmo settings. See
  `python/bindings/dxi_module.cpp`.
- Engine switches (`-nobreak`, ...) go in the `args` string, read once per process.
- `python/editor/`: PySide6 editor, dark Unreal-style layout. Viewport with tool and Show
  bar, Outliner over Details, Content Browser below. Theme in `theme.py`.
- Content Browser: square thumbnails of shapes, models (`.obj` catalog), materials and lights.
  Filter by category (tree, or Filters menu for a mix) and name. Double click or Enter adds
  them in front of the camera, dragging onto the viewport drops them on the surface under the
  cursor. A material is put on the selected object, or on the one it is dropped on.
  In the module: `r.spawn_object(dxi.SpawnMesh.Cube, at=(x, y))`,
  `r.spawn_light(dxi.LightType.Point)`, `r.catalog_models()`. `at` is a pixel of the view.
- Object tabs: double click an object (view or Outliner), or Open in Tab in Details. The tab
  has a CPU-rendered preview (numpy): drag orbits, Shift/middle pans, wheel zooms, F frames;
  Rotate Model turns the model in the preview. The tab's rotation and scale belong to the
  preview and do not touch the scene (From Scene / To Scene copy them). Also material picker
  and the texture of each slot (double click to enlarge). Module: `r.get_mesh(i)`,
  `r.object_material(i)`, `r.catalog_materials()`, `r.assign_material(i, m)`,
  `r.assign_material_at(m, (x, y))`.
- Outliner: objects and lights (type, intensity, position; tooltip has the rest). `+ Folder`
  or the context menu makes a folder, drag items onto it or use Move To, the arrow winds it
  up or down, F2 renames, Delete removes it. Folders are editor-side and last for the session.
  Delete on a selected object (Outliner, or the viewport) removes it from the scene, no undo,
  lights stay. Module: `r.light_info(i)`, `r.delete_objects([i, ...])` (waits for the GPU,
  later objects move up).
- Show menu: on/off switches for selection highlight, gizmo, tangent frame, origin axes.
- Show > Options...: window with one tab per Show entry (density, length, thickness, ...).
- In the module, an overlay draws only when it is on (`r.tangent_frame.enabled`,
  `r.axes.enabled`) **and** the object is flagged (`set_overlay_flags`). The editor flags
  every object for you.
- Same thread only. The ImGui overlay is off by default, it needs forwarded window messages.

## Assets

Textures are committed, meshes are not: the Visual Studio `.gitignore` `*.obj` rule swallows
Wavefront meshes along with MSVC object files.

```sh
download_assets.bat            # whatever is missing
download_assets.bat --force    # re-fetch
```

Needs `curl.exe` and `tar.exe`, both in System32 on Windows 10 1803 and later. Everything
lands in `DXI/models/<name>/`. A missing mesh is logged and skipped, not fatal. Sponza is 71
files and 50 MB fetched one at a time, because Khronos ships no per model download.

| Asset | Source | Licence |
| --- | --- | --- |
| Spot | [Keenan Crane's model repository](https://www.cs.cmu.edu/~kmcrane/Projects/ModelRepository/) | CC0 1.0 |
| Sponza | [Khronos glTF-Sample-Assets](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/Sponza) | CC-BY 3.0 |
| Surface materials | [Poly Haven](https://polyhaven.com/) | CC0 |

Assets are discovered on disk, not listed in code. A content folder holding
`<folder>_diff_1k.png` is a material; a `DXI/models` folder holding an `.obj` is a mesh.
Both show up in the panel's spawn pickers.

## Layout

```
DXI/
  CMakeLists.txt        globs sources, headers and shaders
  setup.bat             configure
  build.bat             build
  download_assets.bat   fetch meshes
  python/                `dxi` module source (bindings/) and PySide6 editor (editor/)
  DXI/                   built as the DXICore library. DXIApp is WinMain and Win32Proc
    WinMain.cpp, pch.h
    App/                D3D12Renderer, Win32Proc
    Core/               device, swap chain, depth buffer, frame context,
                        shader compiler, PSO, root signature builder
    Geometry/           vertex layouts, OBJ and glTF loaders
    Lights/             directional, point, area
    Material/           material, descriptor heap, texture upload, asset catalog
    Math/               transforms, constant buffer size aliases
    Objects/            camera, primitive, cube, plane, sphere, model
    Passes/             shadow, base, light, plus overlays (tangent frame, axes,
                        selection, transform gizmo)
    RenderTargets/      G-buffer, shadow atlas, cube map
    UI/                 ImGui debug panel
    Utility/            helpers, paths, command line, PIX events, shader registers
    shaders/            HLSL, plus SharedTypes.h. Compiled at startup, so these
                        sit in the project for browsing only
    Deprecated/         older forward renderer, kept for reference, not compiled
    models/             downloaded meshes, not in the repository
    sky/                panorama for image based lighting, currently unused
    <material folders>  committed textures, one per Poly Haven asset
```

`file(GLOB_RECURSE ... CONFIGURE_DEPENDS)` picks up any new `.cpp`, `.h` or `.hlsl` under
`DXI/`, so nothing is listed by hand. The globs re-run after MSBuild has loaded the project,
so **the first build after adding or deleting a file always fails and the second passes**.
`build.bat` retries once for this. See `.cursor/rules/cmake-file-registration.mdc`.

## Dependencies

Fetched at configure time into `build/_deps`. Nothing to install, no git needed.

| Dependency | Version | Purpose |
| --- | --- | --- |
| [DirectXShaderCompiler](https://github.com/microsoft/DirectXShaderCompiler) | v1.9.2602.24 | Compiles the HLSL at startup |
| [Dear ImGui](https://github.com/ocornut/imgui) | v1.90.9 | Debug panel |
| [cgltf](https://github.com/jkuhlmann/cgltf) | v1.15 | glTF 2.0 parsing |
| [pybind11](https://github.com/pybind/pybind11) | v2.13.6 | `dxi` Python module (Python 3.12) |
| [PySide6](https://pypi.org/project/PySide6-Essentials/) | 6.7+ | Editor, via pip, not fetched by CMake |

Needs Windows with the Windows SDK, CMake 3.26 or newer (the scripts will find the copy
Visual Studio ships), and a C++17 compiler. PIX is optional, see below.

## Build by hand

The batch files are thin wrappers around:

```sh
cmake -G "Visual Studio 17 2022" -A x64 -S . -B build
cmake --build build --config Debug          # or Release
```

| Target | What it is |
|---|---|
| `DXICore` | The engine as a static library (`build/lib/<config>`). No entry point. |
| `DXIApp` | The standalone exe: `WinMain` opens the window and runs the engine. No Python. |
| `DXIPython` | The engine as the `dxi` Python module, built with pybind11 from `python/bindings`. |
| `DXIEditor` | Builds nothing. Runs `python/editor/main.py` with `python/.venv`, after `DXIPython`. |

Output is `build/bin/<config>/DXIApp.exe`. Ninja works with
`-G Ninja -DCMAKE_BUILD_TYPE=Release`. `setup.bat` forwards extra arguments, so
`setup.bat -DUSE_PIX=OFF` works.

## PIX

Markers compile to nothing when `WinPixEventRuntime` is absent, so the build never depends
on it. See `DXI/Utility/PixEvents.h`.

| Option | Effect |
| --- | --- |
| `-DUSE_PIX=ON\|OFF` | Enable or disable the search. Default `ON`. |
| `-DWINPIX_VERSION=<version>` | Pin a NuGet version. Empty takes the latest. |
| `-DUSE_VCPKG=ON` | Expect PIX from a vcpkg toolchain. Default `OFF`. |

CMake tries a system install first (`pix.h` plus `WinPixEventRuntime.lib`, which covers
vcpkg), then the NuGet package into `build/nuget_packages/`, downloading `nuget.exe` to
`build/tools/nuget/` if it is not on PATH. Failing both is a warning, not an error. The
runtime DLL is copied next to the executable.

For CI, prefer vcpkg. There is no manifest here, so install into the triplet and pass the
toolchain:

```sh
vcpkg install winpixeventruntime:x64-windows
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake"
```

PIX itself, for capturing, is separate: `winget install --id Microsoft.Pix -e`.

## Troubleshooting

**Build fails right after adding or deleting a file.** Expected, build again. If a second
build still fails, run `setup.bat`. `C1083: Cannot open source file` is the same thing.

**Shaders fail to compile.** They are compiled at startup, so an HLSL error stops the app
launching rather than failing the build. `dxcompiler.dll` and `dxil.dll` must sit next to
the executable; CMake copies them and warns if it cannot find them.

**DXGI error about session 0.** Swap chains cannot be created from a non-interactive
session. Run from a normal desktop session.

**`import dxi` fails.** Wrong Python version or not built. Rebuild `DXIPython` and run
with the Python it reports at configure time (`Python module dxi: ...`).

**CMake warns PIX is unavailable.** Harmless. Use vcpkg to fix it, match the architecture,
or pass `-DUSE_PIX=OFF`.

**Textures or meshes missing.** `download_assets.bat --force`.

## Licence

`LICENSE` at the repository root. Dependencies and downloaded assets carry their own, above.
