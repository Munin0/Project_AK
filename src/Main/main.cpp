// | -------------------------------
#include "Engine/Utils/Path.hpp"
#include "Game/Game.hpp"
// | -------------------------------
#include "Engine/Engine.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Config.hpp"
// | -------------------------------
#include "nlohmann/json_fwd.hpp"
#include <nlohmann/json.hpp>
// | -------------------------------
#include <ios>
#include <fstream>
#include <memory>
#include <string>
// | -------------------------------
// STB Implementation 
#define STB_IMAGE_IMPLEMENTATION
#include "Engine/Extern/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "Engine/Extern/stb_image_write.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "Engine/Extern/stb_truetype.h"
// | -------------------------------
#if defined(__has_feature)
#  if __has_feature(address_sanitizer)
#    define AK_IS_ASAN 1
#  endif
#elif defined(__SANITIZE_ADDRESS__)
#  define AK_IS_ASAN 1
#endif
// | -------------------------------
#ifdef AK_IS_ASAN
extern "C" const char* __lsan_default_suppressions()
{
  return "leak:Wayland_VideoInit\n";
}
extern "C" const char* __asan_default_options()
{
  return "fast_unwind_on_malloc=0:print_suppressions=0";
}
#endif
// | -------------------------------

int main(void)
{
  // Configurations object: defaults, overwritten by what eng.json has.
  ENG::EngineConfig config;
  config.m_eFullscreen = false;
  config.m_title       = "Project_AK";
  config.m_viewHeight  = 1080;
  config.m_viewWidth   = 1920;
  // Loading path to open the configurations json.
  nlohmann::json fJson;
  auto& path = ENG::Path::Get();
  std::ifstream f(path.ConfigPath / "eng.json");
  if(!f.is_open())
  {
    LOG_ERROR(" | << CONFIGURATION for the engine doesn't exist [IN]: eng.json, using defaults");
  }
  else
  {
    // A broken eng.json (bad syntax, wrong types) is not fatal: keep the defaults.
    try
    {
      f >> fJson;
      config.Load(fJson);
    }
    catch(const nlohmann::json::exception& e)
    {
      LOG_ERROR(" | << CONFIGURATION eng.json is not valid, using defaults: " + std::string(e.what()));
    }
    f.close();
  }
  // Pointer to the Engine object.
  auto engine = std::make_unique<ENG::Engine>(config, std::make_unique<APP::Game>());
  // First configurations of the engine.
  if(!engine->OnInit())
    LOG_FATAL(" | << Engine::OnInit failed");
  // Engine running.
  engine->OnRun();
  // Engine saving all configurations.
  engine->OnSave();
  // Save configurations of the engine to json. Failing only loses the window
  // size for the next run: log it and keep shutting down cleanly.
  std::ofstream fOut(path.ConfigPath / "eng.json", std::ios::out | std::ios::trunc);
  if(!fOut.is_open())
  {
    LOG_ERROR(" | << CONFIGURATION could not be written [OUT]: eng.json");
  }
  else
  {
    fJson = config.Save();
    fOut << fJson;
    fOut.close();
  }
  // Cleaning the engine resources.
  engine->OnDestroy();
  // Reset the engine to destroy everything.
  engine.reset();
  // Out
  LOG_INFO(" | Engine Out, cya.");
  return 0;
}
