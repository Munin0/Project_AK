// | -------------------------------
#include "Services.hpp"
// | -------------------------------
#include "Engine/Services/AssetsManager.hpp"
#include "Engine/Services/ClockManager.hpp"
#include "Engine/Services/MusicManager.hpp"
#include "Engine/Services/SFXManager.hpp"
// | -------------------------------

namespace ENG
{
  // | Global state lives here, once (not in the header): with the engine as a shared
  // | library every module must see the same instance.
  AssetsManager* Services::m_assets = nullptr;
  ShaderManager* Services::m_shaders = nullptr;
  FontManager*   Services::m_fonts = nullptr;
  ScenesManager* Services::m_scenes = nullptr;
  MusicManager*  Services::m_music = nullptr;
  SFXManager*    Services::m_sfx = nullptr;
  WorldSaver*    Services::m_wSaver = nullptr;
  ClockManager*  Services::m_clock = nullptr;
  CSVManager*    Services::m_csv = nullptr;
  InputActions*  Services::m_actions = nullptr;

  void Services::ProvideAssets(AssetsManager* manager)
  {
    m_assets = manager;
    if (m_assets)
      m_assets->Init();
  }

  void Services::ProvideSFX(SFXManager* manager)
  {
    m_sfx = manager;
    if (m_sfx)
      m_sfx->Init();
  }

  void Services::ProvideMusic(MusicManager* manager)
  {
    m_music = manager;
    if (m_music)
      m_music->Init();
  }

  void Services::ProvideClock(ClockManager* manager)
  {
    m_clock = manager;
    if (m_clock)
      m_clock->Init();
  }
}
