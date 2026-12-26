// | -------------------------------
#include "Engine.hpp"
// | -------------------------------
#include "Engine/Inputs/ActionPrefab.hpp"
#include "Engine/Utils/CrashReport.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Config.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Layer/GameLayer.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include "SDL3/SDL_error.h"
#include "SDL3_mixer/SDL_mixer.h"
// | -------------------------------
#include <cmath>
#include <memory>
#include <string>
#include <utility>
// | -------------------------------

namespace ENG
{
  Engine::Engine(EngineConfig& config, std::unique_ptr<GameLayer> layer)
    : m_eConfig(&config), m_game(std::move(layer))
  {
    // From here on every fatal error is shown to the player with the game's title.
    CrashReport::GetTexts().m_title = config.m_title;
    CrashReport::InstallTerminateHandler();
  }

  bool Engine::OnInit(void)
  {  
    auto& r = Render::Get();
    if(r.InitWindowSDLContext(*m_eConfig) == 0)
    {
      LOG_FATAL("The window could not be created: " + std::string(SDL_GetError()));
      return false;
    }
    if(!r.InitGLContext())
    {
      LOG_FATAL("OpenGL could not be started: " + std::string(SDL_GetError()));
      return false;
    }
    LOG_INFO("SDL InitWindows Context created successfully");
    LOG_INFO("OpenGL Context created successfully");
    PollEvent::Get().ClearPollEvent();
    LOG_INFO("PollEvent Engine created successfully");
    LOG_INFO("Render Engine created successfully");
    
    // Init SDL_Mixer
    if(!MIX_Init())
    {
      LOG_FATAL("The audio could not be started. Check that there is a sound device: " + std::string(SDL_GetError()));
      return false;
    }
    LOG_INFO("SDL_Mixer created successfully");

    Services::ProvideAssets(&m_eAssets);
    Services::ProvideScenes(&m_eScenes);
    Services::ProvideFonts(&m_eFont);
    Services::ProvideSFX(&m_eSFX);
    Services::ProvideMusic(&m_eMusic);
    Services::ProvideShaders(&m_eShaders);
    Services::ProvideWorldSaver(&m_eWorldSaver);
    Services::ProvideClock(&m_eClock);
    Services::ProvideCSVManager(&m_eCSV);
    Services::ProvideActions(&m_eActions);
    // Layer 1 of the controls: always there, before the game loads its actions.json.
    ApplyActionPrefab(m_eActions);
    LOG_INFO("AssetsManager created Successfully");
    LOG_INFO("ScenesManager created Successfully");
    LOG_INFO("FontsManager created Successfully");
    LOG_INFO("SFXManager created Successfully");
    LOG_INFO("MusicManager created Successfully");
    LOG_INFO("ShadersManager created Successfully");
    LOG_INFO("WorldSaver created Successfully");
    LOG_INFO("ClockManager created Successfully");
    LOG_INFO("CSVManager created Successfully");
    // Master volumes kept in eng.json (the options menu changes them).
    m_eMusic.SetMasterVolume(m_eConfig->m_musicVolume);
    m_eSFX.SetMasterVolume(m_eConfig->m_sfxVolume);
    // Init Batch and RenderContext (reads the real window size and the canvas)
    r.InitRenderContext(*m_eConfig);
    // Debug UI (F1): optional, the game runs without it if it fails.
    m_debugUI.Init();
    // Init Game app
    m_game->OnInit();
    // The first scene's objects (added in its Init) start before the first frame.
    Services::Scenes().PushCurrentObjects();
    return true;
  }

  bool Engine::OnRun(void)
  {
    LOG_INFO("GameEngine Application is Running");

    // Create DeltaTime
    auto& clock = Services::Clock();
    // Pending adds / removes of the current scene's pool are applied (OnStart /
    // OnDestroy) at fixed points of the frame, outside any pool loop.
    auto& scenes = Services::Scenes();
    // Create Render 
    auto& r = Render::Get();
    auto& p = PollEvent::Get();
    while (m_game->IsRunning())
    {
      clock.Tick();
      auto dt = clock.GetDT();
      PollEvent::Get().ProcessPollEvents();
      // Debug UI frame first: it decides what input it takes from the game.
      m_debugUI.BeginFrame();

      // Inputs first, so the fixed steps of this frame already see this frame's input.
      m_game->OnInputs(dt);
      // What the clicks created / removed (DispatchPointer, buttons).
      scenes.PushCurrentObjects();
      // After the game's input: a click a button consumed is not taken as the new
      // binding of a pending rebind (and the game saw no action while it waited).
      m_eActions.Update();

      // Fixed step: 0..N times per frame, as much as the clock has accumulated.
      while (clock.StepFixed())
      {
        m_game->OnUpdateFixed(ClockManager::FIXED_DT);
        // An object created in this step already exists (started) in the next one.
        scenes.PushCurrentObjects();
      }

      // Timers and tweens: after physics, before Update / Render, outside any pool loop.
      clock.UpdateTimers();

      // Scene change with its transition (real time): when the Out phase ends the
      // old scene is destroyed and the new one initialized, before its OnUpdate.
      scenes.UpdateTransition(clock.GetUnscaledDT());
      m_game->OnUpdate(dt);
      // Events of the whole frame (Inputs, fixed steps, timers, Update), outside
      // any pool loop: listeners may add / remove objects or change scene.
      scenes.DispatchCurrentEvents();
      // Timers, Update, event listeners and a scene change (the new scene's
      // Init): what is drawn next is already in the pool and started.
      scenes.PushCurrentObjects();

      // Update Render
      r.UpdateRender();
      // Start Rendering
      r.StartDraw();
      {
        ENG::Render::Get().Clear(ENG::Color::Gray); 
        m_game->OnRender(dt);
        // The running scene transition, over the whole game frame.
        scenes.RenderTransition(r.GetBatcher());
      }
      r.EndDraw();
      // Debug UI on top of the whole frame, in window pixels.
      m_debugUI.Render();
      // Frame work done: what follows (the swap) is mostly waiting for V-Sync.
      clock.EndFrameWork();
      r.Present();
      p.ResetPollEvent();
    }
    LOG_INFO("Application next to close, waiting...");

    LOG_INFO("[ENGINE] Saving Engine status");
    return true;
  }
  
  void Engine::OnSave(void)
  {
    // Get information for the Engine config
    auto& r = Render::Get();
    this->m_eConfig->m_eFullscreen = r.GetFullscreen();
    // Windowed size, not the current one: leaving in fullscreen must not
    // store the monitor size as the window size.
    const Vector2 windowed = r.GetWindowedSize();
    this->m_eConfig->m_viewWidth  = static_cast<unsigned int>(windowed.x);
    this->m_eConfig->m_viewHeight = static_cast<unsigned int>(windowed.y);
    // Whole percents: the gain round-trip (0..1) would store 59.999996 for 60.
    this->m_eConfig->m_musicVolume = std::round(m_eMusic.GetMasterVolume());
    this->m_eConfig->m_sfxVolume   = std::round(m_eSFX.GetMasterVolume());
    // Bindings the player changed (a failure is logged and only loses them).
    if (m_eActions.IsDirty())
      m_eActions.Save();
  }

  void Engine::OnDestroy(void)
  {
    LOG_INFO("[ENGINE] Destroying Engine, waiting...");
    // Before the GL context and PollEvent go away.
    m_debugUI.Shutdown();
    LOG_INFO("[ENGINE] Destroying Game, waiting...");
    m_game->OnDestroy();
    m_game.reset();
    LOG_INFO("[ENGINE] Clearing all services...");
    Services::Assets().Clear();
    Services::Scenes().Clear();
    Services::Fonts().Clear();
    Services::Music().Clear();
    Services::SFX().Clear();
    Services::Shaders().Clear();
    Services::Clock().Clear();
    Services::CSV().Clear();
    Services::WSaver().Clear();
    Services::ProvideAssets(nullptr);
    Services::ProvideScenes(nullptr); 
    Services::ProvideFonts(nullptr);
    Services::ProvideMusic(nullptr);
    Services::ProvideSFX(nullptr);
    Services::ProvideShaders(nullptr);
    Services::ProvideWorldSaver(nullptr);
    Services::ProvideClock(nullptr);
    Services::ProvideCSVManager(nullptr);
    m_eActions.Clear();
    Services::ProvideActions(nullptr);

    LOG_INFO("[ENGINE] Destroying SDL_MIX, waiting...");
    MIX_Quit();
    LOG_INFO("[ENGINE] Destroying PollEventBuffer, waiting...");
    PollEvent::Get().ClearPollEvent();
    PollEvent::Get().DestroyPollEvent();
    LOG_INFO("[ENGINE] Destroying Render, waiting...");
    Render::Get().DestroyBatch();
    Render::Get().DestroyWindowSDLContext();
    LOG_INFO("[ENGINE] OnDestroy finished");
  }
}
