// | -------------------------------
#include "DebugUI.hpp"
// | -------------------------------
#include "SDL3/SDL_events.h"
#include "SDL3/SDL_misc.h"
#include "SDL3/SDL_error.h"
// | -------------------------------

#if defined(AK_DEBUG_UI)
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Component/ComponentSerializers.hpp"
#include "Engine/Debug/DebugView.hpp"
#include "Engine/Events/EventQueue.hpp"
#include "Engine/GUI/Panel.hpp"
#include "Engine/GUI/Widget.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Layer/Scene.hpp"
#include "Engine/Map/CollisionGrid.hpp"
#include "Engine/Map/SceneMap.hpp"
#include "Engine/Map/TileMap/TileMap.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Batching/TextureArray.hpp"
#include "Engine/Render/Camera/Camera2D.hpp"
#include "Engine/Render/Image/AtlasData.hpp"
#include "Engine/Render/Image/Image.hpp"
#include "Engine/Render/Image/SpriteTransform.hpp"
#include "Engine/Render/Shaders/Shader.hpp"
#include "Engine/Render/Layers.hpp"
#include "Engine/Render/Light/Lighting.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Render/RenderSpace.hpp"
#include "Engine/Services/ClockManager.hpp"
#include "Engine/Services/AssetsManager.hpp"
#include "Engine/Services/ScenesManager.hpp"
#include "Engine/Services/ShaderManager.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Services/TimeMode.hpp"
#include "Engine/Services/TimerManager.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Path.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/TypeName.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl3.h"
#include "imgui_internal.h"   // ImGuiSettingsHandler (our section of imgui.ini)
#include "SDL3/SDL_keycode.h"
#include "SDL3/SDL_mouse.h"
#include "SDL3/SDL_video.h"
#include "nlohmann/json.hpp"
#include <glad/glad.h>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/ext/vector_float4.hpp>
#include <glm/trigonometric.hpp>
// | -------------------------------
#include <algorithm>
#include <cfloat>
#include <map>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <typeindex>
#include <vector>
// | -------------------------------

namespace
{
  const char* const WIDGET_STATES[] = {"Normal", "Hover", "Pressed", "Focused", "Disabled"};
  const char* const ANCHORS[] = {"None", "TopLeft", "Top", "TopRight", "Left", "Center",
                                 "Right", "BottomLeft", "Bottom", "BottomRight"};
  const char* const SPACES[] = {"World", "Screen"};
  const char* const BODY_TYPES[] = {"Static", "Kinematic", "Dynamic"};   // BodyType order

  /// Inspector section with an arrow to fold it; open by default. Returns whether it is open.
  bool Section(const char* name)
  {
    return ImGui::CollapsingHeader(name, ImGuiTreeNodeFlags_DefaultOpen);
  }

  /// Name of a LAYER_* constant (Layers.hpp), or nullptr.
  const char* LayerName(int layer)
  {
    switch (layer)
    {
      case LAYER_GROUND:    return "GROUND";
      case LAYER_COLLISION: return "COLLISION";
      case LAYER_WORLD:     return "WORLD";
      case LAYER_PLAYER:    return "PLAYER";
      case LAYER_MIDDLE:    return "MIDDLE";
      case LAYER_TOP:       return "TOP";
      case LAYER_FX:        return "FX";
      case LAYER_UI_BG:     return "UI_BG";
      case LAYER_UI:        return "UI";
      case LAYER_MAX:       return "MAX";
      default:              return nullptr;
    }
  }

  /// Where the game image is, in ImGui coordinates (set by DrawOverlays()): the whole
  /// window in Overlay mode, the image of the Game panel in Editor mode.
  ImVec2 s_targetOrigin{0.0f, 0.0f};
  ImVec2 s_targetSize{0.0f, 0.0f};

  /// World / canvas units -> ImGui coordinates (window points), through a view-projection.
  ImVec2 Project(const glm::mat4& viewProj, float x, float y)
  {
    const glm::vec4 clip = viewProj * glm::vec4(x, y, 0.0f, 1.0f);
    return {s_targetOrigin.x + (clip.x / clip.w * 0.5f + 0.5f) * s_targetSize.x,
            s_targetOrigin.y + (0.5f - clip.y / clip.w * 0.5f) * s_targetSize.y};
  }

  /// View-projection of a render space: the camera for World (canvas if none), the canvas for Screen.
  glm::mat4 SpaceViewProj(ENG::RenderSpace space, const ENG::Camera2D* camera)
  {
    if (space == ENG::RenderSpace::World && camera)
      return camera->GetViewProjectionMatrix();
    return ENG::Render::Get().GetCanvasProjection();
  }

  /// Outline of a rectangle (4 projected corners, so a rotated camera is drawn right).
  void DrawRect(ImDrawList* list, const glm::mat4& viewProj, const ENG::Rectangle& r, ImU32 color,
                float thickness = 1.0f)
  {
    const ImVec2 points[4] = {Project(viewProj, r.x, r.y), Project(viewProj, r.x + r.w, r.y),
                              Project(viewProj, r.x + r.w, r.y + r.h), Project(viewProj, r.x, r.y + r.h)};
    list->AddPolyline(points, 4, color, ImDrawFlags_Closed, thickness);
  }

  /// Whether @p child is @p panel or is inside it (any depth).
  bool ContainsWidget(const ENG::Panel& panel, const ENG::Widget* child)
  {
    for (size_t i = 0; i < panel.GetChildCount(); ++i)
    {
      const ENG::Widget* w = panel.GetChildAt(i);
      if (w == child)
        return true;
      if (const auto* inner = dynamic_cast<const ENG::Panel*>(w); inner && ContainsWidget(*inner, child))
        return true;
    }
    return false;
  }

  /// "global", or the owners of an asset (scene IDs; "?" for an owner that is not a scene).
  void DrawAssetOwner(const ENG::AssetsManager::AssetUse* use)
  {
    if (!use)
    {
      ImGui::TextDisabled("-");
      return;
    }
    std::string text = use->m_permanent ? "global" : "";
    for (const void* owner : use->m_owners)
    {
      const std::string id = ENG::Services::Scenes().FindSceneID(owner);
      text += (text.empty() ? "" : ", ") + (id.empty() ? std::string("?") : id);
    }
    ImGui::TextUnformatted(text.c_str());
  }
}

namespace ENG
{
  // | ====================================================== |
  // | Lifetime                                               |
  // | ====================================================== |
  bool DebugUI::Init(void)
  {
    if (m_initialized)
      return true;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    // No keyboard navigation: a focused debug window would keep the keyboard
    // from the game. The keyboard is only taken while a text field is edited.
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    // The layout is kept in the user folder, next to the player's eng.json.
    m_iniPath      = (Path::Get().UserPath / "imgui.ini").string();
    io.IniFilename = m_iniPath.c_str();
    ImGui::StyleColorsDark();
    RegisterSettings();   // before the first NewFrame(), which reads imgui.ini

    auto& render = Render::Get();
    if (!ImGui_ImplSDL3_InitForOpenGL(render.GetWindow(), render.GetGLContext()))
    {
      LOG_ERROR("DebugUI: ImGui SDL3 backend failed, debug UI disabled");
      ImGui::DestroyContext();
      return false;
    }
    if (!ImGui_ImplOpenGL3_Init("#version 460"))
    {
      LOG_ERROR("DebugUI: ImGui OpenGL3 backend failed, debug UI disabled");
      ImGui_ImplSDL3_Shutdown();
      ImGui::DestroyContext();
      return false;
    }

    PollEvent::Get().SetEventListener([this](const SDL_Event& event) { ProcessEvent(event); });
    m_initialized = true;
    LOG_INFO("DebugUI (Dear ImGui " + std::string(IMGUI_VERSION) + ") ready, F1 to show it");
    return true;
  }

  void DebugUI::Shutdown(void)
  {
    if (!m_initialized)
      return;

    auto& pollEvent = PollEvent::Get();
    pollEvent.SetEventListener(nullptr);
    pollEvent.SetInputCapture(false, false);
    if (m_frameBegun)
    {
      ImGui::EndFrame();
      m_frameBegun = false;
    }
    if (m_previewTexture != 0)
    {
      glDeleteTextures(1, &m_previewTexture);
      m_previewTexture = 0;
    }
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    m_initialized = false;
    m_visible     = false;
  }

  // | ====================================================== |
  // | Frame                                                  |
  // | ====================================================== |
  void DebugUI::ProcessEvent(const SDL_Event& event)
  {
    if (!m_initialized)
      return;

    if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
    {
      // F1 / F2 open their mode, close it if it is the current one, or switch between them.
      if (event.key.key == SDLK_F1)
      {
        SetMode(m_mode == Mode::Overlay ? Mode::Hidden : Mode::Overlay);
        return;
      }
      if (event.key.key == SDLK_F2)
      {
        SetMode(m_mode == Mode::Editor ? Mode::Hidden : Mode::Editor);
        return;
      }
    }
    // Hidden: ImGui gets nothing (its event queue would grow until it is shown).
    if (m_visible)
      ImGui_ImplSDL3_ProcessEvent(&event);
  }

  void DebugUI::BeginFrame(void)
  {
    if (!m_initialized)
      return;

    // Frame times are recorded while hidden too: the graph has history when F1 shows it.
    // Both refer to the frame that just ended (EndFrameWork() ran before its swap).
    m_frameTimes[m_frameIndex] = Services::Clock().GetRawDT() * 1000.0f;
    m_workTimes[m_frameIndex]  = Services::Clock().GetWorkTime() * 1000.0f;
    m_frameIndex               = (m_frameIndex + 1) % FRAME_SAMPLES;
    PullLog();
    DebugView::BeginFrame();   // the frame notes what it draws for the overlays

    if (!m_visible)
      return;

    ApplyScale();
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    m_frameBegun = true;

    // What ImGui wants (a window under the mouse, a text field being edited)
    // is hidden from the game from the next events on.
    const ImGuiIO& io = ImGui::GetIO();
    // Over the Game panel's image (Editor) the mouse belongs to the game.
    PollEvent::Get().SetInputCapture(io.WantCaptureMouse && !m_gameHovered, io.WantCaptureKeyboard);
  }

  void DebugUI::Render(void)
  {
    if (!m_frameBegun)
      return;

    // Built after the game's frame, so the panels show this frame's state.
    DrawPanels();
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());   // saves and restores the GL state
    m_frameBegun = false;
  }

  void DebugUI::SetVisible(bool visible)
  {
    SetMode(visible ? Mode::Overlay : Mode::Hidden);
  }

  void DebugUI::SetMode(Mode mode)
  {
    if (!m_initialized || m_mode == mode)
      return;
    const bool wasVisible = m_visible;
    m_mode        = mode;
    m_visible     = mode != Mode::Hidden;
    m_gameHovered = false;
    DebugView::SetEnabled(m_visible);   // hidden layers only while the debug UI is shown
    // Editor: the game goes to a texture shown in the Game panel (from the next frame).
    ENG::Render::Get().SetGameView(mode == Mode::Editor);
    PollEvent::Get().SetInputCapture(false, false);   // recomputed by the next BeginFrame()
    if (m_visible == wasVisible)
      return;

    if (m_visible)
    {
      // Keys / buttons held when it was hidden never got their release: start clean.
      ImGuiIO& io = ImGui::GetIO();
      io.ClearInputKeys();
      io.ClearInputMouse();
    }
    else
    {
      // Give everything back to the game, and the cursor ImGui may have changed.
      SDL_SetCursor(SDL_GetDefaultCursor());
    }
  }

  // | ====================================================== |
  // | Panels                                                 |
  // | ====================================================== |
  void DebugUI::DrawPanels(void)
  {
    // Dock space over the whole window. Overlay: the central part is see-through,
    // so the game stays visible and gets the mouse there. Editor: a dock space of
    // its own (its own layout), with the Game panel in the middle.
    const bool    editor      = m_mode == Mode::Editor;
    const ImGuiID overlayId   = ImHashStr("AKOverlayDockSpace");
    const ImGuiID editorId    = ImHashStr("AKEditorDockSpace");
    const ImGuiID dockspaceId = editor ? editorId : overlayId;
    const ImGuiID otherId     = editor ? overlayId : editorId;
    // Only when imgui.ini has no layout for this mode yet (checked before the dock
    // space is submitted, which creates it); afterwards the user's layout is kept.
    const bool firstLayout = !m_layoutDone[editor ? 1 : 0] && !ImGui::DockBuilderGetNode(dockspaceId);
    m_layoutDone[editor ? 1 : 0] = true;
    ImGui::DockSpaceOverViewport(dockspaceId, nullptr,
                                 editor ? ImGuiDockNodeFlags_None : ImGuiDockNodeFlags_PassthruCentralNode);
    // The other mode's dock space is not drawn, but it must stay alive or ImGui
    // undocks its windows and its layout is lost.
    if (ImGui::DockBuilderGetNode(otherId))
      ImGui::DockSpace(otherId, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_KeepAliveOnly);
    if (firstLayout)
      BuildDefaultLayout(dockspaceId);
    if (m_resetLayout)
    {
      // As the first run: the default panels open, docked in their places.
      m_resetLayout     = false;
      m_showPerformance = true;
      m_showScene       = true;
      m_showInspector   = true;
      m_showConsole     = true;
      m_showDebugDraw   = true;
      m_showResources   = false;
      m_showDemo        = false;
      BuildDefaultLayout(dockspaceId);
      ImGui::MarkIniSettingsDirty();
    }

    DrawMenuBar();
    if (editor)
      DrawGamePanel();   // the overlays go on its image
    else
      DrawOverlays(ImGui::GetBackgroundDrawList(), ImVec2(0.0f, 0.0f), ImGui::GetIO().DisplaySize);
    if (m_showDebugDraw)
      DrawDebugDrawPanel();
    if (m_showPerformance)
      DrawPerformancePanel();
    if (m_showScene)
      DrawScenePanel();
    if (m_showInspector)
      DrawInspectorPanel();
    if (m_showConsole)
      DrawConsolePanel();
    if (m_showResources)
      DrawResourcesPanel();
    if (m_showDemo)
      ImGui::ShowDemoWindow(&m_showDemo);
  }

  void DebugUI::DrawMenuBar(void)
  {
    if (!ImGui::BeginMainMenuBar())
      return;

    if (ImGui::BeginMenu("View"))
    {
      bool changed = false;
      changed |= ImGui::MenuItem("Performance", nullptr, &m_showPerformance);
      changed |= ImGui::MenuItem("Scene", nullptr, &m_showScene);
      changed |= ImGui::MenuItem("Inspector", nullptr, &m_showInspector);
      changed |= ImGui::MenuItem("Console", nullptr, &m_showConsole);
      changed |= ImGui::MenuItem("Debug draw", nullptr, &m_showDebugDraw);
      changed |= ImGui::MenuItem("Resources", nullptr, &m_showResources);
      ImGui::Separator();
      ImGui::SetNextItemWidth(120.0f);
      changed |= ImGui::SliderFloat("UI scale", &m_uiScale, 0.5f, 3.0f, "%.2f");
      ImGui::Separator();
      changed |= ImGui::MenuItem("ImGui demo", nullptr, &m_showDemo);
      ImGui::Separator();
      if (ImGui::MenuItem("Overlay mode", "F1", m_mode == Mode::Overlay))
        SetMode(Mode::Overlay);
      if (ImGui::MenuItem("Editor mode", "F2", m_mode == Mode::Editor))
        SetMode(Mode::Editor);
      if (m_mode == Mode::Editor)
      {
        // Default: the game keeps the window's resolution and the panel shows it scaled.
        changed |= ImGui::MenuItem("Game: resize to the panel", nullptr, &m_gameMatchPanel);
        if (ImGui::IsItemHovered())
          ImGui::SetTooltip("Off: the game is drawn at the window's resolution and scaled into the\n"
                            "panel (it looks as in the real window). On: the game takes the panel's\n"
                            "size (a smaller panel shows less of the world).");
        if (m_gameMatchPanel)
          changed |= ImGui::MenuItem("Game: keep canvas aspect", nullptr, &m_gameFitCanvas);
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Reset layout"))
        m_resetLayout = true;   // applied next frame, before the windows are submitted
      ImGui::Separator();
      // Where the player's files go (eng.json, input.json, imgui.ini, saves/).
      if (ImGui::MenuItem("Open user folder"))
      {
        const std::string url = "file://" + Path::Get().UserPath.generic_string();
        if (!SDL_OpenURL(url.c_str()))
          LOG_ERROR("DebugUI: cannot open " + url + " (" + SDL_GetError() + ")");
      }
      if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s%s", Path::Get().UserPath.string().c_str(), Path::Get().IsPortable() ? " (portable)" : "");
      ImGui::Separator();
      if (ImGui::MenuItem("Hide", m_mode == Mode::Editor ? "F2" : "F1"))
        SetMode(Mode::Hidden);
      ImGui::EndMenu();
      if (changed)
        ImGui::MarkIniSettingsDirty();   // our [AKDebug] section is saved with the layout
    }
    ImGui::Separator();
    // Time controls, always at hand: freeze the whole game and step it one fixed step.
    auto& clock = Services::Clock();
    if (ImGui::MenuItem(clock.IsDebugPaused() ? "Resume" : "Freeze", nullptr, clock.IsDebugPaused()))
      clock.SetDebugPaused(!clock.IsDebugPaused());
    if (ImGui::MenuItem("Step", nullptr, false, clock.IsDebugPaused() || clock.IsPaused()))
      clock.StepFrame();
    if (clock.IsPaused())
      ImGui::TextDisabled("(game paused)");
    if (clock.GetTimeScale() != 1.0f)
      ImGui::TextDisabled("x%.2f", clock.GetTimeScale());
    ImGui::Separator();
    const float fps   = clock.GetFPS();
    ImGui::Text("%.1f FPS (%.2f ms)  CPU %.2f ms", fps, fps > 0.0f ? 1000.0f / fps : 0.0f,
                clock.GetWorkTime() * 1000.0f);
    // Errors logged since the console was last looked at: a click opens it.
    if (m_logErrors > 0)
    {
      ImGui::Separator();
      ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.35f, 0.35f, 1.0f));
      char label[32];
      std::snprintf(label, sizeof(label), "%d error%s", m_logErrors, m_logErrors == 1 ? "" : "s");
      if (ImGui::MenuItem(label))
      {
        m_showConsole = true;
        m_logError    = true;
        ImGui::SetWindowFocus(Title("Console").c_str());
      }
      ImGui::PopStyleColor();
    }
    ImGui::EndMainMenuBar();
  }

  // | ====================================================== |
  // | Performance                                            |
  // | ====================================================== |
  void DebugUI::DrawPerformancePanel(void)
  {
    ImGui::SetNextWindowSize({360.0f, 340.0f}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(Title("Performance").c_str(), &m_showPerformance))
    {
      ImGui::End();
      return;
    }

    auto& clock = Services::Clock();
    const float fps = clock.GetFPS();
    ImGui::Text("FPS: %.1f   frame: %.2f ms", fps, clock.GetRawDT() * 1000.0f);

    // Frame-time graph: the last FRAME_SAMPLES frames, oldest on the left.
    float minMs = m_frameTimes[0], maxMs = m_frameTimes[0], sumMs = 0.0f;
    for (const float ms : m_frameTimes)
    {
      minMs = std::min(minMs, ms);
      maxMs = std::max(maxMs, ms);
      sumMs += ms;
    }
    const float avgMs = sumMs / static_cast<float>(FRAME_SAMPLES);
    char overlay[48];
    std::snprintf(overlay, sizeof(overlay), "avg %.2f ms", avgMs);
    // Scale at least to 33 ms (30 FPS), so a steady 60/120 FPS line is not stretched.
    ImGui::PlotLines("##frametime", m_frameTimes.data(), FRAME_SAMPLES, m_frameIndex, overlay,
                     0.0f, std::max(33.3f, maxMs), ImVec2(-1.0f, 80.0f));
    ImGui::Text("min %.2f  max %.2f ms", minMs, maxMs);

    // CPU work: the frame without the wait of the swap (V-Sync). This is the real margin.
    ImGui::SeparatorText("CPU (frame work)");
    float maxWork = 0.0f, sumWork = 0.0f;
    for (const float ms : m_workTimes)
    {
      maxWork = std::max(maxWork, ms);
      sumWork += ms;
    }
    const float avgWork = sumWork / static_cast<float>(FRAME_SAMPLES);
    std::snprintf(overlay, sizeof(overlay), "avg %.2f ms", avgWork);
    ImGui::PlotLines("##worktime", m_workTimes.data(), FRAME_SAMPLES, m_frameIndex, overlay, 0.0f,
                     std::max(avgMs, maxWork), ImVec2(-1.0f, 60.0f));
    ImGui::Text("now %.2f  max %.2f ms", clock.GetWorkTime() * 1000.0f, maxWork);
    if (avgMs > 0.0f)
      ImGui::Text("Busy %.0f%% of the frame (rest: V-Sync wait)", 100.0f * avgWork / avgMs);

    ImGui::SeparatorText("Fixed step");
    ImGui::Text("Steps this frame: %d / %d", clock.GetFixedSteps(), ClockManager::MAX_FIXED_STEPS);
    ImGui::Text("Alpha: %.2f   dt: %.2f ms (max %.0f)", clock.GetFixedAlpha(), clock.GetDT() * 1000.0f,
                ClockManager::MAX_DT * 1000.0f);

    ImGui::SeparatorText("Time");
    {
      float scale = clock.GetTimeScale();
      ImGui::SetNextItemWidth(-60.0f);
      if (ImGui::SliderFloat("Scale", &scale, 0.0f, ClockManager::MAX_TIME_SCALE, "x%.2f"))
        clock.SetTimeScale(scale);
      for (const float preset : {0.1f, 0.25f, 0.5f, 1.0f, 2.0f})
      {
        char label[16];
        std::snprintf(label, sizeof(label), "x%g", preset);
        if (ImGui::SmallButton(label))
          clock.SetTimeScale(preset);
        ImGui::SameLine();
      }
      ImGui::NewLine();

      bool paused = clock.IsPaused();
      if (ImGui::Checkbox("Game pause", &paused))
        clock.SetPaused(paused);
      ImGui::SetItemTooltip("ClockManager::SetPaused: game time stops, the UI goes on.");
      ImGui::SameLine();
      bool frozen = clock.IsDebugPaused();
      if (ImGui::Checkbox("Freeze", &frozen))
        clock.SetDebugPaused(frozen);
      ImGui::SetItemTooltip("ClockManager::SetDebugPaused: real time stops too (UI included).");
      ImGui::SameLine();
      ImGui::BeginDisabled(!paused && !frozen);
      if (ImGui::SmallButton("Step"))
        clock.StepFrame();
      ImGui::EndDisabled();

      ImGui::Text("Game time: %.2f s   dt %.2f ms", clock.GetTime(), clock.GetDT() * 1000.0f);
      ImGui::Text("Real time: %.2f s   dt %.2f ms", clock.GetUnscaledTime(),
                  clock.GetUnscaledDT() * 1000.0f);

      // Running timers / tweens
      std::vector<TimerManager::Info> timers;
      clock.Timers().GetInfo(timers);
      if (ImGui::TreeNode("##timers", "Timers / tweens: %zu", timers.size()))
      {
        constexpr ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV |
                                          ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit;
        const float height = ImGui::GetTextLineHeightWithSpacing() * 8.0f;
        if (!timers.empty() && ImGui::BeginTable("##timerTable", 6, flags, ImVec2(0.0f, height)))
        {
          ImGui::TableSetupScrollFreeze(0, 1);
          ImGui::TableSetupColumn("ID");
          ImGui::TableSetupColumn("Kind");
          ImGui::TableSetupColumn("Clock");
          ImGui::TableSetupColumn("Left (s)");
          ImGui::TableSetupColumn("Loops");
          ImGui::TableSetupColumn("Owner", ImGuiTableColumnFlags_WidthStretch);
          ImGui::TableHeadersRow();
          for (const TimerManager::Info& t : timers)
          {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("%u", t.m_id);
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(t.m_tween ? "tween" : "timer");
            ImGui::TableNextColumn();
            ImGui::Text("%s%s", t.m_time == TimeMode::Scaled ? "game" : "real",
                        t.m_paused ? " (p)" : "");
            ImGui::TableNextColumn();
            ImGui::Text("%.2f", t.m_remaining);
            ImGui::TableNextColumn();
            if (t.m_loopsLeft == 0)
              ImGui::TextUnformatted("inf");
            else
              ImGui::Text("%d", t.m_loopsLeft);
            ImGui::TableNextColumn();
            if (t.m_owner)
              ImGui::Text("%p", t.m_owner);
            else
              ImGui::TextDisabled("global");
          }
          ImGui::EndTable();
        }
        ImGui::TreePop();
      }
    }

    // Events of the current scene (its last Dispatch: this frame's).
    if (const Scene* scene = Services::Scenes().GetCurrent())
    {
      ImGui::SeparatorText("Events (last frame)");
      const EventQueue&        events = scene->m_events;
      const EventQueue::Stats& es     = events.GetStats();
      ImGui::Text("Delivered:   %zu in %d pass(es)", es.m_delivered, es.m_passes);
      if (es.m_carried > 0)
        ImGui::TextColored({1.0f, 0.4f, 0.3f, 1.0f}, "Carried to next frame: %zu (cascade limit)", es.m_carried);
      ImGui::Text("Subscribers: %zu   types: %zu", events.GetSubscriberCount(), events.GetTypeCount());
    }

    ImGui::SeparatorText("Batch (last frame)");
    const Batch::FrameStats& stats = Render::Get().GetBatcher().GetFrameStats();
    ImGui::Text("Draw calls: %u", stats.m_drawCalls);
    ImGui::Text("Vertices:   %u", stats.m_vertices);
    ImGui::Text("Triangles:  %u", stats.m_indices / 3);

    ImGui::SeparatorText("Window");
    const auto& render = Render::Get();
    const Vector2 screen = render.GetScreenSize();
    const Vector2 pixels = render.GetPixelSize();
    const Vector2 canvas = render.GetCanvasSize();
    ImGui::Text("Window: %.0f x %.0f (pixels %.0f x %.0f)", screen.x, screen.y, pixels.x, pixels.y);
    ImGui::Text("Canvas: %.0f x %.0f (scale %.3f)", canvas.x, canvas.y, render.GetCanvasScale());
    ImGui::End();
  }

  // | ====================================================== |
  // | Scene                                                  |
  // | ====================================================== |
  void DebugUI::DrawScenePanel(void)
  {
    ImGui::SetNextWindowSize({460.0f, 420.0f}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(Title("Scene").c_str(), &m_showScene))
    {
      ImGui::End();
      return;
    }

    auto&  scenes  = Services::Scenes();
    Scene* current = scenes.GetCurrent();

    // Scene list: the change goes through the normal deferred path (SetPendingScene).
    const std::vector<std::string> ids = scenes.GetSceneIDs();
    if (!ids.empty())
    {
      m_sceneChoice = std::clamp(m_sceneChoice, 0, static_cast<int>(ids.size()) - 1);
      ImGui::SetNextItemWidth(180.0f);
      if (ImGui::BeginCombo("##scenes", ids[m_sceneChoice].c_str()))
      {
        for (int i = 0; i < static_cast<int>(ids.size()); ++i)
        {
          const bool isCurrent = current && ids[i] == current->GetSceneID();
          std::string label = ids[i] + (isCurrent ? "  (current)" : "");
          if (ImGui::Selectable(label.c_str(), i == m_sceneChoice))
            m_sceneChoice = i;
        }
        ImGui::EndCombo();
      }
      ImGui::SameLine();
      if (ImGui::Button("Go to"))
        scenes.SetPendingScene(ids[m_sceneChoice], {.m_transition = TRANSITION_NONE});
      ImGui::SameLine();
      if (current && ImGui::Button("Restart"))
        // Same ID = Destroy() + Init(). At once: a fade would not run while frozen.
        scenes.SetPendingScene(current->GetSceneID(), {.m_transition = TRANSITION_NONE});
    }
    ImGui::Text("Current: %s", current ? current->GetSceneID().c_str() : "(none)");
    if (scenes.HasPendingScene())
    {
      ImGui::SameLine();
      ImGui::TextDisabled("-> pending: %s", scenes.GetPendingScene().c_str());
    }

    if (!current)
    {
      ImGui::End();
      return;
    }

    // A selection belongs to its scene.
    if (m_selectedScene != current)
    {
      m_selectedScene = current;
      m_selectedId    = NULL_ID;
      m_selectedChild = nullptr;
    }

    ObjectPool& pool = current->m_pool;
    ImGui::SeparatorText("Objects");
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint("##filter", "Filter by name (inc,-exc)", m_filter, sizeof(m_filter));
    const ImGuiTextFilter filter(m_filter);

    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV |
                                  ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable;
    if (ImGui::BeginTable("##pool", 6, flags, ImVec2(0.0f, ImGui::GetContentRegionAvail().y)))
    {
      ImGui::TableSetupScrollFreeze(0, 1);
      ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed);
      ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
      ImGui::TableSetupColumn("Tag", ImGuiTableColumnFlags_WidthFixed);
      ImGui::TableSetupColumn("Layer", ImGuiTableColumnFlags_WidthFixed);
      ImGui::TableSetupColumn("Space", ImGuiTableColumnFlags_WidthFixed);
      ImGui::TableSetupColumn("Vis", ImGuiTableColumnFlags_WidthFixed);
      ImGui::TableHeadersRow();

      for (const ObjectID id : pool.GetAllIDs())
      {
        Object* obj = pool.Get(id);
        if (!obj || !filter.PassFilter(obj->GetName().c_str()))
          continue;

        ImGui::PushID(static_cast<int>(id));
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        char idText[16];
        std::snprintf(idText, sizeof(idText), "%u", id);
        // The whole row selects the object, except the Vis checkbox. Clicking the selected
        // row again deselects it (with a Panel child selected, it goes back to the panel).
        if (ImGui::Selectable(idText, m_selectedId == id,
                              ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap))
        {
          m_selectedId    = (m_selectedId == id && !m_selectedChild) ? NULL_ID : id;
          m_selectedChild = nullptr;
        }
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(obj->GetName().c_str());
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(obj->GetTag().c_str());
        ImGui::TableNextColumn();
        ImGui::Text("%u", static_cast<unsigned>(obj->GetLayer()));
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(SPACES[static_cast<int>(obj->GetRenderSpace())]);
        ImGui::TableNextColumn();
        bool visible = obj->IsVisible();
        if (ImGui::Checkbox("##vis", &visible))
          obj->SetVisible(visible);
        ImGui::PopID();
      }
      ImGui::EndTable();
    }
    ImGui::End();
  }

  // | ====================================================== |
  // | Inspector                                              |
  // | ====================================================== |
  void DebugUI::DrawInspectorPanel(void)
  {
    ImGui::SetNextWindowSize({360.0f, 460.0f}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(Title("Inspector").c_str(), &m_showInspector))
    {
      ImGui::End();
      return;
    }

    Object* obj = GetSelected();
    if (!obj)
    {
      ImGui::TextDisabled("Select an object in the Scene panel.");
      ImGui::End();
      return;
    }

    ImGui::Text("%s", obj->GetName().c_str());
    ImGui::SameLine();
    if (ImGui::SmallButton("Deselect"))
    {
      m_selectedId    = NULL_ID;
      m_selectedChild = nullptr;
      ImGui::End();
      return;
    }
    if (m_selectedChild)
    {
      // A child of a Panel: not in the pool, reached through its parents.
      ImGui::TextDisabled("child of '%s'   tag '%s'", m_selectedChild->GetParent()->GetName().c_str(),
                          obj->GetTag().c_str());
      ImGui::SameLine();
      if (ImGui::SmallButton("Parent"))
      {
        Panel* parent   = m_selectedChild->GetParent();
        // GetSelected() checked that the selection belongs to the current scene.
        const Object* root = Services::Scenes().GetCurrent()->m_pool.Get(m_selectedId);
        m_selectedChild    = (parent == root) ? nullptr : parent;
      }
    }
    else
      ImGui::TextDisabled("ID %u   tag '%s'", m_selectedId, obj->GetTag().c_str());

    // | Object
    ImGui::SeparatorText("Object");
    Vector2 position = obj->GetPosition();
    if (ImGui::DragFloat2("Position", &position.x, 1.0f))
    {
      obj->SetPosition(position);
      obj->UpdateRenderPosition();   // placed at once: do not slide (render interpolation)
    }
    float angle = obj->GetAngle();
    if (ImGui::DragFloat("Angle", &angle, 1.0f, -360.0f, 360.0f, "%.1f deg"))
    {
      obj->SetAngle(angle);
      obj->UpdateRenderPosition();   // turned at once: no interpolation
    }
    Vector2 scale = obj->GetScale();
    if (ImGui::DragFloat2("Scale", &scale.x, 0.01f, -16.0f, 16.0f, "%.2f"))
      obj->SetScale(scale);
    int layer = obj->GetLayer();
    if (ImGui::SliderInt("Layer", &layer, 0, 255))
      obj->SetLayer(static_cast<uint8_t>(layer));
    int space = static_cast<int>(obj->GetRenderSpace());
    if (ImGui::Combo("Space", &space, SPACES, IM_ARRAYSIZE(SPACES)))
      obj->SetRenderSpace(static_cast<RenderSpace>(space));
    bool visible = obj->IsVisible();
    if (ImGui::Checkbox("Visible", &visible))
      obj->SetVisible(visible);

    DrawComponentList(*obj);

    // | Components (the native ones; game components: DrawGameComponents)
    if (auto* box = obj->GetComponent<IBoundingBox>(); box && Section("IBoundingBox"))
    {
      Vector2 size = box->GetSize();
      if (ImGui::DragFloat2("Size", &size.x, 1.0f, 0.0f, 100000.0f))
        box->ChangeSize(size);
      ImGui::Text("Offset: %.1f, %.1f", box->GetOffset().x, box->GetOffset().y);
      bool trigger = box->IsTrigger();
      if (ImGui::Checkbox("Trigger", &trigger))
        box->SetTrigger(trigger);
      ImGui::Text("Category: 0x%08X  Mask: 0x%08X", box->GetCategory(), box->GetMask());
    }
    if (auto* color = obj->GetComponent<IColor>(); color && Section("IColor"))
    {
      const Color& c = color->GetColor();
      float rgba[4] = {c.m_r, c.m_g, c.m_b, c.m_a};
      if (ImGui::ColorEdit4("Color", rgba))
        color->ChangeColor(rgba[0], rgba[1], rgba[2], rgba[3]);
    }
    if (auto* component = obj->GetComponent<ILight>(); component && Section("ILight"))
    {
      Light& light = component->m_light;
      ImGui::Checkbox("On", &component->m_on);
      ImGui::ColorEdit3("Light color", &light.m_color.m_r);
      ImGui::DragFloat2("Offset", &light.m_position.x, 1.0f, 0.0f, 0.0f, "%.1f");
      ImGui::DragFloat("Radius", &light.m_radius, 1.0f, 0.0f, 100000.0f, "%.0f");
      ImGui::SliderFloat("Intensity", &light.m_intensity, 0.0f, 4.0f, "%.2f");
      ImGui::SliderFloat("Falloff", &light.m_falloff, 0.1f, 8.0f, "%.2f");
      ImGui::SliderFloat("Light angle", &light.m_angle, -180.0f, 180.0f, "%.0f deg");
      ImGui::SliderFloat("Cone", &light.m_cone, 1.0f, 360.0f, "%.0f deg");
      ImGui::SliderFloat("Softness", &light.m_softness, 0.0f, 1.0f, "%.2f");
      ImGui::SliderFloat("Glow", &light.m_glow, 0.0f, 1.0f, "%.2f");
    }
    if (auto* sprite = obj->GetComponent<ISprite>(); sprite && Section("ISprite"))
    {
      ImGui::Text("Texture: %s", sprite->GetKeyName().c_str());
      ImGui::Text("Size: %d x %d   scale %.2f", sprite->GetWidth(), sprite->GetHeight(), sprite->GetScale());
      if (sprite->IsAtlas())
        ImGui::Text("Atlas layer %d   anim '%s'   tile '%s'", sprite->GetAtlasLayer(),
                    sprite->GetAnimationKey().c_str(), sprite->GetTileID().c_str());
      bool flipX = sprite->IsFlipX();
      if (ImGui::Checkbox("Flip X", &flipX))
        sprite->SetFlipX(flipX);
      ImGui::SameLine();
      bool flipY = sprite->IsFlipY();
      if (ImGui::Checkbox("Flip Y", &flipY))
        sprite->SetFlipY(flipY);
      Vector2 pivot = sprite->GetPivot();
      if (ImGui::SliderFloat2("Pivot", &pivot.x, 0.0f, 1.0f, "%.2f"))
        sprite->SetPivot(pivot);
    }
    if (const auto* anim = obj->GetComponent<IAnimator>(); anim && Section("IAnimator"))
    {
      ImGui::Text("%s / %s", anim->GetKeyAtlas().c_str(), anim->GetKeyAnimation().c_str());
      ImGui::Text("Frame %d / %d   speed %.2f", anim->GetCurrentFrame(), anim->GetFrames(), anim->GetSpeed());
    }
    if (const auto* material = obj->GetComponent<IMaterial>(); material && Section("IMaterial"))
    {
      ImGui::Text("Shader: %s", material->GetKey().c_str());
    }
    if (auto* rb = obj->GetComponent<IRigidBody>(); rb && Section("IRigidBody"))
    {
      ImGui::PushID("IRigidBody");
      int type = static_cast<int>(rb->GetBodyType());
      if (ImGui::Combo("Type", &type, BODY_TYPES, IM_ARRAYSIZE(BODY_TYPES)))
        rb->SetBodyType(static_cast<BodyType>(type));
      Vector2 velocity = rb->GetVelocity();
      if (ImGui::DragFloat2("Velocity", &velocity.x, 1.0f))
        rb->SetVelocity(velocity);
      Vector2 force = rb->GetForce();
      if (ImGui::DragFloat2("Force", &force.x, 1.0f))
        rb->SetForce(force);
      float drag = rb->GetDrag();
      if (ImGui::DragFloat("Drag", &drag, 0.01f, 0.0f, 100.0f))
        rb->SetDrag(drag);
      float gravity = rb->GetGravity();
      if (ImGui::DragFloat("Gravity", &gravity, 1.0f))
        rb->SetGravity(gravity);
      float mass = rb->GetMass();
      if (ImGui::DragFloat("Mass", &mass, 0.05f, 0.001f, 100000.0f))
        rb->SetMass(mass);
      float rebound = rb->GetRebound();
      if (ImGui::SliderFloat("Rebound", &rebound, 0.0f, 1.0f))
        rb->SetRebound(rebound);
      float friction = rb->GetFriction();
      if (ImGui::DragFloat("Friction", &friction, 1.0f, 0.0f, 100000.0f))
        rb->SetFriction(friction);
      ImGui::PopID();
    }

    // | Widget
    if (auto* widget = dynamic_cast<Widget*>(obj); widget && Section("Widget"))
    {
      ImGui::Text("State: %s", WIDGET_STATES[static_cast<int>(widget->GetState())]);
      const Rectangle rect = widget->GetRect();
      ImGui::Text("Rect: %.0f, %.0f  %.0f x %.0f", rect.x, rect.y, rect.w, rect.h);
      bool enabled = widget->IsEnabled();
      if (ImGui::Checkbox("Enabled", &enabled))
        widget->SetEnabled(enabled);
      ImGui::SameLine();
      bool blocks = widget->BlocksPointer();
      if (ImGui::Checkbox("Blocks pointer", &blocks))
        widget->SetBlocksPointer(blocks);
      int anchor = static_cast<int>(widget->GetAnchor());
      if (ImGui::Combo("Anchor", &anchor, ANCHORS, IM_ARRAYSIZE(ANCHORS)))
        widget->SetAnchor(static_cast<Anchor>(anchor), widget->GetAnchorOffset());
      if (widget->GetAnchor() != Anchor::None)
      {
        Vector2 offset = widget->GetAnchorOffset();
        if (ImGui::DragFloat2("Anchor offset", &offset.x, 1.0f))
          widget->SetAnchorOffset(offset);
      }
      if (const auto* panel = dynamic_cast<Panel*>(widget); panel && Section("Panel"))
      {
        ImGui::Text("%zu children, padding %.0f, clip %s", panel->GetChildCount(), panel->GetPadding(),
                    panel->GetClip() ? "on" : "off");
        DrawChildTree(*panel);
      }
    }

    DrawGameComponents(*obj);
    ImGui::End();
  }

  Object* DebugUI::GetSelected(void)
  {
    // Only an object of the current scene that still exists (Remove / Clear / Restart).
    Scene* current = Services::Scenes().GetCurrent();
    if (!current || current != m_selectedScene)
    {
      m_selectedChild = nullptr;
      return nullptr;
    }
    Object* root = current->m_pool.Get(m_selectedId);
    if (!root)
    {
      m_selectedChild = nullptr;
      return nullptr;
    }
    if (!m_selectedChild)
      return root;
    // The child is only trusted while it is still inside the selected panel
    // (RemoveChild / ClearChildren destroy it).
    const auto* panel = dynamic_cast<const Panel*>(root);
    if (!panel || !ContainsWidget(*panel, m_selectedChild))
    {
      m_selectedChild = nullptr;
      return root;
    }
    return m_selectedChild;
  }

  void DebugUI::DrawChildTree(const Panel& panel)
  {
    for (size_t i = 0; i < panel.GetChildCount(); ++i)
    {
      Widget*     child = panel.GetChildAt(i);
      const auto* inner = dynamic_cast<const Panel*>(child);
      ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
      if (!inner || inner->GetChildCount() == 0)
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
      if (child == m_selectedChild)
        flags |= ImGuiTreeNodeFlags_Selected;

      ImGui::PushID(child);
      const bool open = ImGui::TreeNodeEx("##child", flags, "%s%s", child->GetName().c_str(),
                                          child->IsShown() ? "" : "  (hidden)");
      if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
        m_selectedChild = child;
      if (open && !(flags & ImGuiTreeNodeFlags_NoTreePushOnOpen))
      {
        DrawChildTree(*inner);
        ImGui::TreePop();
      }
      ImGui::PopID();
    }
  }

  void DebugUI::DrawComponentList(const Object& obj)
  {
    struct Entry
    {
      std::string m_name;    ///< Readable type name.
      std::string m_save;    ///< How Save() handles it.
      ImU32       m_color;   ///< Color of m_save.
    };
    std::vector<Entry> entries;
    obj.GetListComponents().ForEachType([&](std::type_index type)
    {
      Entry e{TypeName(type), "", IM_COL32(150, 150, 150, 255)};
      if (Object::IsNativeComponent(type))
        e.m_save = "native";
      else if (ComponentSerializers::IsIgnored(type))
        e.m_save = "runtime only";
      else
      {
        for (const ComponentSerializer& s : ComponentSerializers::GetAll())
          if (s.m_type == type)
          {
            e.m_save  = "saved as '" + s.m_key + "'";
            e.m_color = IM_COL32(120, 220, 140, 255);
          }
        if (e.m_save.empty())
        {
          e.m_save  = "not saved";
          e.m_color = IM_COL32(255, 110, 110, 255);
        }
      }
      entries.push_back(std::move(e));
    });
    // The storage is a hash map: sort so the list does not jump around.
    std::sort(entries.begin(), entries.end(),
              [](const Entry& a, const Entry& b) { return a.m_name < b.m_name; });

    // +1: ITransform is a member of every object, not in the storage.
    const std::string title = "Components (" + std::to_string(entries.size() + 1) + ")";
    // "###" keeps the same ID (and open state) when the count changes.
    if (!Section((title + "###Components").c_str()))
      return;
    if (!ImGui::BeginTable("##components", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp))
      return;
    auto row = [](const std::string& name, const std::string& save, ImU32 color)
    {
      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(name.c_str());
      ImGui::TableNextColumn();
      ImGui::PushStyleColor(ImGuiCol_Text, color);
      ImGui::TextUnformatted(save.c_str());
      ImGui::PopStyleColor();
    };
    row("ENG::ITransform", "native (always)", IM_COL32(150, 150, 150, 255));
    for (const Entry& e : entries)
      row(e.m_name, e.m_save, e.m_color);
    ImGui::EndTable();
  }

  void DebugUI::DrawGameComponents(Object& obj)
  {
    // Game components registered with ComponentSerializers, shown through their JSON:
    // the engine does not know their types. An edit loads the JSON back (it replaces
    // the component, like Object::Load()).
    for (const ComponentSerializer& serializer : ComponentSerializers::GetAll())
    {
      nlohmann::json j;
      if (!serializer.m_save(obj, j))
        continue;

      if (!Section(serializer.m_key.c_str()))
        continue;
      ImGui::PushID(serializer.m_key.c_str());
      bool changed = false;
      if (!j.is_object())
        ImGui::TextUnformatted(j.dump().c_str());
      else
      {
        for (auto& [key, value] : j.items())
        {
          if (value.is_boolean())
          {
            bool v = value.get<bool>();
            if (ImGui::Checkbox(key.c_str(), &v)) { value = v; changed = true; }
          }
          else if (value.is_number_integer())
          {
            int v = value.get<int>();
            if (ImGui::DragInt(key.c_str(), &v, 0.2f)) { value = v; changed = true; }
          }
          else if (value.is_number_float())
          {
            float v = value.get<float>();
            if (ImGui::DragFloat(key.c_str(), &v, 0.05f)) { value = v; changed = true; }
          }
          else
            ImGui::Text("%s: %s", key.c_str(), value.dump().c_str());
        }
      }
      if (changed)
        serializer.m_load(obj, j);
      ImGui::PopID();
    }
  }

  // | ====================================================== |
  // | Debug draw                                             |
  // | ====================================================== |
  void DebugUI::DrawDebugDrawPanel(void)
  {
    ImGui::SetNextWindowSize({360.0f, 420.0f}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(Title("Debug draw").c_str(), &m_showDebugDraw))
    {
      ImGui::End();
      return;
    }

    bool changed = false;
    ImGui::SeparatorText("Overlays");
    changed |= ImGui::Checkbox("Collision grid", &m_drawGrid);
    ImGui::SameLine(180.0f);
    changed |= ImGui::Checkbox("Bounding boxes", &m_drawBoxes);
    changed |= ImGui::Checkbox("Widget rects", &m_drawWidgets);
    ImGui::SameLine(180.0f);
    changed |= ImGui::Checkbox("Clip rects", &m_drawClips);
    changed |= ImGui::Checkbox("Selected object", &m_drawSelected);
    ImGui::SameLine(180.0f);
    changed |= ImGui::Checkbox("Camera rects", &m_drawCameras);
    if (ImGui::IsItemHovered())
      ImGui::SetTooltip("View rectangle (blue), dead zone (yellow) and clamp (orange) of every\n"
                        "camera; the one selected below is drawn thicker.");
    changed |= ImGui::Checkbox("Lights", &m_drawLights);
    ImGui::SameLine(180.0f);
    bool lit = !DebugView::IsLightingOff();
    if (ImGui::Checkbox("Lighting", &lit))
      DebugView::SetLightingOff(!lit);
    if (ImGui::IsItemHovered())
      ImGui::SetTooltip("Off: the scene as it is drawn, without its ambient light nor its lights.");
    if (changed)
      ImGui::MarkIniSettingsDirty();
    ImGui::TextDisabled("Maps this frame: %zu   clips: %zu", DebugView::GetMaps().size(),
                        DebugView::GetClipRects().size());
    for (const DebugView::LightingNote& note : DebugView::GetLightings())
    {
      const Color& ambient = note.m_lighting->GetAmbient();
      ImGui::TextDisabled("Lights: %zu   ambient: %.2f, %.2f, %.2f", note.m_lighting->GetLights().size(), ambient.m_r,
                          ambient.m_g, ambient.m_b);
    }

    ImGui::SeparatorText("Cameras");
    DrawCamerasSection();

    // | Layers: what the current scene draws (pool objects and the tile maps drawn this frame).
    ImGui::SeparatorText("Layers");
    struct LayerInfo
    {
      int         m_objects = 0;
      std::string m_tiles;   // names of the tile maps on the layer
    };
    std::map<int, LayerInfo> layers;
    if (Scene* current = Services::Scenes().GetCurrent())
    {
      ObjectPool& pool = current->m_pool;
      for (const ObjectID id : pool.GetAllIDs())
        if (const Object* obj = pool.Get(id))
          ++layers[obj->GetLayer()].m_objects;
    }
    for (const DebugView::MapNote& note : DebugView::GetMaps())
      for (const TileMap& tiles : note.m_map->GetTileMaps())
      {
        std::string& names = layers[tiles.GetLayer()].m_tiles;
        names += (names.empty() ? "" : ", ") + tiles.GetName();
      }

    if (ImGui::Button("Show all"))
      DebugView::ShowAllLayers();
    ImGui::SameLine();
    ImGui::TextDisabled("(hidden only while F1 is open)");

    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_ScrollY;
    if (ImGui::BeginTable("##layers", 4, flags, ImVec2(0.0f, ImGui::GetContentRegionAvail().y)))
    {
      ImGui::TableSetupScrollFreeze(0, 1);
      ImGui::TableSetupColumn("Vis", ImGuiTableColumnFlags_WidthFixed);
      ImGui::TableSetupColumn("Layer", ImGuiTableColumnFlags_WidthFixed);
      ImGui::TableSetupColumn("Obj", ImGuiTableColumnFlags_WidthFixed);
      ImGui::TableSetupColumn("Tile maps", ImGuiTableColumnFlags_WidthStretch);
      ImGui::TableHeadersRow();
      for (const auto& [layer, info] : layers)
      {
        ImGui::PushID(layer);
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        bool visible = !DebugView::IsLayerHidden(static_cast<uint8_t>(layer));
        if (ImGui::Checkbox("##vis", &visible))
          DebugView::SetLayerHidden(static_cast<uint8_t>(layer), !visible);
        ImGui::TableNextColumn();
        if (const char* name = LayerName(layer))
          ImGui::Text("%d %s", layer, name);
        else
          ImGui::Text("%d", layer);
        ImGui::TableNextColumn();
        ImGui::Text("%d", info.m_objects);
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(info.m_tiles.c_str());
        ImGui::PopID();
      }
      ImGui::EndTable();
    }
    ImGui::End();
  }

  std::string DebugUI::CameraLabel(const Camera2D* camera, size_t index) const
  {
    std::string label = camera->GetName().empty() ? "Camera " + std::to_string(index + 1) : camera->GetName();
    if (Scene* scene = Services::Scenes().GetCurrent(); scene && scene->m_camera.get() == camera)
      label += " (main)";
    return label;
  }

  void DebugUI::DrawCamerasSection(void)
  {
    Batch&          batch   = Render::Get().GetBatcher();
    const Camera2D* active  = batch.GetCamera2D();
    Scene*          scene   = Services::Scenes().GetCurrent();
    Camera2D*       main    = scene ? scene->m_camera.get() : nullptr;
    const auto&     cameras = DebugView::GetCameras();
    if (!DebugView::IsCameraAlive(m_selectedCamera))
      m_selectedCamera = nullptr;
    if (cameras.empty())
    {
      ImGui::TextDisabled("No camera (the scene draws in screen space).");
      return;
    }

    // A few rows tall; scrolls with more cameras.
    const float rows   = static_cast<float>(std::min<size_t>(cameras.size(), 4) + 1);
    const float height = rows * ImGui::GetTextLineHeightWithSpacing() + 6.0f;
    if (ImGui::BeginTable("##cameras", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV |
                                              ImGuiTableFlags_ScrollY, ImVec2(0.0f, height)))
    {
      ImGui::TableSetupScrollFreeze(0, 1);
      ImGui::TableSetupColumn("Camera", ImGuiTableColumnFlags_WidthStretch);
      ImGui::TableSetupColumn("Position", ImGuiTableColumnFlags_WidthFixed);
      ImGui::TableSetupColumn("Zoom", ImGuiTableColumnFlags_WidthFixed);
      ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthFixed);
      ImGui::TableHeadersRow();
      for (size_t i = 0; i < cameras.size(); ++i)
      {
        Camera2D* cam = cameras[i];
        ImGui::PushID(static_cast<int>(i));
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        if (ImGui::Selectable(CameraLabel(cam, i).c_str(), m_selectedCamera == cam,
                              ImGuiSelectableFlags_SpanAllColumns))
          m_selectedCamera = cam;
        ImGui::TableNextColumn();
        ImGui::Text("%.0f, %.0f", cam->GetPosition().x, cam->GetPosition().y);
        ImGui::TableNextColumn();
        ImGui::Text("%.2f", cam->GetZoom());
        ImGui::TableNextColumn();
        if (cam == active)
          ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.5f, 1.0f), "viewing");
        else
          ImGui::TextDisabled("-");
        ImGui::PopID();
      }
      ImGui::EndTable();
    }

    if (!m_selectedCamera)
    {
      ImGui::TextDisabled("Select a camera to view through it or edit it.");
      return;
    }

    // The game is drawn with the batcher's camera: switch it (until the scene changes it).
    Camera2D& cam = *m_selectedCamera;
    ImGui::BeginDisabled(&cam == active);
    if (ImGui::Button("View through"))
      batch.SetCamera2D(&cam);
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(!main || main == active);
    if (ImGui::Button("Back to main"))
      batch.SetCamera2D(main);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
      ImGui::SetTooltip("The scene's m_camera. A scene change also gives the view back.");

    Vector2 pos = cam.GetPosition();
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::DragFloat2("##pos", &pos.x, 1.0f, 0.0f, 0.0f, "%.1f"))
      cam.SetPosition(pos);   // the clamp still applies
    if (ImGui::IsItemHovered())
      ImGui::SetTooltip("Position (center of the view). A camera that follows a target goes back next frame.");
    float zoom = cam.GetZoom();
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::SliderFloat("##zoom", &zoom, 0.1f, 10.0f, "zoom %.2f", ImGuiSliderFlags_Logarithmic))
      cam.SetZoom(zoom);
    float degrees = glm::degrees(cam.GetRotation());
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::SliderFloat("##rot", &degrees, -180.0f, 180.0f, "rotation %.0f deg"))
      cam.SetRotation(glm::radians(degrees));

    const Vector2& viewport = cam.GetViewportSize();
    ImGui::TextDisabled("Viewport %.0f x %.0f", viewport.x, viewport.y);
    if (cam.HasClamp())
    {
      const Rectangle& c = cam.GetClamp();
      ImGui::TextDisabled("Clamp %.0f, %.0f  %.0f x %.0f", c.x, c.y, c.w, c.h);
    }
    else
      ImGui::TextDisabled("Clamp: none");
    const Vector2& zone = cam.GetDeadZone();
    if (zone.x > 0.0f || zone.y > 0.0f)
      ImGui::TextDisabled("Dead zone %.0f%% x %.0f%%", zone.x * 100.0f, zone.y * 100.0f);
    else
      ImGui::TextDisabled("Dead zone: none");
  }

  void DebugUI::DrawOverlays(ImDrawList* list, const ImVec2& origin, const ImVec2& size)
  {
    // Over the game image: the window (Overlay, behind the ImGui windows) or the Game panel (Editor).
    s_targetOrigin = origin;
    s_targetSize   = size;
    const Camera2D* camera = Render::Get().GetBatcher().GetCamera2D();   // the scene's world camera
    Scene*          scene  = Services::Scenes().GetCurrent();

    if (m_drawGrid)
    {
      const ImU32 fill    = IM_COL32(255, 60, 60, 50);
      const ImU32 outline = IM_COL32(255, 60, 60, 200);
      for (const DebugView::MapNote& note : DebugView::GetMaps())
      {
        const CollisionGrid& grid     = note.m_map->GetCollision();
        const glm::mat4      viewProj = SpaceViewProj(RenderSpace::World, note.m_camera);
        for (int row = 0; row < grid.GetHeight(); ++row)
          for (int col = 0; col < grid.GetWidth(); ++col)
          {
            if (!grid.IsSolid(col, row))
              continue;
            // GridToWorld: also right for isometric maps (the cell is a diamond).
            const float  c = static_cast<float>(col), r = static_cast<float>(row);
            const Vector2 p[4] = {grid.GridToWorld(c, r), grid.GridToWorld(c + 1.0f, r),
                                  grid.GridToWorld(c + 1.0f, r + 1.0f), grid.GridToWorld(c, r + 1.0f)};
            const ImVec2 points[4] = {Project(viewProj, p[0].x, p[0].y), Project(viewProj, p[1].x, p[1].y),
                                      Project(viewProj, p[2].x, p[2].y), Project(viewProj, p[3].x, p[3].y)};
            list->AddConvexPolyFilled(points, 4, fill);
            list->AddPolyline(points, 4, outline, ImDrawFlags_Closed, 1.0f);
          }
      }
    }

    if (scene && (m_drawBoxes || m_drawWidgets))
    {
      ObjectPool& pool = scene->m_pool;
      for (const ObjectID id : pool.GetAllIDs())
      {
        Object* obj = pool.Get(id);
        if (!obj || !obj->IsVisible() || DebugView::IsLayerHidden(obj->GetLayer()))
          continue;
        const glm::mat4 viewProj = SpaceViewProj(obj->GetRenderSpace(), camera);
        if (const auto* widget = dynamic_cast<const Widget*>(obj))
        {
          if (m_drawWidgets && widget->IsShown())
            DrawRect(list, viewProj, widget->GetRect(), IM_COL32(80, 200, 255, 200));
        }
        else if (m_drawBoxes)
        {
          if (const auto* box = obj->GetComponent<IBoundingBox>())
            DrawRect(list, viewProj, box->GetRectangleBB(),
                     box->IsTrigger() ? IM_COL32(255, 220, 60, 220) : IM_COL32(60, 255, 120, 220));
        }
      }
    }

    if (m_drawClips)
    {
      // Framebuffer pixels of the game (GL: origin bottom-left) -> ImGui points (origin top-left).
      const Vector2 pixels = Render::Get().GetPixelSize();
      const float   sx = pixels.x > 0.0f ? size.x / pixels.x : 1.0f;
      const float   sy = pixels.y > 0.0f ? size.y / pixels.y : 1.0f;
      for (const DebugView::ClipNote& c : DebugView::GetClipRects())
      {
        const ImVec2 min{origin.x + c.m_x * sx, origin.y + (pixels.y - static_cast<float>(c.m_y + c.m_h)) * sy};
        const ImVec2 max{origin.x + (c.m_x + c.m_w) * sx, origin.y + (pixels.y - static_cast<float>(c.m_y)) * sy};
        list->AddRect(min, max, IM_COL32(255, 120, 255, 230), 0.0f, 0, 2.0f);
      }
    }

    if (m_drawLights)
    {
      for (const DebugView::LightingNote& note : DebugView::GetLightings())
      {
        const glm::mat4 viewProj = SpaceViewProj(note.m_camera ? RenderSpace::World : RenderSpace::Screen, note.m_camera);
        for (const Light& light : note.m_lighting->GetLights())
        {
          // The circle, or the slice of it that the cone opens.
          constexpr int       PIECES = 32;
          std::vector<ImVec2> points;
          const bool          cone = light.m_cone < 360.0f;
          if (cone)
            points.push_back(Project(viewProj, light.m_position.x, light.m_position.y));
          for (int i = 0; i <= PIECES; ++i)
          {
            const float angle = glm::radians(light.m_angle + light.m_cone * (static_cast<float>(i) / PIECES - 0.5f));
            points.push_back(Project(viewProj, light.m_position.x + std::cos(angle) * light.m_radius,
                                     light.m_position.y + std::sin(angle) * light.m_radius));
          }
          list->AddPolyline(points.data(), static_cast<int>(points.size()), IM_COL32(255, 230, 120, 200),
                            cone ? ImDrawFlags_Closed : ImDrawFlags_None, 1.0f);
        }
      }
    }

    if (m_drawCameras && camera)
    {
      // Every live camera, seen through the active one (world space).
      if (!DebugView::IsCameraAlive(m_selectedCamera))
        m_selectedCamera = nullptr;
      const glm::mat4 viewProj = SpaceViewProj(RenderSpace::World, camera);
      const auto&     cameras  = DebugView::GetCameras();
      for (size_t i = 0; i < cameras.size(); ++i)
      {
        const Camera2D* cam      = cameras[i];
        const bool      selected = cam == m_selectedCamera;
        const float     width    = selected ? 3.0f : 1.5f;
        if (cam->HasClamp())
          DrawRect(list, viewProj, cam->GetClamp(), IM_COL32(255, 150, 40, selected ? 230 : 120), width);
        const Rectangle zone = cam->GetDeadZoneRect();
        if (zone.w > 0.0f || zone.h > 0.0f)
          DrawRect(list, viewProj, zone, IM_COL32(255, 230, 60, selected ? 255 : 170), width);
        const Rectangle view = cam->GetRectCamera();
        DrawRect(list, viewProj, view, IM_COL32(80, 160, 255, selected ? 255 : 200), width);
        // Center cross and the name at the top-left corner (inside the image).
        const ImVec2 c = Project(viewProj, cam->GetPosition().x, cam->GetPosition().y);
        list->AddLine({c.x - 6.0f, c.y}, {c.x + 6.0f, c.y}, IM_COL32(80, 160, 255, 255), width);
        list->AddLine({c.x, c.y - 6.0f}, {c.x, c.y + 6.0f}, IM_COL32(80, 160, 255, 255), width);
        const ImVec2 corner = Project(viewProj, view.x, view.y);
        const ImVec2 label{std::clamp(corner.x + 4.0f, origin.x + 4.0f, origin.x + size.x - 120.0f),
                           std::clamp(corner.y + 4.0f, origin.y + 4.0f, origin.y + size.y - 20.0f)};
        list->AddText(label, IM_COL32(80, 160, 255, 255), CameraLabel(cam, i).c_str());
      }
    }

    if (m_drawSelected)
    {
      if (Object* obj = GetSelected())
      {
        const glm::mat4 viewProj = SpaceViewProj(obj->GetRenderSpace(), camera);
        const ImU32     color    = IM_COL32(255, 255, 255, 255);
        const auto* widget = dynamic_cast<const Widget*>(obj);
        const auto* box    = obj->GetComponent<IBoundingBox>();
        SpriteCorners corners;
        const bool hasSprite = !widget && obj->GetSpriteCorners(corners);
        if (hasSprite)
        {
          // The sprite as drawn (rotated / scaled); dimmer when the box is outlined too.
          ImVec2 points[4];
          for (int i = 0; i < 4; ++i)
            points[i] = Project(viewProj, corners[i].x, corners[i].y);
          list->AddPolyline(points, 4, box ? IM_COL32(255, 255, 255, 110) : color,
                            ImDrawFlags_Closed, box ? 1.0f : 2.0f);
        }
        if (widget)
          DrawRect(list, viewProj, widget->GetRect(), color, 2.0f);
        else if (box)
          DrawRect(list, viewProj, box->GetRectangleBB(), color, 2.0f);
        else if (!hasSprite)
        {
          // No size known: a cross on the position.
          const Vector2 pos = obj->GetRenderPosition();
          const ImVec2  p   = Project(viewProj, pos.x, pos.y);
          list->AddLine({p.x - 8.0f, p.y}, {p.x + 8.0f, p.y}, color, 2.0f);
          list->AddLine({p.x, p.y - 8.0f}, {p.x, p.y + 8.0f}, color, 2.0f);
        }
      }
    }
  }

  // | ====================================================== |
  // | Settings                                               |
  // | ====================================================== |
  // | ====================================================== |
  // | Resources                                              |
  // | ====================================================== |
  void DebugUI::UpdatePreview(int layer, bool force)
  {
    const TextureArray& array = Services::Assets().GetTextureArray();
    if (!array.IsValid())
      return;
    if (!force && layer == m_previewCopied && array.GetRevision() == m_previewRevision)
      return;

    if (m_previewTexture == 0)
    {
      // Same size and format as a layer (RGBA8), no mipmaps: complete with NEAREST.
      glGenTextures(1, &m_previewTexture);
      glBindTexture(GL_TEXTURE_2D, m_previewTexture);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, array.GetWidth(), array.GetHeight(), 0, GL_RGBA,
                   GL_UNSIGNED_BYTE, nullptr);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
      glBindTexture(GL_TEXTURE_2D, 0);
    }
    glCopyImageSubData(array.GetID(), GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer, m_previewTexture, GL_TEXTURE_2D, 0,
                       0, 0, 0, array.GetWidth(), array.GetHeight(), 1);
    m_previewCopied = layer;
    m_previewRevision = array.GetRevision();
  }

  void DebugUI::DrawResourcesPanel(void)
  {
    ImGui::SetNextWindowSize({560.0f, 600.0f}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(Title("Resources").c_str(), &m_showResources))
    {
      ImGui::End();
      return;
    }
    auto& assets = Services::Assets();
    const TextureArray& array = assets.GetTextureArray();

    if (ImGui::BeginTabBar("##resources"))
    {
      // | TextureArray + atlases: the preview of a layer with the atlas regions on it.
      if (ImGui::BeginTabItem("Texture array"))
      {
        // One control per row, full width, so a narrow panel hides nothing:
        // layer, zoom, the atlas table, then the preview with the rest of the height.
        ImGui::Text("TextureArray %d x %d   layers %d / %d", array.GetWidth(), array.GetHeight(),
                    array.GetUsedLayers(), array.GetMaxLayers());
        ImGui::SameLine();
        const bool refresh = ImGui::SmallButton("Refresh");

        // Unloaded atlases leave free layers below the last one: walk up to it.
        const int lastLayer = std::max(0, array.GetLayerEnd() - 1);
        m_previewLayer = std::clamp(m_previewLayer, 0, lastLayer);
        const bool freeLayer = array.GetUsedLayers() > 0 && !array.IsLayerUsed(m_previewLayer);
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::SliderInt("##layer", &m_previewLayer, 0, lastLayer, freeLayer ? "layer %d (free)" : "layer %d");
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::SliderFloat("##zoom", &m_previewZoom, 0.25f, 8.0f, "zoom %.2f", ImGuiSliderFlags_Logarithmic);

        // Atlases; selecting one shows its layer and lists its regions.
        const auto& atlases = assets.GetAtlases();
        std::vector<std::string> keys;
        for (const auto& [key, atlas] : atlases)
          keys.push_back(key);
        std::sort(keys.begin(), keys.end());
        const float rows   = static_cast<float>(std::clamp<size_t>(keys.size(), 1, 4) + 1);
        const float height = rows * ImGui::GetTextLineHeightWithSpacing() + 6.0f;
        if (ImGui::BeginTable("##atlases", 6, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV |
                                                  ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX,
                              ImVec2(0.0f, height)))
        {
          ImGui::TableSetupScrollFreeze(1, 1);
          ImGui::TableSetupColumn("Atlas", ImGuiTableColumnFlags_WidthStretch);
          ImGui::TableSetupColumn("Layer", ImGuiTableColumnFlags_WidthFixed);
          ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthFixed);
          ImGui::TableSetupColumn("Tiles", ImGuiTableColumnFlags_WidthFixed);
          ImGui::TableSetupColumn("Anims", ImGuiTableColumnFlags_WidthFixed);
          ImGui::TableSetupColumn("Owner", ImGuiTableColumnFlags_WidthFixed);
          ImGui::TableHeadersRow();
          for (const std::string& key : keys)
          {
            const AtlasData& atlas = atlases.at(key);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            if (ImGui::Selectable(key.c_str(), m_selectedAtlas == key, ImGuiSelectableFlags_SpanAllColumns))
            {
              m_selectedAtlas = key;
              m_previewLayer  = std::max(0, atlas.m_atlasLayer);
            }
            if (ImGui::IsItemHovered())
              ImGui::SetTooltip("%s", atlas.m_texturePath.c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%d", atlas.m_atlasLayer);
            ImGui::TableNextColumn();
            ImGui::Text("%dx%d", atlas.m_atlasWidth, atlas.m_atlasHeight);
            ImGui::TableNextColumn();
            ImGui::Text("%zu", atlas.m_tiles.size());
            ImGui::TableNextColumn();
            ImGui::Text("%zu", atlas.m_animations.size());
            ImGui::TableNextColumn();
            DrawAssetOwner(assets.GetAtlasUse(key));
          }
          ImGui::EndTable();
        }

        // Regions of the selected atlas (collapsed by default); the hovered one is outlined on the preview.
        const AtlasData* selected = nullptr;
        if (auto it = atlases.find(m_selectedAtlas); it != atlases.end())
          selected = &it->second;
        int hx = 0, hy = 0, hw = 0, hh = 0;   // hovered region, pixels of the layer
        if (selected && ImGui::CollapsingHeader(("Regions of " + m_selectedAtlas).c_str()))
        {
          ImGui::BeginChild("##regions", ImVec2(0.0f, 8.0f * ImGui::GetTextLineHeightWithSpacing()),
                            ImGuiChildFlags_Borders);
          if (!selected->m_animations.empty())
          {
            ImGui::SeparatorText("Animations");
            std::vector<std::string> names;
            for (const auto& [name, region] : selected->m_animations)
              names.push_back(name);
            std::sort(names.begin(), names.end());
            for (const std::string& name : names)
            {
              const AnimationRegion& r = selected->m_animations.at(name);
              ImGui::Text("%s (%d)", name.c_str(), r.m_frameCount);
              if (ImGui::IsItemHovered())
              {
                hx = r.m_x; hy = r.m_y; hw = r.m_w * std::max(1, r.m_frameCount); hh = r.m_h;
              }
            }
          }
          if (!selected->m_tiles.empty())
          {
            ImGui::SeparatorText("Tiles");
            std::vector<std::string> names;
            for (const auto& [name, region] : selected->m_tiles)
              names.push_back(name);
            std::sort(names.begin(), names.end());
            for (const std::string& name : names)
            {
              const TileRegion& r = selected->m_tiles.at(name);
              ImGui::Text("%s  #%d", name.c_str(), r.m_id);
              if (ImGui::IsItemHovered())
              {
                hx = r.m_x; hy = r.m_y; hw = r.m_w; hh = r.m_h;
              }
            }
          }
          ImGui::EndChild();
        }

        // Preview: the rest of the height (at least a usable strip), scrolls both ways.
        const float previewH = std::max(ImGui::GetContentRegionAvail().y, 160.0f);
        ImGui::BeginChild("##preview", ImVec2(0.0f, previewH), ImGuiChildFlags_Borders,
                          ImGuiWindowFlags_HorizontalScrollbar);
        if (array.GetUsedLayers() > 0)
        {
          UpdatePreview(m_previewLayer, refresh);
          const ImVec2 size{array.GetWidth() * m_previewZoom, array.GetHeight() * m_previewZoom};
          const ImVec2 origin = ImGui::GetCursorScreenPos();
          ImGui::Image(static_cast<ImTextureID>(m_previewTexture), size);
          if (hw > 0 && hh > 0 && selected && selected->m_atlasLayer == m_previewLayer)
          {
            const ImVec2 min{origin.x + hx * m_previewZoom, origin.y + hy * m_previewZoom};
            const ImVec2 max{min.x + hw * m_previewZoom, min.y + hh * m_previewZoom};
            ImGui::GetWindowDrawList()->AddRect(min, max, IM_COL32(255, 220, 60, 255), 0.0f, 0, 2.0f);
          }
        }
        else
          ImGui::TextDisabled("No layer uploaded.");
        ImGui::EndChild();
        ImGui::EndTabItem();
      }

      // | Standalone textures (each one its own GL texture: shown as is).
      if (ImGui::BeginTabItem("Textures"))
      {
        const auto& textures = assets.GetTextures();
        ImGui::Text("%zu textures", textures.size());
        for (const auto& [key, image] : textures)
        {
          if (!image || !image->IsValid())
            continue;
          const float  scale = std::min(1.0f, 96.0f / static_cast<float>(std::max(image->GetWidth(), image->GetHeight())));
          ImGui::Image(static_cast<ImTextureID>(image->GetID()),
                       ImVec2(image->GetWidth() * scale, image->GetHeight() * scale));
          ImGui::SameLine();
          ImGui::BeginGroup();
          ImGui::Text("%s\n%d x %d   GL %u", key.c_str(), image->GetWidth(), image->GetHeight(), image->GetID());
          DrawAssetOwner(assets.GetTextureUse(key));
          ImGui::EndGroup();
        }
        ImGui::EndTabItem();
      }

      // | Shaders: hot reload from shaders/ (next to the executable).
      if (ImGui::BeginTabItem("Shaders"))
      {
        auto& shaders = Services::Shaders();
        if (ImGui::Button("Reload all"))
          shaders.ReloadAll();
        ImGui::SameLine();
        ImGui::TextDisabled("reads shaders/ next to the executable (build output)");
        if (ImGui::BeginTable("##shaders", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV))
        {
          ImGui::TableSetupColumn("Key", ImGuiTableColumnFlags_WidthFixed);
          ImGui::TableSetupColumn("Program", ImGuiTableColumnFlags_WidthFixed);
          ImGui::TableSetupColumn("Files", ImGuiTableColumnFlags_WidthStretch);
          ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed);
          ImGui::TableHeadersRow();
          for (const std::string& key : shaders.GetKeys())
          {
            const Shader* shader = shaders.Get(key);
            const auto    files  = shaders.GetFiles(key);
            ImGui::PushID(key.c_str());
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(key.c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%u", shader ? shader->GetProgram() : 0u);
            ImGui::TableNextColumn();
            ImGui::Text("%s  %s", files.second.c_str(), files.first.c_str());
            ImGui::TableNextColumn();
            if (ImGui::SmallButton("Reload"))
              shaders.Reload(key);
            ImGui::PopID();
          }
          ImGui::EndTable();
        }
        ImGui::EndTabItem();
      }
      ImGui::EndTabBar();
    }
    ImGui::End();
  }

  // | ====================================================== |
  // | Console                                                |
  // | ====================================================== |
  void DebugUI::PullLog(void)
  {
    const std::size_t before = m_logEntries.size();
    m_logNextSeq = Logger::Get().CopyEntriesSince(m_logNextSeq, m_logEntries);
    for (std::size_t i = before; i < m_logEntries.size(); ++i)
      if (m_logEntries[i].m_level == LogLevel::ERROR || m_logEntries[i].m_level == LogLevel::FATAL)
        ++m_logErrors;
    // Drop the oldest in chunks, not one by one every frame.
    if (m_logEntries.size() > CONSOLE_SIZE + CONSOLE_SIZE / 10)
      m_logEntries.erase(m_logEntries.begin(),
                         m_logEntries.begin() + static_cast<std::ptrdiff_t>(m_logEntries.size() - CONSOLE_SIZE));
  }

  void DebugUI::DrawConsolePanel(void)
  {
    ImGui::SetNextWindowSize({700.0f, 260.0f}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(Title("Console").c_str(), &m_showConsole))
    {
      ImGui::End();
      return;
    }
    // Seen: the badge of the menu bar goes away.
    if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) || ImGui::IsWindowHovered())
      m_logErrors = 0;

    // | Toolbar
    bool changed = false;
    changed |= ImGui::Checkbox("Info", &m_logInfo);
    ImGui::SameLine();
    changed |= ImGui::Checkbox("Debug", &m_logDebug);
    ImGui::SameLine();
    changed |= ImGui::Checkbox("Error", &m_logError);
    ImGui::SameLine();
    changed |= ImGui::Checkbox("Auto-scroll", &m_autoScroll);
    if (changed)
      ImGui::MarkIniSettingsDirty();
    ImGui::SameLine();
    if (ImGui::Button("Clear"))
    {
      m_logEntries.clear();   // only the console; the Logger keeps its history
      m_logErrors = 0;
    }
    ImGui::SameLine();
    const bool copy = ImGui::Button("Copy");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint("##logfilter", "Filter (inc,-exc)", m_logFilter, sizeof(m_logFilter));
    const ImGuiTextFilter filter(m_logFilter);

    // Visible messages: level and text filters (the clipper needs them by index).
    std::vector<int> shown;
    shown.reserve(m_logEntries.size());
    for (int i = 0; i < static_cast<int>(m_logEntries.size()); ++i)
    {
      const LogEntry& e = m_logEntries[i];
      const bool levelOn = (e.m_level == LogLevel::INFO && m_logInfo) ||
                           (e.m_level == LogLevel::DEBUG && m_logDebug) ||
                           ((e.m_level == LogLevel::ERROR || e.m_level == LogLevel::FATAL) && m_logError);
      if (levelOn && (filter.PassFilter(e.m_message.c_str()) || filter.PassFilter(e.m_file.c_str())))
        shown.push_back(i);
    }

    ImGui::Separator();
    ImGui::BeginChild("##log", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar);
    if (copy)
      ImGui::LogToClipboard();   // what is drawn below goes to the clipboard as text

    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(shown.size()));
    // Copy: every shown line, not only the ones on screen.
    if (copy)
      clipper.IncludeItemsByIndex(0, static_cast<int>(shown.size()));
    while (clipper.Step())
    {
      for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
      {
        const LogEntry& e = m_logEntries[shown[row]];
        ImVec4      color;
        const char* tag = "";
        switch (e.m_level)
        {
          case LogLevel::INFO:  color = ImVec4(0.55f, 0.85f, 0.95f, 1.0f); tag = "INFO "; break;
          case LogLevel::DEBUG: color = ImVec4(0.95f, 0.85f, 0.40f, 1.0f); tag = "DEBUG"; break;
          case LogLevel::ERROR: color = ImVec4(1.00f, 0.40f, 0.40f, 1.0f); tag = "ERROR"; break;
          case LogLevel::FATAL: color = ImVec4(1.00f, 0.20f, 0.20f, 1.0f); tag = "FATAL"; break;
        }
        ImGui::TextDisabled("[%s]", e.m_time.c_str());
        ImGui::SameLine();
        ImGui::TextColored(color, "[%s]", tag);
        ImGui::SameLine();
        if (e.m_level == LogLevel::INFO)
          ImGui::TextUnformatted(e.m_message.c_str());
        else
        {
          ImGui::TextColored(e.m_level == LogLevel::DEBUG ? ImVec4(1, 1, 1, 1) : color, "%s", e.m_message.c_str());
          ImGui::SameLine();
          ImGui::TextDisabled("(%s:%d)", e.m_file.c_str(), e.m_line);
        }
      }
    }
    clipper.End();
    if (copy)
      ImGui::LogFinish();

    // Follow the newest message only while the user is at the bottom.
    if (m_autoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 1.0f)
      ImGui::SetScrollHereY(1.0f);
    ImGui::EndChild();
    ImGui::End();
  }

  std::string DebugUI::Title(const char* name) const
  {
    // Same panel, another window in Editor mode: each mode keeps its own place.
    return m_mode == Mode::Editor ? std::string(name) + "##Editor" : std::string(name);
  }

  void DebugUI::DrawGamePanel(void)
  {
    m_gameHovered = false;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    // NoMove: dragging inside it is for the game, not for moving the window.
    const ImGuiWindowFlags flags =
      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoMove;
    const bool open = ImGui::Begin("Game", nullptr, flags);
    ImGui::PopStyleVar();
    if (!open)
    {
      ImGui::End();
      return;
    }

    auto&        render = ENG::Render::Get();
    const ImVec2 avail  = ImGui::GetContentRegionAvail();
    ImVec2       size   = avail;
    render.SetGameViewMatchRect(m_gameMatchPanel);
    // Aspect the image keeps: the real window's (the game is drawn at its resolution
    // and scaled here, so nothing is cut), or the canvas when the game takes the panel size.
    Vector2 aspect{0.0f, 0.0f};
    if (!m_gameMatchPanel)
    {
      int w = 0, h = 0;
      SDL_GetWindowSize(render.GetWindow(), &w, &h);
      aspect = {static_cast<float>(w), static_cast<float>(h)};
    }
    else if (m_gameFitCanvas)
      aspect = render.GetCanvasSize();
    if (aspect.x > 0.0f && aspect.y > 0.0f)
    {
      const float scale = std::min(avail.x / aspect.x, avail.y / aspect.y);
      size = ImVec2(std::floor(aspect.x * scale), std::floor(aspect.y * scale));
    }
    size.x = std::max(size.x, 1.0f);
    size.y = std::max(size.y, 1.0f);
    const ImVec2 cursor = ImGui::GetCursorScreenPos();
    const ImVec2 origin{std::floor(cursor.x + (avail.x - size.x) * 0.5f),
                        std::floor(cursor.y + (avail.y - size.y) * 0.5f)};

    // The next frame is drawn at this size; the mouse is converted with this position.
    render.SetGameViewRect(Rectangle{origin.x, origin.y, size.x, size.y});

    ImGui::SetCursorScreenPos(origin);
    if (const unsigned int texture = render.GetGameViewTexture())
    {
      // The texture has the GL origin (bottom-left): flipped V.
      ImGui::Image(static_cast<ImTextureID>(texture), size, ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
      m_gameHovered = ImGui::IsItemHovered();
      DrawOverlays(ImGui::GetWindowDrawList(), origin, size);
    }
    else
      ImGui::Dummy(size);   // first frame: the view texture comes with the next one
    ImGui::End();
  }

  void DebugUI::BuildDefaultLayout(unsigned int dockspaceId)
  {
    // Side columns in pixels: when the window grows (the first frames can still have
    // the size from eng.json), docking keeps their width and the center takes the rest.
    constexpr float LEFT_WIDTH  = 380.0f;
    constexpr float RIGHT_WIDTH = 360.0f;
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const float width = std::max(viewport->WorkSize.x, 1.0f);
    ImGui::DockBuilderRemoveNode(dockspaceId);
    const bool editor = m_mode == Mode::Editor;
    ImGui::DockBuilderAddNode(dockspaceId, static_cast<ImGuiDockNodeFlags>(ImGuiDockNodeFlags_DockSpace) |
                                            (editor ? ImGuiDockNodeFlags_None : ImGuiDockNodeFlags_PassthruCentralNode));
    ImGui::DockBuilderSetNodeSize(dockspaceId, viewport->WorkSize);

    ImGuiID center = dockspaceId;
    const float leftRatio  = std::min(0.4f, LEFT_WIDTH / width);
    const float rightRatio = std::min(0.7f, RIGHT_WIDTH / std::max(width * (1.0f - leftRatio), 1.0f));
    ImGuiID left   = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, leftRatio, nullptr, &center);
    ImGuiID right  = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, rightRatio, nullptr, &center);
    ImGuiID leftBottom = 0;
    ImGuiID leftTop    = ImGui::DockBuilderSplitNode(left, ImGuiDir_Up, 0.40f, nullptr, &leftBottom);

    // Console under the game, between both columns.
    constexpr float BOTTOM_HEIGHT = 240.0f;
    const float bottomRatio = std::min(0.5f, BOTTOM_HEIGHT / std::max(viewport->WorkSize.y, 1.0f));
    ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, bottomRatio, nullptr, &center);

    ImGui::DockBuilderDockWindow(Title("Console").c_str(), bottom);
    ImGui::DockBuilderDockWindow(Title("Resources").c_str(), bottom);   // tab next to Console (closed by default)
    ImGui::DockBuilderDockWindow(Title("Performance").c_str(), leftTop);
    ImGui::DockBuilderDockWindow(Title("Debug draw").c_str(), leftTop);   // tab next to Performance
    ImGui::DockBuilderDockWindow(Title("Scene").c_str(), leftBottom);
    ImGui::DockBuilderDockWindow(Title("Inspector").c_str(), right);
    if (editor)
      ImGui::DockBuilderDockWindow("Game", center);   // the game in the middle
    ImGui::DockBuilderFinish(dockspaceId);
  }

  void DebugUI::ApplyScale(void)
  {
    ImGui::GetStyle().FontScaleMain = m_uiScale;
  }

  void DebugUI::RegisterSettings(void)
  {
    // "[AKDebug][Settings]" in imgui.ini: open panels and UI scale, saved with the layout.
    // The lambdas live in a member function, so they can reach the private settings.
    ImGuiSettingsHandler handler;
    handler.TypeName   = "AKDebug";
    handler.TypeHash   = ImHashStr("AKDebug");
    handler.UserData   = this;
    handler.ReadOpenFn = [](ImGuiContext*, ImGuiSettingsHandler*, const char* name) -> void*
    {
      return std::strcmp(name, "Settings") == 0 ? reinterpret_cast<void*>(1) : nullptr;
    };
    handler.ReadLineFn = [](ImGuiContext*, ImGuiSettingsHandler* h, void*, const char* line)
    {
      auto* ui = static_cast<DebugUI*>(h->UserData);
      int   i  = 0;
      float f  = 0.0f;
      if      (std::sscanf(line, "Performance=%d", &i) == 1) ui->m_showPerformance = i != 0;
      else if (std::sscanf(line, "Scene=%d", &i) == 1)       ui->m_showScene       = i != 0;
      else if (std::sscanf(line, "Inspector=%d", &i) == 1)   ui->m_showInspector   = i != 0;
      else if (std::sscanf(line, "Console=%d", &i) == 1)     ui->m_showConsole     = i != 0;
      else if (std::sscanf(line, "DebugDraw=%d", &i) == 1)   ui->m_showDebugDraw   = i != 0;
      else if (std::sscanf(line, "Resources=%d", &i) == 1)   ui->m_showResources   = i != 0;
      else if (std::sscanf(line, "GameFit=%d", &i) == 1)     ui->m_gameFitCanvas   = i != 0;
      else if (std::sscanf(line, "GameMatch=%d", &i) == 1)   ui->m_gameMatchPanel  = i != 0;
      else if (std::sscanf(line, "DrawCameras=%d", &i) == 1) ui->m_drawCameras     = i != 0;
      else if (std::sscanf(line, "DrawLights=%d", &i) == 1)  ui->m_drawLights      = i != 0;
      else if (std::sscanf(line, "DrawGrid=%d", &i) == 1)    ui->m_drawGrid        = i != 0;
      else if (std::sscanf(line, "DrawBoxes=%d", &i) == 1)   ui->m_drawBoxes       = i != 0;
      else if (std::sscanf(line, "DrawWidgets=%d", &i) == 1) ui->m_drawWidgets     = i != 0;
      else if (std::sscanf(line, "DrawSelected=%d", &i) == 1) ui->m_drawSelected   = i != 0;
      else if (std::sscanf(line, "DrawClips=%d", &i) == 1)   ui->m_drawClips       = i != 0;
      else if (std::sscanf(line, "LogInfo=%d", &i) == 1)     ui->m_logInfo         = i != 0;
      else if (std::sscanf(line, "LogDebug=%d", &i) == 1)    ui->m_logDebug        = i != 0;
      else if (std::sscanf(line, "LogError=%d", &i) == 1)    ui->m_logError        = i != 0;
      else if (std::sscanf(line, "AutoScroll=%d", &i) == 1)  ui->m_autoScroll      = i != 0;
      else if (std::sscanf(line, "Demo=%d", &i) == 1)        ui->m_showDemo        = i != 0;
      else if (std::sscanf(line, "Scale=%f", &f) == 1)       ui->m_uiScale         = std::clamp(f, 0.5f, 3.0f);
    };
    handler.WriteAllFn = [](ImGuiContext*, ImGuiSettingsHandler* h, ImGuiTextBuffer* buf)
    {
      const auto* ui = static_cast<const DebugUI*>(h->UserData);
      buf->appendf("[%s][Settings]\n", h->TypeName);
      buf->appendf("Performance=%d\n", ui->m_showPerformance ? 1 : 0);
      buf->appendf("Scene=%d\n", ui->m_showScene ? 1 : 0);
      buf->appendf("Inspector=%d\n", ui->m_showInspector ? 1 : 0);
      buf->appendf("Console=%d\n", ui->m_showConsole ? 1 : 0);
      buf->appendf("DebugDraw=%d\n", ui->m_showDebugDraw ? 1 : 0);
      buf->appendf("Resources=%d\n", ui->m_showResources ? 1 : 0);
      buf->appendf("GameFit=%d\n", ui->m_gameFitCanvas ? 1 : 0);
      buf->appendf("GameMatch=%d\n", ui->m_gameMatchPanel ? 1 : 0);
      buf->appendf("DrawLights=%d\n", ui->m_drawLights ? 1 : 0);
      buf->appendf("DrawCameras=%d\n", ui->m_drawCameras ? 1 : 0);
      buf->appendf("DrawGrid=%d\n", ui->m_drawGrid ? 1 : 0);
      buf->appendf("DrawBoxes=%d\n", ui->m_drawBoxes ? 1 : 0);
      buf->appendf("DrawWidgets=%d\n", ui->m_drawWidgets ? 1 : 0);
      buf->appendf("DrawSelected=%d\n", ui->m_drawSelected ? 1 : 0);
      buf->appendf("DrawClips=%d\n", ui->m_drawClips ? 1 : 0);
      buf->appendf("LogInfo=%d\n", ui->m_logInfo ? 1 : 0);
      buf->appendf("LogDebug=%d\n", ui->m_logDebug ? 1 : 0);
      buf->appendf("LogError=%d\n", ui->m_logError ? 1 : 0);
      buf->appendf("AutoScroll=%d\n", ui->m_autoScroll ? 1 : 0);
      buf->appendf("Demo=%d\n", ui->m_showDemo ? 1 : 0);
      buf->appendf("Scale=%.2f\n\n", ui->m_uiScale);
    };
    ImGui::AddSettingsHandler(&handler);
  }
}

#else   // !AK_DEBUG_UI: Release (or ENABLE_DEBUG_UI=OFF), nothing of ImGui is built

namespace ENG
{
  bool DebugUI::Init(void) { return true; }
  void DebugUI::Shutdown(void) {}
  void DebugUI::ProcessEvent(const SDL_Event& event) { (void)event; }
  void DebugUI::BeginFrame(void) {}
  void DebugUI::Render(void) {}
  void DebugUI::SetVisible(bool visible) { (void)visible; }
  void DebugUI::SetMode(Mode mode) { (void)mode; }
  void DebugUI::DrawPanels(void) {}
}

#endif
