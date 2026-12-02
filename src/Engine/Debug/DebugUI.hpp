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

namespace ENG
{
  class Object;
  class Scene;

  /**
   * @brief Debug UI of the engine (Dear ImGui), outside the game.
   *
   * It is not part of the game UI: it is not a Widget, it does not live in a
   * pool and it is drawn after the whole frame, on top of everything, in
   * window pixels (not in the UI canvas). F1 shows / hides it.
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
   *   frame, what the Batch sent to the GPU, window / canvas sizes.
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

      /// @brief Shows or hides the debug UI (F1 does the same).
      void SetVisible(bool visible);

      /// @brief Whether the debug UI is shown.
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

      /// @brief Console panel: the Logger messages.
      void DrawConsolePanel(void);

      /// @brief Brings the new Logger messages into m_logEntries (every frame, also hidden).
      void PullLog(void);

      /**
       * @brief Docks the panels the first time (no imgui.ini yet): Performance
       *        and Scene on the left, Inspector on the right, Console at the bottom.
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
      bool        m_layoutDone  = false;  ///< The default layout was checked (BuildDefaultLayout()).

      // | Settings (kept in imgui.ini)
      bool  m_showDemo        = false;    ///< ImGui demo window.
      bool  m_showPerformance = true;     ///< Performance panel.
      bool  m_showScene       = true;     ///< Scene panel.
      bool  m_showInspector   = true;     ///< Inspector panel.
      bool  m_showConsole     = true;     ///< Console panel.
      bool  m_logInfo         = true;     ///< Console shows INFO.
      bool  m_logDebug        = true;     ///< Console shows DEBUG.
      bool  m_logError        = true;     ///< Console shows ERROR / FATAL.
      float m_uiScale         = 1.0f;     ///< Font scale of the whole debug UI.

      // | Performance
      std::array<float, FRAME_SAMPLES> m_frameTimes{};  ///< Real frame times in ms (ring buffer).
      std::array<float, FRAME_SAMPLES> m_workTimes{};   ///< CPU work of each frame in ms (same slots).
      int                              m_frameIndex = 0;  ///< Next slot of both buffers.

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
      int          m_sceneChoice   = 0;         ///< Index in the scene combo.
      char         m_filter[64]    = {};        ///< Name filter of the object list.
  };
}
