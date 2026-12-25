# Game template

The smallest game made with the engine: a window and a square moved with the arrows or WASD (Escape closes it). To start a game:

1. Copy this folder wherever you want and rename `MyGame` (in `CMakeLists.txt`, `src/` and `main.cpp`).
2. Configure with the path of the engine, build and run:

   ```bash
   cmake -S . -B build -G "Ninja Multi-Config" -DAK_ENGINE_DIR=/path/to/Project_AK
   cmake --build build --config Debug --target MyGame
   ./build/Debug/MyGame          # Windows: build\Debug\MyGame.exe
   ```

| File | What it is |
| --- | --- |
| `src/main.cpp` | Window title and size, folder of the player's files, and the engine's life cycle |
| `src/MyGame.*` | The game (`ENG::GameLayer`): adds the scenes and passes the frame to the current one |
| `src/MainScene.*` | The first scene (`ENG::Scene`) |

Optional folders, copied next to the executable if they exist **when CMake configures**: `assets/` (images, fonts, maps, sounds), `shaders/` (the game's own) and `config/` (`actions.json`: keys, read with `ENG::Services::Actions().LoadDefinitions()`).

New `.cpp` files go in the `add_executable()` list. For something more complete, see [`example/`](../example): platformer, menus, dialogs, physics and a Tiled map.
