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
