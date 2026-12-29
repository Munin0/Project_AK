# Project_AK — Engine Changelog

Compact record of engine changes and versions.

`Version.. | feature, bug, change > Descripción`

---

## Alpha 0.14b

`Alpha 0.14b | feature > Mesh::AddCircle() with a color for the edge: a gradient from the center, for a glow.`

## Alpha 0.14

`Alpha 0.14 | feature > ENG::Mesh (Render/Geometry/): shapes that never change (a terrain, a city), sent once to the GPU and drawn with one call. Rectangles, lines, circles, polygons and strips, in the order they are added, with the camera and the clip of the batch.`

`Alpha 0.14 | change > Batch::Prepare() sets what a draw call needs (program, camera, clip, textures), shared by Flush() and the new DrawMesh().`

## Alpha 0.13

`Alpha 0.13 | feature > 2D lights (Render/Light/): ENG::Light is a round light or a cone (color, radius, intensity, falloff, glow). A scene owns an ENG::Lighting with its ambient color and its lights, and Render() lights what is already drawn, so the UI drawn after it is not darkened. GetLightAt(point) tells the game how much light there is. There are no shadows yet.`

`Alpha 0.13 | feature > ENG::ILight: a light that goes with an object, saved with it, and ENG::CollectLights(pool, lighting) to add them all.`

`Alpha 0.13 | feature > ENG::LightRenderer (owned by Render): a half-resolution light map, created with the first light, so a game without lights does not pay for it. New shaders gl/light and gl/lightmap.`

`Alpha 0.13 | change > Batch::Flush() is public and Render::BindTarget() is new, for code that makes its own OpenGL calls in the middle of a frame.`

`Alpha 0.13 | feature > Debug UI: overlay with the outline of the lights, a switch to see the scene without them, and ILight in the Inspector. Sample game: day / night (L) in GameScene.`

## Alpha 0.12

`Alpha 0.12 | feature > ENG::Tooltip (GUI/Tooltip.hpp): a box with the help text of the widget under the mouse, once it has been over it for a while, moving or not (SetDelay, 1 s of real time by default). One in the pool of the scene is enough for all its widgets, the children of panels and the disabled ones included. It wraps the text (SetMaxWidth), always fits in the window, never takes the pointer and closes when the mouse leaves the widget or a button is pressed. SetEnabled(false) turns it off.`

`Alpha 0.12 | feature > Widget::SetTooltip(text): the help of any widget; a Panel gives its own to the children that have none, and a Table has one per column (TableColumn::m_tooltip) and per row (TableRow::m_tooltip). A widget drawn in parts can override FindTooltip(point). ENG::FindTooltip(pool, point) finds the one on top: what is under a dialog has none.`

`Alpha 0.12 | feature > LAYER_TOOLTIP (254), over every dialog. The options of the sample game use the new help.`

`Alpha 0.12 | feature > Table::SetGridColors(rows, columns): lines under each row and between the columns. Without it a table has none, as before.`

## Alpha 0.11

`Alpha 0.11 | feature > ENG::Bezier is a finished path, open or closed: Bezier::FromPoints(points, closed) makes a smooth curve through all the points (centripetal Catmull-Rom), with GetLength(), GetPoint(distance) and GetDirection(distance) by real distance (constant speed), GetSide(offset, count) for the edges and Draw(width, color). Interpolation has QuadraticTangent and CubicTangent.`

`Alpha 0.11 | feature > ENG::Table (GUI/Table.hpp): columns by share of the width, text and background color per cell, a selected row kept by its id when the rows change, optional sorting by the headers (numbers as numbers). It does not scroll: use as many rows as fit.`

`Alpha 0.11 | feature > ak_setup_game(target [folder]): optional folder where the game has its assets/, shaders/ and config/, for games whose CMakeLists.txt is not next to them.`

## Alpha 0.10d

`Alpha 0.10d | fix > Windows build: TestTextReveal.cpp includes <ostream>, which MSVC needs to print the string_view of a CHECK.`

## Alpha 0.10c

`Alpha 0.10c | feature > Fatal errors are shown to the player in every build type (ENG::CrashReport, Engine/Utils/CrashReport.hpp): LOG_FATAL and the exceptions nobody catches write a report to <UserPath>/crash/crash_<date>_<time>.txt (error, place, last 50 log messages; in Release only the error) and open a window with the error; the program closes when it is accepted. Before, a Release game that could not start closed without a word. CrashReport::GetTexts() sets the texts of the window (the sample game has them in Spanish).`

`Alpha 0.10c | change > The LOG_FATAL messages of the start (window, OpenGL 4.6, audio, default shader) say what the player can do, and are now in the Release executable. The other LOG_* macros still do nothing there.`

`Alpha 0.10c | feature > Tests for TiledLoader, CollisionGrid, TextReveal, Interpolation, CSVManager and CrashReport (76 test cases).`

## Alpha 0.10b

`Alpha 0.10b | fix > ComponentSerializers: a to_json that throws no longer leaves Object::Save() (it could close the game); it is logged, that component is left out of the save and the others are saved, as loading already did. Tests of the error cases in TestSerializers.cpp (wrong data, unregistered key, repeated key or type).`

`Alpha 0.10b | fix > Object::Load keeps the data of components that nobody registered (a forgotten Register, a save of a newer version of the game) and Object::Save writes it back as it came; before, the next save lost it. The format does not change.`

`Alpha 0.10b | fix > Sample game: the IStats values are int instead of uint8_t, so a value over 255 is loaded as it is (300 became 44). Saves are the same.`

## Alpha 0.10

`Alpha 0.10 | change > The sample game is out of the engine's folders: src/Game, src/Main, assets, config and shaders/mono.* are now in example/ (src/Game, src/Main, assets, config, shaders). src/ only has the Engine and the Importers. The executable is still build/<Config>/Project_AK.`

`Alpha 0.10 | feature > template/: the smallest game made with the engine (a window and a square that moves), a CMake project of its own to copy; the CI builds it.`

`Alpha 0.10 | feature > The engine can be added to another CMake project with add_subdirectory(): it then builds only the engine (AK_BUILD_EXAMPLE, AK_BUILD_TESTS and ENABLE_SANITIZERS are OFF unless it is the main project). ak_setup_game(target) (cmake/AKTargets.cmake) links the engine and copies its shaders and the game's assets/, shaders/ and config/ next to the executable; none of the game's folders is mandatory (before, the build failed without them).`

`Alpha 0.10 | change > Third-party code in one place: stb and rapidcsv moved from src/Engine/Extern to external/ ("stb/stb_image.h", "rapidcsv/rapidcsv.h"). BakerFont and LanguageRanges moved from Engine/Modules to Engine/Text/Font.`

## Alpha 0.09f

`Alpha 0.09f | feature > Label::SetWrap(true): the text is cut in lines between words to fit the width of the label (minus the x of SetOffset on both sides); a word wider than the label is cut by characters. Works with every alignment and with StartReveal (each word appears on its final line), and is recomputed when the size, text or font change. Off by default. Built on ENG::WrapText / JoinLines (LineWrap.hpp, no GL) and TextAPI::WrapLines; tests in TestLineWrap.cpp. The sample dialog box uses it.`

`Alpha 0.09f | change > Release has no log and no console: the LOG_* macros do nothing there (AK_ENABLE_LOG, defined by CMake only in Debug and RelWithDebInfo) and their messages are not in the executable; LOG_FATAL writes nothing but still closes the program. On Windows the Release game is a GUI program (WIN32_EXECUTABLE), so no console window opens.`

`Alpha 0.09f | fix > Logger: INFO and DEBUG messages are flushed one by one, so through a pipe or to a file (runner.sh uses tee) they are seen at once instead of in blocks, and are not lost if the game crashes.`

## Alpha 0.09e

`Alpha 0.09e | change > assets/ only holds what the sample scenes use (Platformer atlas and map, dialog.csv, CabinItalic); unused images, icons, music, sounds and fonts were removed. Game no longer loads the Cabin and PottaOne fonts, which nothing drew.`

`Alpha 0.09e | change > README and THIRD_PARTY_NOTICES up to date (rapidcsv, stb, doctest and the Cabin font added; fast-cpp-csv-parser, not used, removed). Comments fixed: nobody calls Destroy() on Render, TextAPI and Path; input.json is in the user folder.`

`Alpha 0.09e | change > commands.cmd is no longer in the repository (runner.sh does the same).`

## Alpha 0.09d

`Alpha 0.09d | feature > Camera2D::SetClamp(rect): the visible area (GetRectCamera, so zoom and rotation count) stays inside a rectangle of the world; applied after Follow, SetPosition, Move, SetZoom, SetRotation and Resize. An axis where the view does not fit is left as given; an empty rectangle removes the clamp (GetClamp, HasClamp).`

`Alpha 0.09d | feature > Camera2D::SetDeadZone(w, h) (fractions of the view, 0 = none on that axis): Follow only moves the camera when the target leaves that rectangle centered on the view, just enough to put it back on its edge; SetPosition / Move ignore it, the clamp is applied after it. GetDeadZoneRect() gives it in the world (the debug UI draws it).`

`Alpha 0.09d | change > Debug UI editor (F2): the game is drawn at the real window's resolution and the Game panel shows it scaled with the window's aspect, so it is never cut when the panels take space (before, a smaller panel showed less of the world). View -> "Game: resize to the panel" keeps the old behavior (Render::SetGameViewMatchRect); the mouse is converted with the panel's offset and scale.`

`Alpha 0.09d | feature > Debug UI cameras: every Camera2D registers itself (DebugView::AddCamera / RemoveCamera, nothing in Release; Camera2D::SetName). The Debug draw panel lists them, selects one, views through it ("View through" / "Back to main") and edits position, zoom and rotation; the new "Camera rects" overlay draws each camera's view, dead zone and clamp. Scenes reset their camera in Destroy().`

`Alpha 0.09d | change > Debug UI Resources, Texture array tab: one control per row (layer, zoom from 2.0 up to 8, atlas table, regions in a collapsible section, preview with the rest of the height), so a narrow panel hides nothing.`

`Alpha 0.09d | change > The collision grid and camera rectangles are only drawn by the debug UI: ENG::DrawCollisionGrid (CollisionGridDebug) and GameScene's m_showCollision code path were removed.`

`Alpha 0.09d | feature > SceneMap::GetBounds(): the area of the world the map covers (isometric: the box around the diamond), for SetClamp.`

`Alpha 0.09d | change > GameScene uses SetClamp(m_map.GetBounds()) instead of its own ClampCamera and a dead zone of 15% x 35%; it only keeps a level shorter than the view against the bottom (KeepLevelAtBottom, after Follow). Tests for the camera clamp, the dead zone and the map bounds.`

`Alpha 0.09d | fix > WorldSaver: IRigidBody is written to disk and read back (key "body"). Object::Save() collected it but the file never had it, so a loaded object lost its physics. Older saves load as before, without a body. Test with the native components that need no GL.`

`Alpha 0.09d | fix > Windows build: Path.cpp includes windows.h without GDI (NOGDI), whose ERROR macro broke LOG_ERROR.`

`Alpha 0.09d | fix > IAnimator: the playback (playing, current frame, time in the frame) is saved and restored by Object::Save / Load (IAnimator::RestorePlayback, IsPlaying, GetElapsed); a loaded animation used to stay stopped on frame 0. Older saves load as before.`

`Alpha 0.09d | fix > ENG::Text is drawn at GetRenderPosition() (interpolated), like the sprites.`

`Alpha 0.09d | fix > Text with '\n': GetMeasureTextEx returns the widest line and the height of every line; Label (every alignment), Button and Checkbox place several lines correctly, and right / centered lines are aligned one by one (TextAPI::GetLineOffsets, GetCenteredBaseline, CountLines).`

`Alpha 0.09d | fix > TileMap (orthogonal): a tile of another size than the cell keeps its bottom-left corner on the cell's, like Tiled (a taller one was drawn downwards, over the cells below), and it is drawn while any part of it is in the view, not only its cell. Tests in tests/TestTileMap.cpp.`

## Alpha 0.09c

`Alpha 0.09c | feature > Resource lifecycle: AssetsManager::Load / LoadAtlas take an owner (a scene passes this; no owner = permanent until Clear). Loading a key that is already loaded from the same path only adds the owner. ReleaseOwner(owner) unloads what is left with no owner; UnloadAtlas / UnloadTexture remove one at once. GameScene and TopDownScene own their atlas.`

`Alpha 0.09c | change > TextureArray reuses freed layers (LayerAllocator: lowest free layer first; FreeLayer clears it), so the limit is 16 atlases loaded at the same time instead of 16 for the whole run. GetUsedLayers counts the layers in use; IsLayerUsed / GetLayerEnd / GetRevision for tools.`

`Alpha 0.09c | feature > ScenesManager::ApplyPendingScene(): ChangeScene, Destroy of the old scene, Init of the new one, then the old scene's assets are released (after the new Init, so shared ones are kept; a restart releases before its Init). Game::OnUpdate uses it; DestroyScene releases too. FindSceneID(ptr) names an owner.`

`Alpha 0.09c | feature > Scene transitions: ENG::SceneTransition (Draw by phase Out / In and progress, default times, OnBegin) registered by name in ScenesManager (AddTransition, GetTransition, SetDefaultTransition). The engine registers FadeTransition as "fade", the default; "none" changes at once. SetPendingScene(id, {.m_transition, .m_outTime, .m_inTime}) picks one per change. The Engine runs it (UpdateTransition before OnUpdate, in real time: the change happens fully covered, then one covered frame so the load does not show) and draws it after OnRender; the game input is blocked meanwhile (PollEvent::SetInputBlocked). The game no longer applies scene changes itself. Example of a game transition: APP::CurtainTransition ("curtain", back to the menu). The debug UI Scene panel changes at once.`

`Alpha 0.09c | feature > Debug UI Resources: owner column for atlases and textures, free layers marked, preview refreshed when a layer changes. Tests for LayerAllocator.`

## Alpha 0.09b

`Alpha 0.09b | change > Ready for a shared engine library: the global state is defined once in .cpp files instead of static inline in headers (the 10 Services pointers, the Logger / Path / Render / TextAPI / PollEvent instances and PollEvent::s_statusApp), and the ComponentSerializers registries (List, Ignored) moved to ComponentSerializers.cpp. Same behavior and same calls; with a shared library every module now sees one copy.`

`Alpha 0.09b | feature > AK_ENGINE_SHARED (CMake option, OFF): builds AKEngine as a shared library (Linux only for now; Windows stops with a message until the AK_API export macro exists). MSVC uses the shared runtime (/MD) with it, so the game and the DLL share one heap; the static build keeps /MT.`

`Alpha 0.09b | feature > Test: a component registered from outside the engine survives WorldSaver::SaveToDisk / LoadFromDisk.`

## Alpha 0.09

`Alpha 0.09 | feature > User folder: Path::InitUserPath(org, app) sets Path::UserPath with SDL_GetPrefPath (Linux ~/.local/share/AKEngine/Project_AK/, Windows %APPDATA%\AKEngine\Project_AK\) and Path::SavesPath = UserPath/saves/, in every build type. A portable.txt next to the executable keeps everything in <executable>/userdata/ (also the fallback if SDL_GetPrefPath fails). config/ next to the executable is now read-only game defaults.`

`Alpha 0.09 | change > eng.json in two layers: the game's config/eng.json (EngineConfig::Load: title, "app" {org, name} for the user folder, canvas, and the player defaults) and the player's <UserPath>/eng.json (LoadUser / Save: only window size, fullscreen and audio, so it never overrides the title or the canvas). main.cpp reads both and writes only the player's. input.json and imgui.ini go to UserPath; WorldSaver::SaveToDisk/LoadFromDisk resolve relative names inside SavesPath (ResolveSavePath). Path::DataPath, the data/ copy of the build and data/data.ak (old save) were removed from the repository. F1 View -> "Open user folder".`

`Alpha 0.09 | feature > Tests for the user folder (SetUserPath, portable mode, save names) and the two eng.json layers.`

## Alpha 0.08c

`Alpha 0.08c | feature > Unit tests: AKTests target (tests/, doctest by FetchContent, run with ctest): physics, ObjectPool (deferred queue, lifecycle, Y order), EventQueue, InputActions (synthetic SDL events, rebinding, input.json, actions.json layers), Utf8 and collision helpers; no window or GL needed.`

`Alpha 0.08c | change > CMake: the engine is the static library AKEngine (src/Engine + glad + stb implementation, moved to Engine/Extern/StbImpl.cpp), src/Importers is AKImporters, Project_AK links both. Explicit source lists in every CMakeLists.txt (no GLOB); configuring warns about any .cpp no target lists. -Wall -Wextra (/W4 on MSVC) on every own target, AK_WARNINGS_AS_ERRORS for -Werror, third-party headers as SYSTEM. On Windows the SDL DLLs are copied next to the executables.`

`Alpha 0.08c | change > CI (.github/workflows/main.yml): Linux GCC Debug with ASan/UBSan and -Werror, Linux Clang Release with -Werror, Windows MSVC Release; all build the game and the tests and run ctest.`

`Alpha 0.08c | change > Logger adds the " | << " prefix itself on the console (Logger::PREFIX); messages are written bare and the history keeps them clean.`

`Alpha 0.08c | bug > Warnings fixed (GCC and Clang): Color and Vector2 had a user operator= (deprecated implicit copy), unused Engine::m_engineWidth/m_engineHeight removed, GLDebugCallback only built with the debug context, Geometry init lists out of order and m_thickness left uninitialized by some G* constructors (now 0), signed comparisons in GPolygon::Draw, unused parameters, TweenOptions::m_onComplete without initializer.`

`Alpha 0.08c | feature > Action map: ENG::InputActions (Engine/Inputs/InputActions.hpp), a service (Services::Actions(), owned by the Engine). The game defines actions with default bindings (Define), each with up to MAX_BINDINGS (4) ENG::InputBinding (key scancode or mouse button; "Key:Space" / "Mouse:Left" in text, GetDisplayName for menus), and asks IsPress / IsDown / IsRelease(action) and GetAxis(negative, positive). Queries go through PollEvent (text input, debug UI capture and consumed clicks still apply); an unknown action is logged once and is false.`

`Alpha 0.08c | feature > Rebinding and persistence: StartRebind(action, slot) takes the next key or mouse button nobody consumed (Escape cancels; InputActions::Update runs after OnInputs, so a click a button took is not used); while waiting and in the frame it ends, every action is false (IsCapturing). Bind / ClearBinding / ResetToDefaults / FindActionsUsing. Load() applies config/input.json over the defaults (missing file = nothing changed; undefined actions and bad entries are skipped and logged); Engine::OnSave writes it when IsDirty(). PollEvent::GetPressedKeys / GetPressedMouseButtons and ButtonSet::GetPressed added for it.`

`Alpha 0.08c | feature > Layered defaults: ENG::ApplyActionPrefab (Engine/Inputs/ActionPrefab.hpp, names in ENG::ActionName) defines the engine's default actions (left, right, up, down, jump, interact, pause, confirm, cancel, fullscreen), applied by Engine::OnInit before the game, so controls work with no file. InputActions::LoadDefinitions reads the developer's config/actions.json (array of {name, label, keys, rebindable}): it replaces what it lists, defines new actions and sets the menu order; a missing or malformed file applies nothing (logged, the code keys stay), a bad key is skipped, an entry with only bad keys keeps its keys. Define takes a label and a rebindable flag (GetLabel, IsRebindable). The player's config/input.json still goes on top; ResetToDefaults goes back to code + actions.json.`

`Alpha 0.08c | change > The game uses actions instead of keys: APP::DefineGameActions and the APP::Action names (Game/Input/GameActions.hpp) (the prefab ones plus slow_motion, back and quit in code); config/actions.json sets the game's keys (fullscreen on F10) and Spanish labels. GameScene, TopDownScene and Game::OnInputs ask for actions. The MainMenu options panel has a "Controles" section built from the rebindable actions (label and order from actions.json): a button per action that rebinds its first key and shows all its keys, plus "Restablecer controles".`

## Alpha 0.08b

`Alpha 0.08b | feature > Depth order by Y: ObjectPool::SetLayerSort(layer, ENG::LayerSort::Y) orders the World objects of that draw layer by Object::GetSortY() (their feet: GetRenderPosition().y + the sort pivot; by default the bottom of the IBoundingBox, else of the sprite frame; Object::SetSortPivot / ResetSortPivot), lowest first, re-sorted on every Sort() with an insertion sort over the almost-sorted queue (RenderEntry::m_sortY). The shader no longer groups the objects of such a layer. RenderObjects and DispatchPointer follow that order.`

`Alpha 0.08b | feature > ENG::RenderLayers(pool, map, b, min, max) (Engine/Render/RenderLayers.hpp): draws the tile maps and the objects layer by layer; on a LayerSort::Y layer it merges the visible tiles (bottom of the cell / diamond) and the World objects by their feet (an object in front on a tie), so a character walks in front of and behind the same tile. TileMap::CollectVisible / DrawTile / GetView and the TileDraw struct; TileMap::Render now shares one visible-tile walk (ForEachVisible) for orthogonal and isometric maps.`

`Alpha 0.08b | feature > TopDownScene (Game/Scenes/TopDownScene.*): top-down test of the Y order, reached from the F1 Scene panel. Its map is built in code as MapData (no editor): a ground layer and a "Props" layer of bushes and rocks on the Y-sorted LAYER_WORLD, big crates (sprite scale 2) and a player that moves in 4 directions.`

## Alpha 0.08

`Alpha 0.08 | feature > Event queue: ENG::EventQueue (Engine/Events/EventQueue.hpp) for what happened in the game (observer pattern). Events are plain structs; Subscribe<E>(callback) returns an ENG::Subscription (RAII, move-only: unsubscribes when destroyed or Reset(), safe from inside its own callback and after the queue is gone); Publish(event) only queues a copy and Dispatch() delivers them in publish order (any type), each to its subscribers in subscribe order. Events published by a callback are delivered in a later pass of the same Dispatch(), at most MAX_DISPATCH_PASSES (8); the rest waits for the next frame and an error is logged once. Pending events of each type live in a vector that keeps its memory, so a steady stream does not allocate.`

`Alpha 0.08 | feature > Every Scene has an event queue (Scene::m_events), linked to its pool: objects publish with Object::GetEvents() (ObjectPool::SetEventQueue / GetEventQueue). The Engine dispatches the current scene's once per frame, after OnUpdate and before the last pool push (ScenesManager::DispatchCurrentEvents), so listeners may add / remove objects or change scene and what they create is drawn that frame. ChangeScene and DestroyScene drop the pending events of the scene they leave. Scene is no longer copyable.`

`Alpha 0.08 | feature > Debug UI Performance panel: "Events (last frame)" section with events delivered, passes, events carried to the next frame, subscribers and event types of the current scene.`

`Alpha 0.08 | change > DialogRunner publishes APP::DialogFinished (Game/Events/GameEvents.hpp, with the first row ID of the conversation) when a conversation reaches its end (not on Stop); Start(lines, id) takes an optional name. GameScene subscribes to it in Init and resets the subscription in Destroy (logs the finished dialog).`

`Alpha 0.08 | feature > Coins in GameScene (event demo): APP::Coin (Game/Objects/Coin.hpp, a yellow circle with an IBoundingBox) publishes APP::CoinPicked and removes itself when the player touches it; three are placed in Tiled as point objects of type "Coin" (platformer.json). GameScene listens with two independent subscriptions (counter "Monedas: n / 3" in a Screen-space Label, and a real-time yellow flash of that Label) and, on the last coin, publishes APP::AllCoinsCollected from inside the listener (delivered in the same Dispatch).`

`Alpha 0.08 | feature > Physics: ENG::PhysicsWorld (Engine/Physics/PhysicsSystem.hpp) replaces the free function StepPhysics; a scene keeps one (Step(pool, grid, dt) in UpdateFixed, Clear() in Destroy). After moving the bodies against the map it resolves body vs body: solid IBoundingBoxes with an IRigidBody (at least one Dynamic), sweep and prune on X, separation along the axis of least penetration split by inverse mass (Static and Kinematic never give way; what the map blocks goes to the other body), a mass-weighted common velocity on that axis for bodies moving into each other, SOLVER_ITERATIONS (4) passes for stacks and chains. Standing on another body sets MoveContacts::m_ground. Kinematic bodies push Dynamic ones.`

`Alpha 0.08 | feature > Triggers and contact events: an IBoundingBox with SetTrigger(true) (no IRigidBody needed) detects solid boxes with an IRigidBody without pushing them. PhysicsWorld publishes ENG::TriggerEnter / TriggerExit / CollisionEnter (with the normal) / CollisionExit (Engine/Physics/PhysicsEvents.hpp) in the pool's EventQueue, once when a contact starts and once when it ends (also when an object is removed); boxes within CONTACT_SLOP still count as touching, so resting bodies do not flicker. IsTouching(a, b) and GetContactCount() ask the last step.`

`Alpha 0.08 | feature > Collision filters: IBoundingBox::SetCategory / SetMask / CanCollideWith (both boxes must accept each other), saved in IBoundingBoxData. IRigidBody::SetFriction: horizontal braking while on the ground, saved in IRigidBodyData. Old saves still load. The Debug UI inspector edits Trigger and Friction and shows category / mask.`

`Alpha 0.08 | change > APP::Coin is now a trigger box that subscribes to ENG::TriggerEnter in OnStart (no hand-made AABB check). GameScene has two pushable crates next to the spawn (mass 1 and a darker one of mass 4, with friction) and logs when the player starts touching a body (CollisionEnter).`

## Alpha 0.07e

`Alpha 0.07e | bugfix > Path: on Windows the executable path is read with GetModuleFileNameW and a growing buffer, so long paths and non-ASCII folders no longer break asset loading.`

`Alpha 0.07e | change > Object::GetTag returns const std::string&; Object::GetTransform is const. IAnimator no longer has a scale (unused when drawing: the scale comes from ISprite); old saves with it still load.`

`Alpha 0.07e | bugfix > Input: a key or mouse button pressed and released within the same frame (touchpad tap, slow frame) is no longer lost: IsKeyPress / IsMouseButtonPress (and their Release) see it. New ENG::ButtonSet<T> (Engine/Inputs/ButtonSet.hpp) keeps down / pressed / released apart; PollEvent uses it for the keyboard and the mouse instead of the current / previous maps, and the gamepad and an action map can reuse it.`

`Alpha 0.07e | bugfix > Font: a font JSON with a field of the wrong type (lineHeight, a glyph value) no longer crashes the game: LoadFromDisk catches every nlohmann::json exception around the read and ParseFontJSON, logs it and returns false.`

`Alpha 0.07e | change > Removed ENG::CollisionObjectGrid (fixed "feet" footprint against the map): unused since StepPhysics resolves bodies with their IBoundingBox.`

`Alpha 0.07e | feature > ClockManager: game pause (SetPaused) and time scale (SetTimeScale, 0..4). GetDT / GetTime are game time (scaled, 0 while paused) and feed the fixed steps, so a pause stops physics and slow motion runs fewer steps of the same FIXED_DT; GetUnscaledDT / GetUnscaledTime are real time. SetDebugPaused freezes both clocks; StepFrame lets one fixed step through while paused or frozen.`

`Alpha 0.07e | feature > Timers and tweens: ClockManager::Timers() (TimerManager) with After, Every, Tween (eased progress), TweenFloat and TweenVec2; delay, loops, yoyo, on-complete, per-timer pause, game or real clock (TimeMode) and an owner for CancelOwner. Advanced by ClockManager::UpdateTimers in Engine::OnRun after the fixed steps; callbacks may add / remove pool objects and create or cancel timers. Easing curves in Engine/Utils/Easing (ENG::Ease, ApplyEase).`

`Alpha 0.07e | feature > Object::SetTimeMode: UpdateObjects gives Unscaled objects the real delta time; Widgets are Unscaled by default, so menus keep running while the game is paused. ScenesManager::ChangeScene cancels the timers owned by the scene it leaves and resets the pause and time scale; DestroyScene cancels the scene's timers.`

`Alpha 0.07e | feature > Debug UI: time controls in the Performance panel (scale slider and presets, game pause, freeze, step, game / real time, table of running timers) and Freeze / Step in the menu bar.`

`Alpha 0.07e | change > GameScene: P pauses (pulsing "PAUSA" label driven by a real-time yoyo tween) and T starts a 2 s bullet time (time scale tweened down and back by a real-time timer).`

`Alpha 0.07e | bugfix > WorldSaver: a truncated or malformed save no longer crashes the game. LoadFromDisk catches the CBOR/JSON exceptions and returns false; from_json returns bool (false without an "objects" array, states left untouched) and skips objects with missing or wrongly typed fields.`

`Alpha 0.07e | bugfix > TiledLoader: the whole map read is inside the try, so a field with an unexpected type returns std::nullopt instead of throwing.`

`Alpha 0.07e | bugfix > MusicManager / SFXManager: LoadMusic / LoadSFX return bool and store nothing when the audio or the music track cannot be created (the audio is freed). PlayMusic no longer logs an error when there is no previous track to stop.`

`Alpha 0.07e | bugfix > ObjectPool::Sort breaks ties by ObjectID, so objects in the same layer / space / shader are drawn in creation order and removing an object no longer changes which one is on top.`

`Alpha 0.07e | bugfix > UpdateObjects iterates over a copy of the IDs and skips removed objects, so an Update can add or remove objects safely.`

`Alpha 0.07e | feature > ObjectPool: deferred adds and removes. Add() gives the object its ID and pool (Object::GetID / GetPool) and leaves it pending (Get() already finds it); Remove() marks it (IsAlive() false, Get() returns nullptr, the pool systems skip it). ObjectPool::PushObjects() applies them (removes, then adds, repeated while OnStart / OnDestroy add or remove more); the Engine calls it on the current scene's pool through ScenesManager::PushCurrentObjects() after OnInit, after OnInputs, after each fixed step and after OnUpdate. The pool never changes inside a loop over it, so Add / Remove are safe from Update, UpdateFixed, OnPointer, timer callbacks or an object's own code. ObjectPool moved to ObjectPool.cpp; ObjectID / NULL_ID in Engine/Object/ObjectID.hpp.`

`Alpha 0.07e | feature > Object lifecycle: OnStart() (once, at the push after Add, before the first Update / UpdateFixed / Draw), UpdateFixed(dt) (per fixed step) and OnDestroy() (once, only if started, at the push after Remove or in ObjectPool::Clear()). New ENG::UpdateObjectsFixed(pool, dt): UpdateRenderPosition() on every object, then UpdateFixed(); GameScene uses it instead of its own loop. IsAlive() now means "not removed". Widget::OnStart / OnDestroy are final and call OnStartWidget / OnDestroyWidget.`

`Alpha 0.07e | bugfix > Panel: children can be added or removed from a child's callback (e.g. a "Close" button) without invalidating the loop: changes made while the panel walks its children are applied when the walk ends, and a removed child is skipped at once. The panel runs its children's OnStart / OnDestroy. AddChild returns nullptr when the child already had a parent (it was destroyed anyway).`

`Alpha 0.07e | feature > Sprite rotation, scale and mirroring: ENG::SpriteTransform (Render/Image/SpriteTransform.hpp: angle in degrees, normalized pivot, flip X/Y) and Batch::DrawAtlasSprite / DrawTexture overloads (and Drawer::DrawTexture) taking it; corners rotated on the CPU, mirroring by swapping UVs. ITransform::m_angle now works and ITransform gains m_scale (X/Y, negative mirrors); ISprite gains SetFlipX / SetFlipY / SetPivot; Object gains SetAngle / GetRenderAngle (interpolated) / SetScale / SetFlipX / SetFlipY / GetSpriteCorners. Visual only: boxes and physics keep the unrotated frame. Saved in ITransformData / ISpriteData (old saves still load). Inspector edits angle, scale, flip and pivot; the selection outlines the rotated sprite. GameScene shows a spinning crate.`

`Alpha 0.07e | bugfix > Object::Draw applied ISprite's scale twice (GetSizeSprite() already includes it).`

`Alpha 0.07e | bugfix > The automatic IBoundingBox centering and CollisionObjectGrid use the sprite size times its scale, like Object::Draw.`

`Alpha 0.07e | bugfix > Batch: Shutdown deletes the frame UBO; circles use at least 3 segments; DrawQuadOutline clamps the thickness to half the smaller side.`

`Alpha 0.07e | bugfix > MusicManager::PlayMusic stops the track that was playing before starting the new one.`

`Alpha 0.07e | bugfix > Logger: thread-safe timestamp (localtime_r / localtime_s) and console output under its own mutex, so lines from two threads no longer mix; PrintFatal labels in English.`

`Alpha 0.07e | bugfix > Render: LOG_FATAL when there are no displays or the display mode cannot be read, instead of reading an unchecked array; InitWindowSDLContext returns bool.`

`Alpha 0.07e | change > ShaderManager::DEFAULT_KEY ("ENG_Default") is the default shader key; Load fails (logged) when the key is already used by other files.`

`Alpha 0.07e | change > GameScene is now a side-view platformer test level: run (A / D), jump (Space / W) with coyote time, jump buffer and a lower jump on early release, gravity from IRigidBody and per-axis box collision against the map (APP::System_Platformer, APP::IPlatformer, APP::PlatformerInput). New orthogonal level Map/Scenes/platformer.json with the Atlas/Platformer tileset; layer class "Solid" (drawn + solid) in GameLayerRules; the camera stays inside the map. The isometric test map and its atlas were removed (the engine still supports isometric maps).`

`Alpha 0.07e | change > IRigidBody (body type, velocity, force, drag, gravity, mass, rebound) replaces the velocity of ITransform; Object::SetVelocity removed. New ENG::StepPhysics (Engine/Physics/PhysicsSystem): moves every IRigidBody by its body type (Static / Kinematic / Dynamic with force, gravity, drag, per-axis map collision in sub-steps, rebound) and stores its contacts (ground, ceiling, walls); APP::System_Platformer now only sets the velocity. Debug UI Inspector: IRigidBody section, list of every component with how it is saved, and collapsible component sections.`

## Alpha 0.07d

`Alpha 0.07d | change > README: current state updated (Checkbox, Slider, Panel, anchors, clipping, offscreen game view, master volume, fixed step, error policy, debug tools F1 / F2), roadmap without the finished items, Dear ImGui in the tech stack and build notes; references to files that are not in the repository removed.`

`Alpha 0.07d | change > THIRD_PARTY_NOTICES: Dear ImGui (MIT), used by the debug UI in Debug / RelWithDebInfo builds.`

## Alpha 0.07c

`Alpha 0.07c | change > .gitignore: local working files are never committed.`

`Alpha 0.07c | feature > Master volume: MusicManager / SFXManager::SetMasterVolume / GetMasterVolume (gain of each manager's mixer, multiplies the per-key volume). Kept in eng.json ("audio": music, sfx) by the Engine; the options sliders "Música" / "Efectos" now change it.`

`Alpha 0.07c | feature > Debug UI "Debug draw" panel: overlays over the game (collision grid of the maps drawn this frame, IBoundingBox of the objects, widget rectangles, clip rectangles, selected object) and per-layer visibility for tile maps and objects, active only while F1 is open. ENG::DebugView notes what the frame drew (SceneMap::Render, Batch scissor) and answers IsLayerHidden (constexpr false in Release).`

`Alpha 0.07c | feature > Debug UI "Resources" panel: TextureArray layer preview (copied to a 2D texture with glCopyImageSubData) with the selected atlas regions outlined, atlas list, standalone textures, and shader hot reload. Shader::Reload recompiles in place (pointers stay valid, old program kept on failure); ShaderManager::Reload / ReloadAll / GetKeys / GetFiles; AssetsManager::GetTextureArray / GetAtlases / GetTextures.`

`Alpha 0.07c | feature > Debug UI editor mode (F2, Unity-like): the game is drawn offscreen and shown in a "Game" panel in the middle (canvas aspect by default), with the panels around it; F1 keeps the overlay mode. Each mode has its own windows and layout (dock spaces kept alive), saved in imgui.ini. Render::SetGameView / SetGameViewRect / GetGameViewTexture / WindowToScreen: with the game view on, the screen size, cameras, canvas, clip rectangles and GetMousePosition() follow the view, so scenes need no change.`

`Alpha 0.07c | feature > Debug UI: View -> Reset layout reopens the default panels and docks them as on the first run (Resources docks as a tab next to Console when opened).`

`Alpha 0.07c | feature > Debug UI Inspector: children of a Panel can be selected (tree, Parent button; Panel::GetChildAt) and game components registered in ComponentSerializers are shown and edited through their JSON. SceneMap::GetTileMaps.`

## Alpha 0.07b

`Alpha 0.07b | change > Error policy: engine loaders no longer throw. Path::ReadFileString / ReadFile return std::optional; RImage::LoadImage, AssetsManager::Load and ShaderManager::Load return bool and store nothing on failure; LOG_FATAL only for unrecoverable errors (missing default shader, executable path).`

`Alpha 0.07b | bugfix > main: a malformed eng.json falls back to the default configuration instead of crashing; Engine::OnInit's result is checked; failing to write eng.json on exit is an error, not fatal.`

`Alpha 0.07b | bugfix > Font no longer dereferences a null texture when its atlas image fails to load; ShaderManager no longer stores a shader that failed to compile.`

`Alpha 0.07b | bugfix > GameLayer::m_gameLayerDone is initialized; Bezier::AddPath stores the curve and PopLast ignores an empty path.`

`Alpha 0.07b | feature > Debug UI (Dear ImGui v1.93.1-docking, F1): ENG::DebugUI draws on top of the frame in Debug / RelWithDebInfo (CMake option ENABLE_DEBUG_UI, macro AK_DEBUG_UI); Release builds none of it. For now: dock space, menu bar with FPS and the ImGui demo window.`

`Alpha 0.07b | feature > Debug UI panels: Performance (FPS, frame-time graph, fixed steps, batch draw calls / vertices / triangles, window and canvas sizes), Scene (scene list with Go to / Restart, pool table with name filter and visibility toggle) and Inspector (object position, layer, space, visibility, native components, widget state / enabled / anchor). Default docked layout; open panels and UI scale saved in imgui.ini.`

`Alpha 0.07b | feature > Debug UI: CPU time of the frame (ClockManager::EndFrameWork / GetWorkTime, measured before the swap, without the V-Sync wait) in the menu bar and as a graph in Performance. Console panel with the Logger messages (level and text filters, auto-scroll, clear, copy) and an error badge in the menu bar; Logger keeps the last 2000 messages (Logger::CopyEntriesSince, thread-safe).`

`Alpha 0.07b | feature > Batch::GetFrameStats (draw calls, vertices, indices of the last frame); ClockManager::GetRawDT and GetFixedSteps; ScenesManager::GetSceneIDs.`

`Alpha 0.07b | feature > PollEvent: SetEventListener (raw SDL events for an external layer) and SetInputCapture (mouse / keyboard taken by the debug UI: the game does not get those presses and DispatchPointer covers every object); Render::GetGLContext.`

`Alpha 0.07b | change > Cleanup: outdated Doxygen fixed, commented-out code removed, duplicated init logs removed, typos fixed and the remaining Spanish comments and logs translated to English.`

---

## Alpha 0.07

`Alpha 0.07 | bugfix > Overlapping widgets: DispatchPointer tells the objects below that the pointer is covered (Object::OnPointer(mouse, covered) + CoversPointer), so only the top widget shows hover; Widget::SetBlocksPointer(false) lets it through.`

`Alpha 0.07 | feature > Anchors: Widget::SetAnchor(Anchor, offset) keeps a widget attached to a corner, edge or the center of its parent Panel or, for Screen widgets in the pool, of the real window (Render::GetCanvasView).`

`Alpha 0.07 | feature > Panel: UI container that owns, updates, draws and gives the pointer to its child widgets (AddChild / GetChild / RemoveChild), with padding, clipping and click blocking; hiding or disabling it affects its children.`

`Alpha 0.07 | feature > Batch clipping: PushClipRect / PopClipRect (nested, intersected) applied with glScissor at flush; Render::GetPixelSize.`

`Alpha 0.07 | feature > Checkbox and Slider widgets; Widget::GetBackgroundRect lets a widget draw its style on part of its rectangle (box, track).`

`Alpha 0.07 | change > MainMenu: "Opciones" button with an options Panel (fullscreen Checkbox, volume Sliders) and a version Label anchored to the window corner.`

---

## Alpha 0.06

`Alpha 0.06 | feature > Widget: common base of Button, Label and TextBox (one rectangle, states, WidgetStyle, SetEnabled, automatic re-layout).`

`Alpha 0.06 | feature > UI canvas: Screen space uses a fixed reference resolution ("canvas" in eng.json, 1920x1080 by default), scaled uniformly and centered in the window; the mouse is converted for Screen objects (Render::GetCanvasSize / WindowToCanvas).`

`Alpha 0.06 | bugfix > Batcher members (shader, default shader, camera) start as nullptr; Shader deletes its GL program on destruction (M1, M6).`

`Alpha 0.06 | bugfix > Shader is non-copyable; compile/link errors use LOG_ERROR with the full GL info log (no 256-char cut) and a failed link no longer leaks the shader objects and program (M6).`

`Alpha 0.06 | change > Interpolation: public curves are Linear, Quadratic and Cubic; the Bezier formulas are private to Interpolation.cpp (A11).`

`Alpha 0.06 | feature > Interpolation: Quadratic_* and Cubic_* easing variants (EaseIn, EaseOut, InOut, SmoothStep), sharing the easing functions with Linear_*.`

`Alpha 0.06 | bugfix > Interpolation: Lerp returns init + (dest - init) * t (it returned dest at t = 0, breaking every Linear_* easing); LerpThree computes the cubic Bezier instead of returning a zero vector (A11).`

`Alpha 0.06 | bugfix > Vector2: <, <=, > and >= all use the same lexicographic order (usable with std::map / std::sort); operator/ simplified; added float * Vector2 (M16).`

`Alpha 0.06 | change > Removed the debug cross lines from Game::OnRender (M19).`

`Alpha 0.06 | bugfix > ShaderManager::Draw no longer inserts a null shader for an unknown key; it logs the error (M7).`

`Alpha 0.06 | bugfix > Engine::OnInit aborts with LOG_FATAL when the SDL window or the GL context cannot be created (M9).`

`Alpha 0.06 | bugfix > ObjectPool::Sort detects layer, render space or shader changes and rebuilds the render queue; InvalidateQueue is no longer required (M12).`

`Alpha 0.06 | bugfix > Drawer::DrawCircle and DrawCircleOutLine honor the segment count (M14); DrawPolygonOutline no longer reads out of range with an empty vector.`

`Alpha 0.06 | change > Batcher draw functions take only glm types (DrawQuadOutline takes pos/size/vec4); Drawer takes Vector2/Color and converts them.`

`Alpha 0.06 | change > Render::ClearRender -> Present (swap) and RenderColor -> Clear(Color).`

`Alpha 0.06 | change > Interpolation is a set of free functions in ENG instead of a singleton.`

`Alpha 0.06 | change > Renames: SetPendingScene/HasPendingScene, WorldSaver::m_objectStates, Batcher/ObjectPool members as m_camelCase, thickness/size parameters; Object names no longer get a counter suffix.`

`Alpha 0.06 | change > Renames: ScenesManager::GetPedingScene -> GetPendingScene, Drawer::DrawCircleOutLine -> DrawCircleOutline (§4.1).`

`Alpha 0.06 | change > Renames: Object::components -> m_components, GRectangle::m_line_color -> m_lineColor; no parameter or local starts with an underscore anymore (parameters named "_" got real names) (§4.2).`

`Alpha 0.06 | change > Renames: class Batcher -> Batch (matches Batch.hpp); interpolation curves without underscore: LinearEaseIn, QuadraticInOut, CubicSmoothStep... (§4.3).`

`Alpha 0.06 | change > Object::GetTransform returns a read-only ITransform; position changes only through SetPosition, plus new SetDirection (keeps the previous direction) and SetVelocity.`

`Alpha 0.06 | feature > Fixed time step in ClockManager (StepFixed, FIXED_DT = 1/60 s, max 5 steps per frame, GetFixedAlpha for interpolation): OnUpdateFixed runs after OnInputs and before OnUpdate (2.3).`

`Alpha 0.06 | feature > Render interpolation for the fixed step: Object::UpdateRenderPosition stores the position at the start of each fixed step and GetRenderPosition lerps it with ClockManager::GetFixedAlpha.`

`Alpha 0.06 | bugfix > Object::SetPosition(const Vector2&) stores the previous position, like SetPosition(x, y).`

`Alpha 0.06 | change > GameScene: the player moves in UpdateFixed (input read in Inputs); camera and player draw use the interpolated render position.`

`Alpha 0.06 | bugfix > Render: free the SDL_GetDisplays() array on shutdown (the current display mode belongs to SDL and is not freed).`

`Alpha 0.06 | bugfix > CSVManager: Load catches rapidcsv exceptions and returns bool; GetText returns "##ERROR##" instead of log text; GetRangeText validates labels and order (an unknown end label read to the end of the file).`

`Alpha 0.06 | bugfix > Label::SetTextAlign no longer depends on the order of the setters (M21).`

`Alpha 0.06 | bugfix > Camera2D::GetRectCamera returns a usual Rectangle (w/h = size) and accounts for zoom and rotation; TileMap culling updated (A8).`

`Alpha 0.06 | bugfix > Resizing the window or leaving fullscreen keeps the UI in place (canvas); the first layout uses the real window size; on exit the windowed size is saved, not the monitor size; fullscreen defaults to false when eng.json lacks the key (A12, part of M1).`

`Alpha 0.06 | bugfix > CollisionTileToCircle works on CollisionGrid (orthogonal and isometric cells), returns the hit and, with an overload, the push that resolves it (A9).`

`Alpha 0.06 | change > CollisionAABB only compares IBoundingBox vs IBoundingBox (uses the box position, offset included); the Object vs Object overload was removed and the caller resolves the collision with SetPosition (A10).`

`Alpha 0.06 | bugfix > IsKeyDown is true from the frame the key goes down (no one-frame delay; a key held for a single frame now counts), like IsMouseButtonDown (M3).`

`Alpha 0.06 | feature > MusicManager::UnloadMusic and SFXManager::UnloadSFX: remove one audio at runtime (stops and destroys its tracks, then MIX_DestroyAudio) (part of M4).`

`Alpha 0.06 | bugfix > Music and SFX volume in percent 0..100 (gain 0..1, never louder than the file); GetVolume returns the same percent; SFX SetVolume also updates the tracks already in the pool; SFX volume starts at 100 % (M4).`

`Alpha 0.06 | change > Fewer full nlohmann/json.hpp includes (44 -> 21 of 55 sources): Vector2.hpp uses json_fwd.hpp (to_json/from_json in Vector2.cpp; Vector2() now gives {0, 0}), Object.hpp forward-declares ObjectState, Services.hpp forward-declares the managers (Provide* with Init in Services.cpp). Include the header of each manager you use.`

`Alpha 0.06 | change > Doxygen comments normalized: trailing member docs use ///< (//! documented the next member), own-line docs use /// or /** */, section separators are always // | ---- (/// leaked them into the docs), and comments inside function bodies are plain //.`

`Alpha 0.06 | bugfix > The window is created fullscreen only when eng.json asks for it (Render::InitWindowSDLContext takes the EngineConfig) (A4).`

`Alpha 0.06 | bugfix > Per-object material: RenderObjects sets each entry's shader before Draw and resets it after; Widget, Text and the G* shapes set their own; SceneMap::Render starts from the default shader, so tiles drawn after objects no longer inherit a custom shader (A2).`

`Alpha 0.06 | bugfix > System_PlayerMovement moves with SetPosition, so the bounding box follows the player (A6).`

`Alpha 0.06 | bugfix > ClockManager::Clear resets the delta time to 1/60 s (was 0.16666) (M2); Object::m_layer and Vector2 start at 0 (part of M1).`

`Alpha 0.06 | change > ObjectPool::Clear no longer resets the ID counter: an ObjectID kept from before a Clear cannot point to a new object.`

`Alpha 0.06 | change > runner.sh takes the build type: ./runner.sh [Debug|Release|RelWithDebInfo] (default Debug, case-insensitive); logs go to logs/run_<Config>_<timestamp>.log.`

---

## Alpha 0.05

`Alpha 0.05 | feature > Maps: Tiled importer outside the engine (IMP::TiledLoader -> MapData); SceneMap builds TileMaps + CollisionGrid from a MapLayerRules table (layer class/name, per-layer overrides).`

`Alpha 0.05 | feature > CollisionGrid: solid cells of the map, object vs. grid collision and a debug view (DrawCollisionGrid).`

`Alpha 0.05 | feature > ComponentSerializers: the game registers its own components (Register<T>, Ignore<T>); every native component is saved; WorldSaver writes CBOR.`

`Alpha 0.05 | feature > RenderSpace (World / Screen) per object, Object::SetVisible, and RenderObjects by layer range.`

`Alpha 0.05 | feature > PoolSystems: UpdateObjects, DispatchPointer and RenderObjects as free functions over an ObjectPool.`

`Alpha 0.05 | feature > Click consumption in PollEvent (ConsumeMouseButtonPress claims the whole click); DispatchPointer gives the mouse top layer first; Button and TextBox take their own clicks.`

`Alpha 0.05 | feature > TextBox text input: UTF-8 composed by SDL, keyboard captured while typing, caret with arrows/Home/End, Backspace/Delete by character, Ctrl+A, horizontal scroll, placeholder, max length, submit on Enter.`

`Alpha 0.05 | feature > Dialogs: TextReveal (letter by letter) and Label::StartReveal; texts from CSVManager, one column per language.`

`Alpha 0.05 | feature > UTF-8 text in TextAPI (Text/Utf8.hpp): accents, ñ, ¿¡.`

`Alpha 0.05 | feature > Camera2D::Follow(position, dt) by value; ScenesManager::DestroyScene.`

`Alpha 0.05 | change > Scene reduced to the interface plus its pool, main camera and ID; the map moved to SceneMap and the pool running to PoolSystems.`

`Alpha 0.05 | change > Camera rule: only ChangeScene clears the batcher camera; each scene's Init activates its own. RenderObjects uses the active camera.`

`Alpha 0.05 | change > IStats and IDialog moved out of the engine; only MainMenu and GameScene remain as sample scenes.`

`Alpha 0.05 | change > TextBox API: the constructor takes a placeholder; SetText sets the typed text; GetTypedKeys returns keys with modifiers.`

`Alpha 0.05 | bugfix > Changing to an unknown scene no longer destroys the current scene every frame; the request is reported and cleared.`

`Alpha 0.05 | bugfix > Batch overflow, SFX, ISprite/IAnimator, Save/Load and null dereferences (critical issues C1-C8).`

`Alpha 0.05 | bugfix > Closing the window, SIGTERM or the Quit button now exit the game.`

`Alpha 0.05 | bugfix > TextBox::SetPosition moves its click area; the caret is drawn as a character; Label::SetText keeps the font.`

`Alpha 0.05 | bugfix > GetMeasureText no longer crashes on glyphs missing from the font.`

---

## Alpha 0.04f

`Alpha 0.04f | feature > Isometric render, load and logic.`

`Alpha 0.04f | feature > Now has more optimization on the engine-logic.`

`Alpha 0.04f | feature > On Service::Clock, added the function GetFPS(), returning a float with the total fps.`

`Alpha 0.04f | bugfix > When a textAPI was render, take a copy of the Batcher, not the reference.`

`Alpha 0.04f | bugfix > Object update, now the IBoundingBox update correctly the position.`

`Alpha 0.04f | bugfix > On Service::Clock, the GetDeltaTime, was not giving the right information. Now returns the right data.`

---

## Alpha 0.04e

`Alpha 0.04e | bug > Solved memory leak with sdl_mixer.`

`Alpha 0.04e | change > Now have more verifications before used something from ENG::Service().`

`Alpha 0.04e | featue > Valgrind version build, can use ./valgrindTest.sh to create the Valgrind version. `

`Alpha 0.04e | bug > Some undefinded behavior solved. `

`Alpha 0.04e | feature > Now all Headers have comments.` 

---

## Alpha 0.04d

`Alpha 0.04d | change > Change the name of the Geometry, Rectangle now is GRectangle and every class has 'G'.`

`Alpha 0.04d | change > Now Rects are Rectangle, in the archive Utils/RawGeometry.hpp`

`Alpha 0.04d | feature > Added Circle, Triangle to the archive Utils/RawGeometry.hpp`

---

## Alpha 0.04c

`Alpha 0.04b | featue > Adding csv manager, to add dialogs`

`Alpha 0.04b | change > Engine configuration and added assets/Dialogs`

---

## Alpha 0.04b 

`Alpha 0.04b | update > update data/, now having something.`

`Alpha 0.04b | feature > THIRD_PARTY_NOTICIES, for libraries copyrigth`

---

## Alpha 0.04 — OpenGL 4.6

`Alpha 0.04 | change > Migrated the OpenGL context from OpenGL 3.3 Core to OpenGL 4.6 Core.`

`Alpha 0.04 | change > Updated GLAD to target OpenGL 4.6 Core.`

`Alpha 0.04 | change > Updated shaders from GLSL 330 to GLSL 460 while initially preserving the existing renderer logic.`

`Alpha 0.04 | change > Kept the existing renderer compatible with traditional OpenGL APIs, allowing a gradual migration toward modern OpenGL 4.x features.`

---

## Alpha 0.03

`Alpha 0.03 | feature > Implementación inicial del sistema de serialización del motor mediante ObjectState y WorldSaver.`

`Alpha 0.03 | feature > Implementación de elementos iniciales de GUI, incluyendo Button y Label.`

`Alpha 0.03 | feature > Integración de soporte para fuentes y recursos de texto, incluyendo stb_truetype y BakerFont.`

`Alpha 0.03 | feature > Incorporación de recursos y configuración relacionados con idiomas y texto.`

`Alpha 0.03 | bug > Corrección de errores generales encontrados durante la integración de serialización y GUI.`

`Alpha 0.03 | change > Incorporación de AddressSanitizer en configuraciones Debug para detectar errores de memoria.`

---

## Alpha 0.02C

`Alpha 0.02C | feature > Added macOS-specific support to renderer and platform initialization.`

`Alpha 0.02C | change > Configured the OpenGL context for macOS using a forward-compatible Core Profile.`

`Alpha 0.02C | change > Updated the project documentation and README.`

---

## Alpha 0.02B

`Alpha 0.02B | feature > Implemented the TileMap system for loading and rendering tile maps.`

`Alpha 0.02B | feature > Integrated tile atlases with the TileMap system.`

`Alpha 0.02B | feature > Implemented the 2D collision system based on IBoundingBox.`

`Alpha 0.02B | feature > Implemented solid collision resolution using the axis of least penetration.`

`Alpha 0.02B | feature > Implemented TriggerEvent to support interaction zones without physical collision resolution.`

`Alpha 0.02B | change > Integrated TileMap rendering with the layer system and render queue.`

---

## Alpha 0.02A

`Alpha 0.02A | feature > Implemented IAnimator for controlling sprite animations.`

`Alpha 0.02A | feature > Implemented AtlasData for loading and querying atlas information from JSON.`

`Alpha 0.02A | feature > Implemented TextureArray for storing atlas sprites on the GPU.`

`Alpha 0.02A | feature > Integrated TextureArray with the batched renderer.`

`Alpha 0.02A | feature > Added support for up to 16 texture slots in the batcher.`

`Alpha 0.02A | feature > Implemented IMaterial, allowing objects to use custom shaders and materials.`

`Alpha 0.02A | change > Extended the asset pipeline to support sprites, atlases, animations, and TextureArray.`

---

## Alpha 0.01Df

`Alpha 0.01Df | change > Added build and runtime support for Windows using MSVC.`

`Alpha 0.01Df | change > Adjusted the build system to improve portability across compilers.`

---

## Alpha 0.01De

`Alpha 0.01De | bug > Fixed issues related to building and distributing the project through GitHub.`

`Alpha 0.01De | change > Adjusted CMake and dependencies to avoid unnecessary GLM builds.`

---

## Alpha 0.01Dd

`Alpha 0.01Dd | bug > Fixed platform-specific includes and dependencies.`

`Alpha 0.01Dd | change > Replaced non-portable internal dependencies with appropriate C++/GLM includes.`

`Alpha 0.01Dd | change > Refactored EngineConfig into a class better suited to the engine architecture.`

`Alpha 0.01Dd | change > Fixed numeric literals to explicitly use float values.`

---

## Alpha 0.01Dc

`Alpha 0.01Dc | bug > Fixed additional issues required for building and publishing the project on GitHub.`

---

## Alpha 0.01Db

`Alpha 0.01Db | change > Added nlohmann/json as a project dependency.`

`Alpha 0.01Db | bug > Fixed build and runtime issues related to Windows 11.`

`Alpha 0.01Db | change > Adjusted dependencies and configuration to improve portability.`

---

## Alpha 0.01Db — GitHub Actions

`Alpha 0.01Db | change > Added and fixed the GitHub Actions pipeline for automated builds.`

`Alpha 0.01Db | bug > Fixed configuration issues required for GitHub Actions CI workflows to run correctly.`

---

## Alpha 0.01Da

`Alpha 0.01Da | change > Improved engine stability and prepared the codebase for subsequent development stages.`

---

## Alpha 0.01D

`Alpha 0.01D | feature > Implemented MusicManager for music playback using SDL3_mixer.`

`Alpha 0.01D | feature > Implemented SFXManager for sound effect management.`

`Alpha 0.01D | feature > Added support for simultaneous sound effects through audio pooling.`

`Alpha 0.01D | feature > Added per-resource audio volume control.`

`Alpha 0.01D | change > Moved ObjectPool ownership to Scene instead of GameLayer.`

`Alpha 0.01D | change > Improved separation between the application layer and scene-managed resources.`

---

## Alpha 0.01C

`Alpha 0.01C | change > Optimized GameApplication and the engine main execution loop.`

`Alpha 0.01C | change > Improved separation between the application layer and the engine.`

---

## Alpha 0.01B

`Alpha 0.01B | feature > Implemented ComponentStorage using std::type_index for type-safe component storage.`

`Alpha 0.01B | feature > Implemented ObjectID handles for identifying objects within the engine.`

`Alpha 0.01B | feature > Implemented ObjectPool using dense storage and a sparse map.`

`Alpha 0.01B | change > Optimized object insertion and removal using swap-and-pop.`

`Alpha 0.01B | feature > Added Systems to the Game layer.`

`Alpha 0.01B | change > Improved the object processing and rendering lifecycle.`

---

## Initial

`Alpha 0.01A | feature > Initial creation of Project_AK as a 2D game engine built with C++20.`

`Alpha 0.01A | feature > Implemented windowing, input, and graphics context management using SDL3.`

`Alpha 0.01A | feature > Implemented the initial renderer using OpenGL 3.3 Core.`

`Alpha 0.01A | feature > Implemented the initial batching system for 2D geometry.`

`Alpha 0.01A | feature > Implemented objects, components, scenes, and the GameLayer architecture.`

`Alpha 0.01A | feature > Added the initial texture, shader, 2D camera, and math utility systems.`

---
