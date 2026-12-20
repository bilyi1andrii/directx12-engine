# DirectX 12 Engine

A real-time renderer in C++23 on Direct3D 12, and a sandbox for rendering experiments. It is the successor of our
[Andrii's](https://github.com/bilyi1andrii/graphics_hw_bilyi), [Ira's](https://github.com/hhafiya/graphics-hw-kyrylova) engines, which it must match in features and beat in speed
and scaling.

## Authors

- Andrii ([bilyi1andrii](https://github.com/bilyi1andrii))
- Ira Kyrylova ([hhafiya](https://github.com/hhafiya))

## Structure

```
engine/core        window, input, timing, logging, error handling
engine/rhi         thin Direct3D 12 layer: device, queues, frames in flight, descriptors, memory, uploads, pipelines
engine/render      the renderer and the ImGui backend
engine/renderdata  plain CPU data the renderer draws from: render lists, handles, settings, mesh and texture data
engine/scene       objects, camera, camera paths, picking
engine/assets      model and texture loading, asset cache
engine/ui          editor UI and gizmo
shaders/           HLSL, compiled by DXC during the build
apps/sandbox       interactive test application
apps/bench         benchmark
apps/common        code shared by both apps
data/              small runtime files the apps always need
tests/             unit tests of the CPU code
```

Only `engine/rhi` and `engine/render` work with Direct3D 12 directly. Everything above them passes handles and plain
data.

## Features

- Direct3D 12 with the Agility SDK, Shader Model 6.6 bindless resources and one global root signature defined in HLSL
- Two frames in flight, GPU memory through D3D12MA, and deferred release of everything the GPU may still be using
- PBR (metallic/roughness) or Blinn-Phong lighting: a directional light plus point and spot lights that can be
  selected, moved and edited
- Normal maps; cut-out and transparent materials, the transparent ones sorted back to front
- HDR rendering with tonemapping (Reinhard, ACES, Uncharted 2) and exposure
- A skybox from six images
- Soft shadows from the directional light (a shadow map fitted to the scene, 3×3 filtered comparisons)
- Automatic batching by mesh and material, drawn either instanced or with one draw call per object
- Moving objects uploaded every frame, static objects uploaded once to GPU memory
- Models from glTF, OBJ and FBX files (Assimp), textures with generated mips (DirectXTex)
- Fly camera, mouse selection and an editor-style UI with a gizmo; Tab hides it
- GPU time of every frame and every render pass, from timestamp queries, shown live and written by the benchmark
- Loading models, images and sky folders by dropping them on the window
- The sandbox's scene, lights and sky saved to JSON on exit and restored at the next start
- A benchmark with a scripted camera that writes per-frame CPU and GPU timings to CSV
- Debug layer, GPU-based validation and DRED in Debug builds, plus smoke tests, unit tests and an AddressSanitizer build

## Showcase

### Shadows

Shadow map, 3×3 filtering.

<table>
  <tr>
    <td width="50%"><img src="https://github.com/user-attachments/assets/12e55d66-0893-42da-a249-fe86fc70dd8b" width="100%" alt="Shadows in the Assisi courtyard"></td>
    <td width="50%"><img src="https://github.com/user-attachments/assets/cc38ce9e-e00e-46a0-85d9-0aa16c345ce2" width="100%" alt="Shadows on the Assisi square"></td>
  </tr>
</table>

### Point and spot lights

Blinn-Phong.

<table>
  <tr>
    <td width="50%"><img src="https://github.com/user-attachments/assets/ea607f18-e3ed-43ef-9f68-0665b904fa28" width="100%" alt="Spot lights in an Assisi alley"></td>
    <td width="50%"><img src="https://github.com/user-attachments/assets/8bd4870b-bf2f-49b3-ab39-4979358b8c9b" width="100%" alt="Spot light behind the gate"></td>
  </tr>
</table>

### Transparency

<table>
  <tr>
    <td width="50%"><img src="https://github.com/user-attachments/assets/4ab0a65b-31f2-4fdc-9888-58e71b16633b" width="100%" alt="Ducks among lily pads"></td>
    <td width="50%"><img src="https://github.com/user-attachments/assets/46ccb3c9-2890-46c6-9bdc-cc33775ceeec" width="100%" alt="Transparent pond water"></td>
  </tr>
</table>

### PBR

Metallic/roughness materials.

<table>
  <tr>
    <td width="50%"><img src="https://github.com/user-attachments/assets/60a13ed8-c633-4d61-bb7f-3bdd3ab62b37" width="100%" alt="PBR spheres"></td>
    <td width="50%"><img src="https://github.com/user-attachments/assets/89e9ebce-fc0e-4a9c-aff0-fc8349e0b7cd" width="100%" alt="PBR materials in a scene"></td>
  </tr>
</table>

### Tonemapping

HDR, then Reinhard, ACES or Uncharted 2.

<table>
  <tr>
    <td width="50%"><img src="https://github.com/user-attachments/assets/e5bd077a-5963-4769-8295-9579da642651" width="100%" alt="Without tonemapping"></td>
    <td width="50%"><img src="https://github.com/user-attachments/assets/50d7e764-b40f-4530-aed7-a9b738d9f4b9" width="100%" alt="With ACES tonemapping"></td>
  </tr>
</table>

### Normal mapping

Off and on.

<table>
  <tr>
    <td width="50%"><img src="https://github.com/user-attachments/assets/a944f1f8-31ed-41da-bf6a-7e9e7459e1ec" width="100%" alt="Normal maps off"></td>
    <td width="50%"><img src="https://github.com/user-attachments/assets/4bcff2d9-0a5f-44a6-b61e-5f0c5689fc44" width="100%" alt="Normal maps on"></td>
  </tr>
</table>

### Editor UI

Panels for stats, settings and the selected object. Tab hides them.

<table>
  <tr>
    <td width="50%"><img src="https://github.com/user-attachments/assets/b9266d7b-86fd-46b1-804d-3e0f6d48f079" width="100%" alt="Sandbox with the editor panels"></td>
    <!-- <td width="50%"><img src="" width="100%" alt="The same view with the UI hidden"></td> -->
  </tr>
</table>

## Models
 
Models from Sketchfab, not included in the repository.
 
| Model | Author | License |
|---|---|---|
| [Tanabata evening - Kyoto inspired city scene](https://sketchfab.com/3d-models/tanabata-evening-kyoto-inspired-city-scene-04dc9402b74d43ef86c4795311c0e4bb) | [Mathias Tossens](https://sketchfab.com/mathiastossens) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| [Assisi - City Scene Assignment](https://sketchfab.com/3d-models/assisi-city-scene-assignment-8b3dc82bc269464e8a9632b8094d538d) | [Nioma van der Steen](https://sketchfab.com/fromthestone) | [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/) |
| [Duck-Duck](https://sketchfab.com/3d-models/duck-duck-98604d4f895b4fc79d880dd427bf3a01) | [td991](https://sketchfab.com/td991) | [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/) |
| [Overgrown Puddled Cobblestone - PBR Seamless](https://sketchfab.com/3d-models/overgrown-puddled-cobblestone-pbr-seamless-db6833bdeff74612b1b8be4b5036fe8f) | [-Arthur-](https://sketchfab.com/.arthur) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| [Stone Castle Wall Material 02](https://sketchfab.com/3d-models/stone-castle-wall-material-02-480a32484a944ef4acd39d86a6277190) | [chrisg4919](https://sketchfab.com/chrisg4919) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
| [Seoul City \| Gameready \| Render \| Blender \| PBR](https://sketchfab.com/3d-models/seoul-city-gameready-render-blender-pbr-437c621c016c4f15a68b106ba2c4db87) | [abhayexe](https://sketchfab.com/abhayexe) | [Sketchfab Standard](https://sketchfab.com/licenses) |

## How to run

You need:

- Windows 10 or 11, x64, and a GPU with resource binding tier 3 and Shader Model 6.6
- Visual Studio 2022 or 2026 with the **Desktop development with C++** workload (MSVC, Windows SDK, CMake, Ninja)
- vcpkg, with the `VCPKG_ROOT` environment variable pointing to it (Visual Studio's copy is in `<VS install>\VC\vcpkg`)

Run these from a **Developer PowerShell for VS**, or any shell where `vcvars64.bat` has been run. Dependencies are
installed on the first configure, which takes several minutes.

```powershell
cmake --preset x64-release
cmake --build --preset x64-release
.\build\x64-release\bin\sandbox.exe
```

Any editor or IDE that reads `CMakePresets.json` works too, as long as it runs inside the MSVC environment.

| Preset | Use |
|---|---|
| `x64-debug` | Development: debug layer on, log in the terminal |
| `x64-release` | Normal use and benchmark numbers; no console |
| `x64-relwithdebinfo` | Profiling: optimized, with symbols and a console |
| `x64-asan`, `x64-analyze` | Checks: AddressSanitizer, MSVC static analysis |

To run the unit and smoke tests, use `ctest --preset x64-debug` after a build. The screen flashes briefly while the
smoke tests toggle fullscreen.

### Sandbox

The sandbox shows a grid of textured cubes, a few cubes you can select and move, and the models from the `assets/` folder in a row (one folder per model, for example `assets/fantasy_town/scene.gltf`). Without any models, there is a
spinning cube in the middle. Behind the grid, a wall of spheres shows the PBR materials from smooth to rough and from
plastic to metal. While it runs, you can drop a model, an image or a folder on the window: a model stands where you
drop it, an image becomes the grid's texture (dynamic grid only), and a folder with the six faces of a cubemap
(`px`, `nx`, `py`, `ny`, `pz`, `nz`; PNG, JPG, TGA, DDS, …) becomes the sky.

Two point lights and two spot lights shine on the scene, each shown as a small sphere in its colour. Click a sphere
to select its light, move it with the gizmo, and turn a spot light with the gizmo's rotate mode.

The panels show stats and edit the renderer, the lights and the selected object. Tab hides them.

The scene, the lights and the sky are saved to `saves/sandbox.json` when the window closes and restored at the next
start.

| Option | Effect |
|---|---|
| `--model PATH` | Show this model instead of everything in `assets/`; the scene is neither loaded nor saved |
| `--texture PATH` | Use this image on the grid |
| `--sky FOLDER` | Use the six cubemap faces in this folder as the sky |
| `--count N` | Cubes in the grid, rounded up to a square (default: the saved scene's, else 400) |
| `--grid static\|dynamic` | Upload the grid once, or every frame (default: the saved scene's, else `dynamic`) |
| `--smoke-test N` | Render N frames, then exit with the test result; the scene is neither loaded nor saved |

| Control | Action |
|---|---|
| Right mouse button + mouse | Look around |
| Right mouse button + W / A / S / D | Fly forward / left / back / right |
| Right mouse button + Space / Left Shift | Fly up / down |
| Right mouse button + mouse wheel | Fly faster / slower |
| Left mouse button | Select an object or a light's sphere; a click on empty space clears the selection |
| W / E / R | Gizmo mode for the selected object: move / rotate / scale |
| Backspace | Delete the selected object |
| Tab | Hide or show the UI |
| I | Switch between the instanced and the non-instanced draw path |
| V | Toggle vsync |
| F11 or Alt+Enter | Toggle borderless fullscreen |
| Esc | Quit |

### Benchmark

`bench.exe` measures how the engine scales with the number of objects. It draws a square grid of copies of one model
while a scripted camera flies around it, lit by a fixed set of lights (one directional, two point, two spot), in
borderless fullscreen with vsync off, and closes by itself. Use the
`x64-release` build: the others are too slow for their numbers to mean anything.

```powershell
.\build\x64-release\bin\bench.exe --grid static --count 50000
.\build\x64-release\bin\bench.exe --model assets\fantasy_town\scene.gltf --count 100
```

| Option | Effect |
|---|---|
| `--model FILE` | Draw copies of this model, needs `--count` (default: a cube) |
| `--count N` | Copies in the grid, rounded up to a square (default 50000 for the cube) |
| `--grid static\|dynamic` | Upload the grid once, or every frame (default `dynamic`) |
| `--instanced 1\|0` | One draw per batch (default), or one draw per object |
| `--frames N`, `--warmup N` | Measured frames (default 1000) and frames before measuring (default 200) |
| `--out DIR` | Results folder (default `results`) |

Each run writes to `<out>/dx12/<name>/<date-time>/`, where `<name>` is `cube` or the model's folder and file name.
`frames.csv` holds the CPU times of every frame, the GPU time of the frame and of each render pass
(`gpu_total_ms`, `gpu_opaque_ms`, ...), and `run.txt` holds the settings, the size of the scene, the lights, the GPU,
the driver and the medians. Pressing Esc stops the run and writes nothing.

## Next Steps

- Performance comparison with the DX11 engine
- Extensions: deferred rendering, stylized post-processing

