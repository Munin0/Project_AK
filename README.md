# Project_AK

**Alpha 0.14b**

A 2D game engine built from scratch in **C++20**, with **OpenGL 4.6 Core (DSA)** rendering and window, input and audio through **SDL3**.

The goal isn't a one-off game, but a **reusable 2D engine that is understood end to end**: render pipeline, object/component system, scenes, maps, UI, assets and everything needed to build more than one game on the same foundation. `example/` is the sample game that lives on top of the engine and is used to try every feature out; [`template/`](./template) is the starting point for a new one.

The main systems are in place. **v1** is closed by the engine features any 2D game needs, not by a sample game; what is left is in [Where it's headed](#where-its-headed).

---

## Current state

### Rendering
- **Batched renderer** (`Batch`): quads, circles, triangles, lines, polygons and textured sprites go into one dynamic VAO/VBO/EBO and are drawn with one call per flush. Vertices are built in CPU arrays and uploaded with `glNamedBufferSubData`. View/projection, time and screen size live in a `std140` UBO; samplers are bound with `layout(binding=N)` in the shaders. Up to 16 texture slots plus a reserved `TextureArray` unit for atlas sprites. A per-object `IMaterial` can override the default shader (set per draw, so it never leaks to the next object or to tile maps), and a per-vertex effect mode drives shader effects.
- **Draw order** (`RenderEntry`): objects are sorted by layer, then render space, then shader. The queue is cached and rebuilt when objects are added or removed or one of those values changes. Layer convention in `Render/Layers.hpp` (ground, collision, world, player, top, fx, UI). A layer can be ordered by Y instead (`LayerSort::Y`, depth in top-down games), tiles included (`RenderLayers`).
- **Sprite transform**: rotation, scale and mirroring around a pivot (`SpriteTransform`).
- **World and screen space** (`RenderSpace`): each object is drawn either with the camera (`World`) or fixed on screen (`Screen`: HUD, menus), in the same scene.
- **UI canvas**: `Screen` objects are laid out on a fixed reference resolution (`"canvas"` in `config/eng.json`, 1920x1080 by default) that is scaled uniformly and centered in the window, so the UI keeps its place when the window is resized or leaves fullscreen. The world camera follows the real window size.
- **Clipping**: `Batch::PushClipRect`/`PopClipRect` (a stack of `glScissor` rectangles in world or canvas units), used by UI panels.
- **Static geometry** (`Mesh`): thousands of shapes that never change (terrain, a city) sent once to the GPU and drawn with one call.
- **2D lights** (`Lighting`, `Light`, `ILight`): an ambient color plus round lights and cones, with a glow that is seen over black. A scene lights its world before drawing the UI; an object can carry its own light, saved with it. No shadows yet.
- **Offscreen game view**: `Render::SetGameView` draws the frame into a texture instead of the window; cameras, canvas, clipping and the mouse follow the view, so scenes don't change (used by the debug UI editor mode).
- **Camera** (`Camera2D`): position, zoom, rotation, `ScreenToWorld`, `Follow` with a dead zone (`SetDeadZone`) and limits (`SetClamp`, usually `SceneMap::GetBounds()`). A scene has a main camera and can switch to others.
- **Text**: fonts baked with `stb_truetype` (`BakerFont`) and drawn through the batcher by `TextAPI`. Text is **UTF-8** (accents, ñ, ¿¡), decoded to codepoints (`Text/Utf8.hpp`), with several lines (`\n`) in drawing, measuring and widget alignment.

### Objects and components
- **`Object`**: base entity with `Update`/`Draw`, a transform, a layer, a render space and a visibility flag (hidden objects keep updating but are not drawn).
- **Components** in a type-safe `ComponentStorage` (`std::type_index`): `ITransform`, `ISprite`, `IAnimator`, `IBoundingBox`, `ICircleBox`, `IRigidBody`, `IColor`, `IMaterial`, `IText`. Games add their own by deriving from `IComponent`.
- **`ObjectPool`**: dense array + sparse map with `ObjectID` handles, O(1) add/remove (swap-and-pop). Adds and removes are deferred to fixed points of the frame, so they are safe from any callback; objects get `OnStart`, `UpdateFixed` and `OnDestroy`. Game code keeps `ObjectID`s, not raw pointers.
- **Pool systems** (`Object/PoolSystems.hpp`): free functions that run a pool: `UpdateObjects`, `UpdateObjectsFixed`, `DispatchPointer` (mouse, top layer first) and `RenderObjects` (all, or a layer range).
- **Serialization**: `Object::Save`/`Load` round-trip through `ObjectState`, covering every native component. Game components are registered with `ComponentSerializers::Register<T>("key")` (the engine never names them); runtime-only ones are marked with `Ignore<T>()`. `WorldSaver` writes the result as CBOR.

### Scenes
- **`Scene`** is only the interface (`Init`/`Destroy`/`Inputs`/`Update`/`UpdateFixed`/`Render`) plus its pool, event queue, main camera and ID. Everything else is composed by the scene that needs it.
- **`ScenesManager`**: scenes keyed by ID, with deferred changes. An unknown ID is reported and ignored; the current scene is only destroyed when the change succeeds. Scenes can also be removed for good (`DestroyScene`).
- **Transitions** (`SceneTransition`): the change happens while the screen is covered; the engine brings a fade, games register their own by name.
- **Assets per scene**: what a scene loads as its owner is released when it is left (`AssetsManager::ReleaseOwner`).
- **Events** (`EventQueue`, one per scene): plain structs published during the frame and delivered once after `Update`; `Subscribe` returns an RAII `Subscription`.

### Maps
- **Importer pipeline**: the engine never knows Tiled. `IMP::TiledLoader` (`src/Importers/`) turns Tiled JSON into a format-neutral `ENG::MapData`.
- **`SceneMap`**: builds the drawable `TileMap`s (orthogonal and isometric, UVs resolved once) and a `CollisionGrid` from `MapData`. What each layer means is data, not code: a `MapLayerRules` table keyed by the layer's Tiled class or name, with per-layer overrides.
- Tile layers and objects are interleaved by layer range (background tiles, objects, foreground tiles, UI).
- A tile bigger than the grid cell keeps its bottom-left corner on the cell's, like in Tiled.
- Isometric maps are drawn, but they are out of the engine's scope for now: physics only supports orthogonal ones.

### Input and UI
- **Actions** (`InputActions`): the game asks for actions, not keys. Keys come from the engine prefab, then `config/actions.json`, then what the player rebinds (`input.json` in the user folder).
- **`PollEvent`**: keyboard, mouse (buttons, wheel) and Press/Down/Release queries per frame. Input that the debug UI takes is hidden from the game.
  - **Click consumption**: an object that takes a click claims it until release, so objects below and the world don't see it.
  - **Text input**: SDL-composed UTF-8 text (keyboard layout, accents), editing keys with OS repeat and modifiers; the keyboard is captured while typing.
- **Widgets** (`GUI/`), living in the scene pool like any object. All derive from `Widget`: one rectangle (click area = what is drawn), states (normal, hover, pressed, focused, disabled), a `WidgetStyle` (colors per state or an atlas texture) and automatic re-layout when they move or resize:
  - `Button`: detects and consumes its own click, runs a callback.
  - `TextBox`: focus, placeholder, caret with ←/→/Home/End, Backspace/Delete by character, Ctrl+A select all, horizontal scroll, max length, submit callback on Enter.
  - `Label`: text with alignment (kept when it moves or the text changes), word wrap (`SetWrap`) and a letter-by-letter reveal (`TextReveal`).
  - `Checkbox`: box with a check mark and a label, change callback.
  - `Slider`: horizontal, range and step, keeps dragging outside the widget, change callback.
  - `Table`: rows and columns with colors per cell, a selected row and optional sorting by the headers.
  - `Panel`: owns child widgets (found by name), padding, clips them to its area, hides/disables them with it, and takes the clicks on its empty area.
- **Layout**: `Widget::SetAnchor` places a widget against its parent panel or, for screen widgets, against the real window edges (outside the 16:9 canvas too), and keeps it there on every resize.
- **Overlapping widgets**: the pointer is dispatched top layer first, and only the top widget under the mouse shows hover or gets the click.

### Physics
- **`PhysicsWorld`**: moves every object with an `IRigidBody` in the fixed step (static, kinematic and dynamic bodies; gravity, drag, friction, bounce), against the `CollisionGrid` of the map and against other bodies by mass.
- **Triggers** and category/mask filters; contacts are published as `TriggerEnter`/`TriggerExit`/`CollisionEnter`/`CollisionExit`.
- Free collision functions (`Physics/Collision.hpp`): AABB, circle, point/rectangle, and object vs. `CollisionGrid`.

### Services and utilities
- **Service locator** (`Services`): `AssetsManager` (images into a GPU `TextureArray` + atlas JSON with animations and tiles), `FontManager`, `ShaderManager`, `ScenesManager`, `MusicManager` and `SFXManager` (SDL3_mixer, pooled overlapping effects, a master volume each kept in the player's `eng.json`), `ClockManager` (delta time clamped to 0.05 s, fixed 1/60 s step with interpolation alpha, total time, FPS, CPU time of the frame; game pause and time scale with a separate real-time clock for the UI; timers and tweens with easing curves), `CSVManager` (rapidcsv; used for dialog texts, one column per language), `WorldSaver`.
- **Application layer** (`GameLayer`): the only seam between the engine and a game.
- **Utilities**: `Vector2`, `Log` (`LOG_INFO`/`LOG_DEBUG`/`LOG_ERROR`/`LOG_FATAL`, with an in-memory history; Release builds have no log and, on Windows, no console window), `CrashReport` (a fatal error opens a window with its description and leaves a report in `crash/` in the user folder, in every build type), `Path` (everything relative to the executable), interpolation, Bézier.
- **Error policy**: loaders don't throw; a recoverable failure returns `bool`/`std::optional` and is logged where it happens, and only unrecoverable ones (no window, no default shader) are fatal.

### Debug tools
- **Debug UI** (Dear ImGui, docking), only in Debug and RelWithDebInfo builds (`ENABLE_DEBUG_UI`); Release builds none of it.
  - **F1**: panels over the game. **F2**: editor mode, Unity-like: the game in a "Game" panel in the middle, panels around it. Each mode keeps its own layout (`imgui.ini` in the user folder); *View → Reset layout* restores it.
  - **Performance**: FPS, frame-time and CPU-time graphs, fixed steps, time controls (scale, game pause, freeze, step one fixed step; also Freeze/Step in the menu bar) and the running timers, draw calls / vertices / triangles of the batch.
  - **Scene**: change or restart scenes, the pool of the current scene with a name filter.
  - **Inspector**: edit the selected object (position, layer, space, visibility, native components, widget state and anchor, panel children, game components through their JSON).
  - **Debug draw**: collision grid, bounding boxes, widget and clip rectangles, the selected object, per-layer visibility, and the cameras (list, view through one, edit it, draw its view, dead zone and limits).
  - **Resources**: texture array layers and atlas regions, textures, and shader hot reload.
  - **Console**: the log messages with level and text filters.

### Sample game (`example/`)
- **MainMenu**: title, name `TextBox`, "Jugar", "Opciones" and "Salir" buttons; an options panel (fullscreen checkbox, music and effects volume sliders, key rebinding) and a version label anchored to the window corner.
- **GameScene**: a side-view platformer on an orthogonal Tiled map: run and jump (`System_Platformer`), crates to push, coins (triggers and events), a camera with a dead zone and limits, a dialog box (E) fed from `example/assets/Dialogs/dialog.csv`, pause (P), slow motion (T) and day / night (L), with a torch and coins that shine.
- **TopDownScene**: test of the draw order by Y; it is opened from the debug UI (F1, Scene panel).
- `example/assets/` only holds what these scenes use.

---

## Where it's headed

Left for **v1**:

- Gamepad support, postponed: the `PollEvent` gamepad queries are still stubs that return `false`; it will be another kind of `InputBinding`.

After v1, in no particular order:

- Shadows of the 2D lights, and using the curves (`Bezier`) from Tiled polylines, for collisions and to find the nearest point.
- Own map, sprite and animation editors; triggers placed as map data.
- A versioned save format, stable save keys and resource handles.
- Clipboard and mouse selection in `TextBox`, particles, fonts with more character ranges.
- The engine as a shared library on Windows (it already works on Linux with `AK_ENGINE_SHARED`).

---

## Tech stack

| Component | Technology |
|---|---|
| Language | C++20 |
| Rendering | OpenGL 4.6 Core (DSA), GLSL 4.60 |
| Window / Input / Platform | SDL3 (fetched via `FetchContent`) |
| Audio | SDL3_mixer (fetched via `FetchContent`) |
| GL loading | GLAD (vendored in `external/glad`) |
| Images / fonts | stb_image, stb_image_write, stb_truetype |
| Data | rapidcsv |
| Math | GLM (fetched via `FetchContent`) |
| JSON / CBOR | nlohmann_json (fetched via `FetchContent`) |
| Maps | Tiled (JSON export), read by `IMP::TiledLoader` |
| Tests | doctest (fetched via `FetchContent`) |
| Debug UI | Dear ImGui `v1.93.1-docking` (fetched via `FetchContent`; Debug / RelWithDebInfo only) |
| Build system | CMake 3.25+ (Ninja Multi-Config) |

---

## Repository structure

```
Project_AK/
├── src/
│   ├── Engine/          # The engine.
│   │   ├── Component/   # Components, ComponentStorage, ComponentSerializers.
│   │   ├── Debug/       # Debug UI (Dear ImGui, F1 / F2) and DebugView (what the frame drew).
│   │   ├── Events/      # EventQueue.
│   │   ├── GUI/         # Widget (base), Button, Label, TextBox, Checkbox, Slider, Panel, Table, TextReveal.
│   │   ├── Inputs/      # PollEvent, InputActions, ActionPrefab, ButtonSet, Mouse.
│   │   ├── Layer/       # GameLayer, Scene (base interfaces) and SceneTransition.
│   │   ├── Map/         # MapData, SceneMap, TileMap, CollisionGrid, MapLayerRules.
│   │   ├── Object/      # Object, ObjectPool, PoolSystems.
│   │   ├── Physics/     # PhysicsWorld, its events and collision functions.
│   │   ├── Render/      # Render, Batch, Camera2D, shaders, images, atlases, layers, RenderLayers, lights.
│   │   ├── Services/    # Service locator, managers, timers and WorldSaver.
│   │   ├── Text/        # Font, BakerFont (font baking), TextAPI, line wrap, UTF-8 helpers.
│   │   └── Utils/       # Vector2, Log, Path, Config, easing, interpolation, Bézier.
│   └── Importers/       # Format importers outside the engine (Tiled). Optional.
├── shaders/gl/          # The engine's default shader (mandatory).
├── external/            # Vendored code: glad (OpenGL loader), stb, rapidcsv.
├── cmake/               # AKTargets.cmake: ak_setup_game() and ak_setup_target().
├── example/             # Sample game, Project_AK.
│   ├── src/Main/        # Entry point (main.cpp): reads config, runs the Engine with the Game.
│   ├── src/Game/        # Game (GameLayer), Scenes, Components, Objects, Events, Input, Map, Dialog, Systems, Transitions.
│   ├── assets/          # Atlas/, Font/, Map/ (Tiled), Dialogs/ (CSV).
│   ├── shaders/         # The game's own shaders.
│   └── config/          # Game defaults (read-only): eng.json (title, app folder names, size, canvas, fullscreen, audio), actions.json (keys).
├── template/            # The smallest game: copy it to start yours.
├── tests/               # Unit tests (doctest).
├── CMakeLists.txt       # Root CMake: options, dependencies (FetchContent), engine targets.
├── CHANGELOG.md         # Version history.
└── runner.sh            # Configure (if needed), build a config (default Debug) and run the sample game, logging to logs/.
```

---

## Building

### Requirements

- CMake 3.25 or higher
- Ninja
- A C++20 compiler
- A GPU driver with OpenGL 4.6

SDL3, SDL3_mixer, GLM, nlohmann_json and Dear ImGui are downloaded and built automatically via `FetchContent` (ImGui only with `ENABLE_DEBUG_UI=ON`, the default).

Per platform:

- **Linux**: GCC or Clang, plus the X11/Wayland development headers SDL3 needs. On Debian/Ubuntu:
  ```bash
  sudo apt-get install build-essential cmake ninja-build \
    libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxtst-dev \
    libwayland-dev libxkbcommon-dev libdrm-dev libgbm-dev \
    libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev \
    libasound2-dev libpulse-dev libdbus-1-dev libibus-1.0-dev libudev-dev
  ```
- **Windows**: MSVC (Visual Studio or Build Tools with "Desktop development with C++"), CMake and Ninja. The MSVC runtime is linked statically, so the `.exe` doesn't need the VC++ Redistributable.
- **macOS**: not supported for now: macOS's OpenGL stops at 4.1 Core and the engine uses 4.6 DSA.

### Steps

The build is multi-config: always pass `--config Debug|Release|RelWithDebInfo`.

```bash
mkdir build && cd build
cmake -G "Ninja Multi-Config" ..
cd ..
cmake --build build --config Debug --target Project_AK
./build/Debug/Project_AK          # Windows: build\Debug\Project_AK.exe
```

Or use the script (Linux, macOS, or Git Bash on Windows), which configures if needed, builds the given config (Debug by default, case-insensitive), runs the game and saves the output in `logs/run_<Config>_<timestamp>.log`:

```bash
./runner.sh            # Debug
./runner.sh release    # or Release / RelWithDebInfo
```

Notes:
- **Debug builds use ASan/UBSan** (`ENABLE_SANITIZERS=ON`). They are slower: judge smoothness and performance in Release or RelWithDebInfo.
- **Debug UI**: F1 / F2 in Debug and RelWithDebInfo; configure with `-DENABLE_DEBUG_UI=OFF` to leave it out.
- `ak_setup_game()` copies the engine's `shaders/` and the game's `assets/`, `shaders/` and `config/` (those that exist) next to the executable; paths are resolved relative to it. Nothing is written there: the player's files (`eng.json` with window/fullscreen/audio, `input.json`, `imgui.ini`, `saves/`, `crash/`) go to the user folder from `SDL_GetPrefPath("AKEngine", "Project_AK")` (Linux `~/.local/share/AKEngine/Project_AK/`, Windows `%APPDATA%\AKEngine\Project_AK\`). A `portable.txt` next to the executable keeps them in `userdata/` beside it instead.
- **Tests** (the parts that need no window): `cmake --build build --config Debug --target AKTests`, then `ctest --test-dir build -C Debug --output-on-failure`.
- Sources are listed explicitly in each folder's `CMakeLists.txt` (no `GLOB`): add a new `.cpp` there; configuring warns about any `.cpp` no target lists.
- CI (GitHub Actions) builds the game and the tests and runs them on Ubuntu (GCC Debug with sanitizers, Clang Release; warnings as errors) and Windows (MSVC Release).

### Making your own game

Copy [`template/`](./template) and follow its README: it is a separate CMake project that adds the engine with `add_subdirectory()` (only the engine: no sample game and no tests), so your game never touches `src/Engine`. The essential part:

```cmake
add_subdirectory(/path/to/Project_AK engine)
add_executable(MyGame src/main.cpp)
ak_setup_game(MyGame)
```

CMake options: `AK_BUILD_EXAMPLE`, `AK_BUILD_TESTS` and `ENABLE_SANITIZERS` (ON when this folder is the main project, OFF when a game adds it), `AK_BUILD_TEMPLATE` (OFF; the CI turns it on), `ENABLE_DEBUG_UI`, `AK_WARNINGS_AS_ERRORS`, `AK_ENGINE_SHARED`.

---

## License

This project is licensed under the MIT License. See the [LICENSE](./LICENSE) file for details. Third-party notices are in [THIRD_PARTY_NOTICES.md](./THIRD_PARTY_NOTICES.md).
