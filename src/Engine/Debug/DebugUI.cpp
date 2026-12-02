// | -------------------------------
#include "DebugUI.hpp"
// | -------------------------------
#include "SDL3/SDL_events.h"
// | -------------------------------

#if defined(AK_DEBUG_UI)
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/GUI/Panel.hpp"
#include "Engine/GUI/Widget.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Layer/Scene.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Render/RenderSpace.hpp"
#include "Engine/Services/ClockManager.hpp"
#include "Engine/Services/ScenesManager.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Path.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl3.h"
#include "imgui_internal.h"   // ImGuiSettingsHandler (our section of imgui.ini)
#include "SDL3/SDL_keycode.h"
#include "SDL3/SDL_mouse.h"
// | -------------------------------
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
// | -------------------------------

namespace
{
  const char* const WIDGET_STATES[] = {"Normal", "Hover", "Pressed", "Focused", "Disabled"};
  const char* const ANCHORS[] = {"None", "TopLeft", "Top", "TopRight", "Left", "Center",
                                 "Right", "BottomLeft", "Bottom", "BottomRight"};
  const char* const SPACES[] = {"World", "Screen"};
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
    // The layout is kept next to eng.json (the executable's config/ folder).
    m_iniPath      = (Path::Get().ConfigPath / "imgui.ini").string();
    io.IniFilename = m_iniPath.c_str();
    ImGui::StyleColorsDark();
    RegisterSettings();   // before the first NewFrame(), which reads imgui.ini

    auto& render = Render::Get();
    if (!ImGui_ImplSDL3_InitForOpenGL(render.GetWindow(), render.GetGLContext()))
    {
      LOG_ERROR(" | << DebugUI: ImGui SDL3 backend failed, debug UI disabled");
      ImGui::DestroyContext();
      return false;
    }
    if (!ImGui_ImplOpenGL3_Init("#version 460"))
    {
      LOG_ERROR(" | << DebugUI: ImGui OpenGL3 backend failed, debug UI disabled");
      ImGui_ImplSDL3_Shutdown();
      ImGui::DestroyContext();
      return false;
    }

    PollEvent::Get().SetEventListener([this](const SDL_Event& event) { ProcessEvent(event); });
    m_initialized = true;
    LOG_INFO(" | << DebugUI (Dear ImGui " + std::string(IMGUI_VERSION) + ") ready, F1 to show it");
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

    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_F1 && !event.key.repeat)
    {
      SetVisible(!m_visible);
      return;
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
    PollEvent::Get().SetInputCapture(io.WantCaptureMouse, io.WantCaptureKeyboard);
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
    if (!m_initialized || m_visible == visible)
      return;
    m_visible = visible;

    if (visible)
    {
      // Keys / buttons held when it was hidden never got their release: start clean.
      ImGuiIO& io = ImGui::GetIO();
      io.ClearInputKeys();
      io.ClearInputMouse();
    }
    else
    {
      // Give everything back to the game, and the cursor ImGui may have changed.
      PollEvent::Get().SetInputCapture(false, false);
      SDL_SetCursor(SDL_GetDefaultCursor());
    }
  }

  // | ====================================================== |
  // | Panels                                                 |
  // | ====================================================== |
  void DebugUI::DrawPanels(void)
  {
    // Dock space over the whole window; the central part is see-through, so
    // the game stays visible and gets the mouse there.
    const ImGuiID dockspaceId = ImGui::DockSpaceOverViewport(0, nullptr, ImGuiDockNodeFlags_PassthruCentralNode);
    if (!m_layoutDone)
    {
      m_layoutDone = true;
      // Only when imgui.ini has no layout yet; afterwards the user's layout is kept.
      if (!ImGui::FindWindowSettingsByID(ImHashStr("Scene")))
        BuildDefaultLayout(dockspaceId);
    }

    DrawMenuBar();
    if (m_showPerformance)
      DrawPerformancePanel();
    if (m_showScene)
      DrawScenePanel();
    if (m_showInspector)
      DrawInspectorPanel();
    if (m_showConsole)
      DrawConsolePanel();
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
      ImGui::Separator();
      ImGui::SetNextItemWidth(120.0f);
      changed |= ImGui::SliderFloat("UI scale", &m_uiScale, 0.5f, 3.0f, "%.2f");
      ImGui::Separator();
      changed |= ImGui::MenuItem("ImGui demo", nullptr, &m_showDemo);
      ImGui::Separator();
      if (ImGui::MenuItem("Hide", "F1"))
        SetVisible(false);
      ImGui::EndMenu();
      if (changed)
        ImGui::MarkIniSettingsDirty();   // our [AKDebug] section is saved with the layout
    }
    ImGui::Separator();
    const auto& clock = Services::Clock();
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
        ImGui::SetWindowFocus("Console");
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
    if (!ImGui::Begin("Performance", &m_showPerformance))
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
    if (!ImGui::Begin("Scene", &m_showScene))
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
        scenes.SetPendingScene(ids[m_sceneChoice]);
      ImGui::SameLine();
      if (current && ImGui::Button("Restart"))
        scenes.SetPendingScene(current->GetSceneID());   // same ID = Destroy() + Init()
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
        // The whole row selects the object, except the Vis checkbox.
        if (ImGui::Selectable(idText, m_selectedId == id,
                              ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap))
          m_selectedId = id;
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
    if (!ImGui::Begin("Inspector", &m_showInspector))
    {
      ImGui::End();
      return;
    }

    // Only an object of the current scene that still exists (Remove / Clear / Restart).
    Scene*  current = Services::Scenes().GetCurrent();
    Object* obj     = (current && current == m_selectedScene) ? current->m_pool.Get(m_selectedId) : nullptr;
    if (!obj)
    {
      ImGui::TextDisabled("Select an object in the Scene panel.");
      ImGui::End();
      return;
    }

    ImGui::Text("%s", obj->GetName().c_str());
    ImGui::TextDisabled("ID %u   tag '%s'", m_selectedId, obj->GetTag().c_str());

    // | Object
    ImGui::SeparatorText("Object");
    Vector2 position = obj->GetPosition();
    if (ImGui::DragFloat2("Position", &position.x, 1.0f))
    {
      obj->SetPosition(position);
      obj->UpdateRenderPosition();   // placed at once: do not slide (render interpolation)
    }
    int layer = obj->GetLayer();
    if (ImGui::SliderInt("Layer", &layer, 0, 255))
      obj->SetLayer(static_cast<uint8_t>(layer));
    int space = static_cast<int>(obj->GetRenderSpace());
    if (ImGui::Combo("Space", &space, SPACES, IM_ARRAYSIZE(SPACES)))
      obj->SetRenderSpace(static_cast<RenderSpace>(space));
    bool visible = obj->IsVisible();
    if (ImGui::Checkbox("Visible", &visible))
      obj->SetVisible(visible);

    // | Components (the native ones; game components are not listed)
    if (auto* box = obj->GetComponent<IBoundingBox>())
    {
      ImGui::SeparatorText("IBoundingBox");
      Vector2 size = box->GetSize();
      if (ImGui::DragFloat2("Size", &size.x, 1.0f, 0.0f, 100000.0f))
        box->ChangeSize(size);
      ImGui::Text("Offset: %.1f, %.1f   %s", box->GetOffset().x, box->GetOffset().y,
                  box->IsTrigger() ? "trigger" : "solid");
    }
    if (auto* color = obj->GetComponent<IColor>())
    {
      ImGui::SeparatorText("IColor");
      const Color& c = color->GetColor();
      float rgba[4] = {c.m_r, c.m_g, c.m_b, c.m_a};
      if (ImGui::ColorEdit4("Color", rgba))
        color->ChangeColor(rgba[0], rgba[1], rgba[2], rgba[3]);
    }
    if (const auto* sprite = obj->GetComponent<ISprite>())
    {
      ImGui::SeparatorText("ISprite");
      ImGui::Text("Texture: %s", sprite->GetKeyName().c_str());
      ImGui::Text("Size: %d x %d   scale %.2f", sprite->GetWidth(), sprite->GetHeight(), sprite->GetScale());
      if (sprite->IsAtlas())
        ImGui::Text("Atlas layer %d   anim '%s'   tile '%s'", sprite->GetAtlasLayer(),
                    sprite->GetAnimationKey().c_str(), sprite->GetTileID().c_str());
    }
    if (const auto* anim = obj->GetComponent<IAnimator>())
    {
      ImGui::SeparatorText("IAnimator");
      ImGui::Text("%s / %s", anim->GetKeyAtlas().c_str(), anim->GetKeyAnimation().c_str());
      ImGui::Text("Frame %d / %d   speed %.2f", anim->GetCurrentFrame(), anim->GetFrames(), anim->GetSpeed());
    }
    if (const auto* material = obj->GetComponent<IMaterial>())
    {
      ImGui::SeparatorText("IMaterial");
      ImGui::Text("Shader: %s", material->GetKey().c_str());
    }

    // | Widget
    if (auto* widget = dynamic_cast<Widget*>(obj))
    {
      ImGui::SeparatorText("Widget");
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
      if (const auto* panel = dynamic_cast<Panel*>(widget))
        ImGui::Text("Panel: %zu children, padding %.0f, clip %s", panel->GetChildCount(),
                    panel->GetPadding(), panel->GetClip() ? "on" : "off");
    }
    ImGui::End();
  }

  // | ====================================================== |
  // | Settings                                               |
  // | ====================================================== |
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
    if (!ImGui::Begin("Console", &m_showConsole))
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

  void DebugUI::BuildDefaultLayout(unsigned int dockspaceId)
  {
    // Side columns in pixels: when the window grows (the first frames can still have
    // the size from eng.json), docking keeps their width and the center takes the rest.
    constexpr float LEFT_WIDTH  = 380.0f;
    constexpr float RIGHT_WIDTH = 360.0f;
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const float width = std::max(viewport->WorkSize.x, 1.0f);
    ImGui::DockBuilderRemoveNode(dockspaceId);
    ImGui::DockBuilderAddNode(dockspaceId, static_cast<ImGuiDockNodeFlags>(ImGuiDockNodeFlags_DockSpace) |
                                            ImGuiDockNodeFlags_PassthruCentralNode);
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

    ImGui::DockBuilderDockWindow("Console", bottom);
    ImGui::DockBuilderDockWindow("Performance", leftTop);
    ImGui::DockBuilderDockWindow("Scene", leftBottom);
    ImGui::DockBuilderDockWindow("Inspector", right);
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
  void DebugUI::DrawPanels(void) {}
}

#endif
