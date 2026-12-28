// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Utils/Log.hpp"
// | -------------------------------
#include "SDL3/SDL_events.h"
// | -------------------------------
#include <array>
#include <cstdint>
#include <string>
#include <vector>
// | -------------------------------

struct ImDrawList;
struct ImVec2;

namespace ENG
{
  class Camera2D;
  class Object;
  class Panel;
  class Scene;
  class Widget;

  /**
   * @brief Debug UI of the engine (Dear ImGui), outside the game.
   *
   * It is not part of the game UI: it is not a Widget, it does not live in a
   * pool and it is drawn after the whole frame, on top of everything, in
   * window pixels (not in the UI canvas). F1 shows / hides it.
   *
   * Two modes:
   * - Overlay (F1): the panels over the game, which fills the window; the
   *   central part of the dock space is see-through.
   * - Editor (F2): Unity-like; the game is drawn offscreen (Render::SetGameView)
   *   and shown in the "Game" panel in the middle, with the panels around it.
   *   The mouse over the Game panel goes to the game (relative to the view).
   * Each mode has its own windows and layout (editor windows are named
   * "Panel##Editor"), both kept in imgui.ini.
   *
   * Only built with AK_DEBUG_UI (CMake option ENABLE_DEBUG_UI, Debug and
   * RelWithDebInfo builds); otherwise every function is empty, so the Engine
   * calls it the same way in every build.
   *
   * Input: it gets every SDL event through PollEvent::SetEventListener().
   * While ImGui wants the mouse or the keyboard (a window under the mouse, a
   * text field being edited), it tells PollEvent::SetInputCapture(), so the
   * game does not see those presses and widgets get no hover under it.
   *
   * Panels (View menu; which ones are open and the UI scale are kept in
   * config/imgui.ini with the window layout):
   * - Performance: FPS, frame-time and CPU-time graphs, fixed steps per
   *   frame, time controls (scale, game pause, freeze, step) and the running
   *   timers, what the Batch sent to the GPU, window / canvas sizes. Freeze /
   *   Step are also in the menu bar.
   * - Debug draw: overlays on top of the game (collision grid of the maps
   *   drawn this frame, bounding boxes, widget rectangles, the selected
   *   object, clip rectangles) and the visibility of each draw layer (see
   *   DebugView).
   * - Resources: the TextureArray layers (preview), the atlases and their
   *   regions, the standalone textures, and the shaders with hot reload.
   * - Console: the Logger messages (from the start of the program), with
   *   level and text filters.
   * - Scene: current scene and change to another, the objects of its pool
   *   (filter, visible toggle) and the Inspector of the selected one.
   *
   * Frame order (Engine::OnRun):
   * @code
   * PollEvent::ProcessPollEvents();   // events -> DebugUI::ProcessEvent()
   * debugUI.BeginFrame();             // new ImGui frame + input capture
   * game: inputs, fixed steps, update, render
   * Render::EndDraw();
   * debugUI.Render();                 // panels, then ImGui on top
   * Render::Present();
   * @endcode
   */
  class DebugUI
  {
    public:
      /// @brief Creates the debug UI (nothing is initialized until Init()).
      DebugUI() = default;

      /// @brief Default destructor. Call Shutdown() before: it needs the GL context.
      ~DebugUI() = default;

      DebugUI(const DebugUI&)            = delete;
      DebugUI& operator=(const DebugUI&) = delete;

      /**
       * @brief Creates the ImGui context and its SDL3 / OpenGL3 backends.
       *
       * Call it once the window and the GL context exist (after
       * Render::InitRenderContext()). It hooks itself to PollEvent.
       *
       * @return false if a backend failed (logged); the debug UI stays off.
       */
      bool Init(void);

      /// @brief Unhooks from PollEvent and destroys ImGui. Call it before the GL context goes away.
      void Shutdown(void);

      /**
       * @brief Receives an SDL event (set as PollEvent's listener by Init()).
       *
       * F1 toggles the debug UI; the rest goes to ImGui while it is shown.
       *
       * @param[in] event Event read by PollEvent.
       */
      void ProcessEvent(const SDL_Event& event);

      /// @brief Starts the ImGui frame and updates the input capture. Nothing if hidden.
      void BeginFrame(void);

      /// @brief Builds the panels and draws ImGui on top of the frame. Nothing if hidden.
      void Render(void);

      /// @brief How the debug UI is shown.
      enum class Mode
      {
        Hidden,    ///< Not shown: the game alone.
        Overlay,   ///< F1: panels over the game.
        Editor     ///< F2: the game in the "Game" panel, panels around it.
      };

      /**
       * @brief Changes the mode (F1 / F2 do the same).
       *
       * @param[in] mode New mode; Editor turns the offscreen game view on.
       */
      void SetMode(Mode mode);

      /// @brief The current mode.
      Mode GetMode(void) const { return m_mode; }

      /// @brief Shows (Overlay) or hides the debug UI.
      void SetVisible(bool visible);

      /// @brief Whether the debug UI is shown (any mode).
      bool IsVisible(void) const { return m_visible; }

    private:
      /// @brief Number of frames kept for the frame-time graph.
      static constexpr int FRAME_SAMPLES = 240;

      /// @brief The windows of the debug UI (dock space, menu, panels).
      void DrawPanels(void);

      /// @brief Menu bar: View (panels, UI scale, demo, hide) and the FPS.
      void DrawMenuBar(void);

      /// @brief Performance panel.
      void DrawPerformancePanel(void);

      /// @brief Scene panel: scene list and the pool of the current scene.
      void DrawScenePanel(void);

      /// @brief Inspector panel: the object selected in the Scene panel.
      void DrawInspectorPanel(void);

      /// @brief Debug draw panel: overlay toggles, the cameras and the draw layers.
      void DrawDebugDrawPanel(void);

      /**
       * @brief Cameras section of the Debug draw panel: every live Camera2D
       *        (DebugView::GetCameras()), select one, view through it, edit it.
       */
      void DrawCamerasSection(void);

      /**
       * @brief Name of a camera for the panel: its Camera2D::GetName(), or
       *        "Camera N", plus "main" if it is the current scene's m_camera.
       *
       * @param[in] camera The camera.
       * @param[in] index  Its position in DebugView::GetCameras().
       */
      std::string CameraLabel(const Camera2D* camera, size_t index) const;

      /**
       * @brief Draws the enabled overlays over the game image.
       *
       * @param[in] list   Where to draw: the background list (Overlay) or the Game panel's (Editor).
       * @param[in] origin Top-left of the game image, in ImGui coordinates.
       * @param[in] size   Size of the game image.
       */
      void DrawOverlays(ImDrawList* list, const ImVec2& origin, const ImVec2& size);

      /// @brief Game panel (Editor mode): the offscreen game view, input goes to the game over it.
      void DrawGamePanel(void);

      /**
       * @brief Window name of a panel in the current mode ("Name" or "Name##Editor").
       *
       * @param[in] name Panel name as shown.
       * @return The ImGui window name.
       */
      std::string Title(const char* name) const;

      /**
       * @brief The selected object: a pool object, or a child of one of its Panels.
       *
       * Drops the selection if the object (or the child) no longer exists.
       *
       * @return The object, or nullptr if nothing valid is selected.
       */
      Object* GetSelected(void);

      /**
       * @brief Selectable tree of a Panel's children (Inspector).
       *
       * @param[in] panel Panel whose children are listed.
       */
      void DrawChildTree(const Panel& panel);

      /**
       * @brief Game components of the object (ComponentSerializers), edited as JSON values.
       *
       * @param[in,out] obj Object shown in the Inspector.
       */
      void DrawGameComponents(Object& obj);

      /**
       * @brief List of every component of the object, with how it is saved
       *        (native, registered key, ignored or not saved).
       *
       * @param[in] obj Object shown in the Inspector.
       */
      void DrawComponentList(const Object& obj);

      /// @brief Resources panel: texture array, atlases, textures, shaders.
      void DrawResourcesPanel(void);

      /**
       * @brief Copies a TextureArray layer into m_previewTexture (only when needed).
       *
       * A layer of a 2D array cannot be shown by ImGui (it samples 2D
       * textures), so it is copied on the GPU with glCopyImageSubData.
       *
       * @param[in] layer Layer to show.
       * @param[in] force Copy even if that layer was already copied.
       */
      void UpdatePreview(int layer, bool force);

      /// @brief Console panel: the Logger messages.
      void DrawConsolePanel(void);

      /// @brief Brings the new Logger messages into m_logEntries (every frame, also hidden).
      void PullLog(void);

      /**
       * @brief Docks the panels as the first time (no imgui.ini yet, or View ->
       *        Reset layout): Performance + Debug draw and Scene on the left,
       *        Inspector on the right, Console + Resources at the bottom.
       *
       * @param[in] dockspaceId Dock space over the window.
       */
      void BuildDefaultLayout(unsigned int dockspaceId);

      /// @brief Registers the "[AKDebug]" section of imgui.ini (open panels, UI scale).
      void RegisterSettings(void);

      /// @brief Applies m_uiScale to the ImGui style.
      void ApplyScale(void);

      std::string m_iniPath;              ///< Where ImGui keeps the window layout (config/imgui.ini).
      bool        m_initialized = false;  ///< Init() succeeded.
      bool        m_visible     = false;  ///< Shown (F1).
      bool        m_frameBegun  = false;  ///< BeginFrame() started an ImGui frame that Render() must end.
      Mode        m_mode        = Mode::Hidden;    ///< Current mode (F1 / F2).
      bool        m_layoutDone[2] = {false, false};  ///< Default layout checked: [0] Overlay, [1] Editor.
      bool        m_gameHovered = false;  ///< The mouse is over the game image (Editor): not captured.
      bool        m_gameFitCanvas = true; ///< Game panel resized to it keeps the canvas aspect (bars around it).
      bool        m_gameMatchPanel = false; ///< Game panel: the game takes the panel size (else the window's, scaled).
      bool        m_resetLayout = false;  ///< View -> Reset layout: rebuild it at the start of the next frame.

      // | Settings (kept in imgui.ini)
      bool  m_showDemo        = false;    ///< ImGui demo window.
      bool  m_showPerformance = true;     ///< Performance panel.
      bool  m_showScene       = true;     ///< Scene panel.
      bool  m_showInspector   = true;     ///< Inspector panel.
      bool  m_showConsole     = true;     ///< Console panel.
      bool  m_showDebugDraw   = true;     ///< Debug draw panel.
      bool  m_showResources   = false;    ///< Resources panel.
      bool  m_drawGrid        = false;    ///< Overlay: solid cells of the collision grids.
      bool  m_drawBoxes       = false;    ///< Overlay: IBoundingBox of the objects.
      bool  m_drawWidgets     = false;    ///< Overlay: rectangles of the widgets.
      bool  m_drawSelected    = true;     ///< Overlay: outline of the selected object.
      bool  m_drawClips       = false;    ///< Overlay: clip rectangles (Panel scissors).
      bool  m_drawLights      = false;    ///< Overlay: radius and cone of every light.
      bool  m_drawCameras     = false;    ///< Overlay: view rectangle, dead zone and clamp of every camera.
      bool  m_logInfo         = true;     ///< Console shows INFO.
      bool  m_logDebug        = true;     ///< Console shows DEBUG.
      bool  m_logError        = true;     ///< Console shows ERROR / FATAL.
      float m_uiScale         = 1.0f;     ///< Font scale of the whole debug UI.

      // | Performance
      std::array<float, FRAME_SAMPLES> m_frameTimes{};  ///< Real frame times in ms (ring buffer).
      std::array<float, FRAME_SAMPLES> m_workTimes{};   ///< CPU work of each frame in ms (same slots).
      int                              m_frameIndex = 0;  ///< Next slot of both buffers.

      // | Resources
      unsigned int m_previewTexture = 0;    ///< GL 2D texture with a copy of one TextureArray layer.
      int          m_previewLayer   = 0;    ///< Layer chosen in the panel.
      int          m_previewCopied  = -1;   ///< Layer currently in m_previewTexture (-1: none).
      uint32_t     m_previewRevision = 0;   ///< TextureArray::GetRevision() when it was copied.
      float        m_previewZoom    = 2.0f;   ///< Preview size relative to the layer.
      std::string  m_selectedAtlas;         ///< Atlas whose regions are listed.

      // | Console
      static constexpr std::size_t CONSOLE_SIZE = 5000;   ///< Messages kept by the console.
      std::vector<LogEntry> m_logEntries;          ///< Messages shown (oldest first).
      uint64_t              m_logNextSeq  = 1;     ///< Next Logger sequence to pull.
      int                   m_logErrors   = 0;     ///< ERROR / FATAL not seen yet (menu bar badge).
      bool                  m_autoScroll  = true;  ///< Keep the console at the newest message.
      char                  m_logFilter[128] = {}; ///< Text filter of the console.

      // | Scene / Inspector
      const Scene* m_selectedScene = nullptr;   ///< Scene the selection belongs to (reset on change).
      ObjectID     m_selectedId    = NULL_ID;   ///< Object selected in the Scene panel.
      Camera2D*    m_selectedCamera = nullptr;  ///< Camera selected in the Debug draw panel (checked alive each use).
      Widget*      m_selectedChild = nullptr;   ///< Child of a Panel of m_selectedId (checked before use).
      int          m_sceneChoice   = 0;         ///< Index in the scene combo.
      char         m_filter[64]    = {};        ///< Name filter of the object list.
  };
}
