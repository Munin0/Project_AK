// | -------------------------------
#include "Engine/Utils/Path.hpp"
#include "Game/Game.hpp"
// | -------------------------------
#include "Engine/Engine.hpp"
#include "Engine/Utils/CrashReport.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Config.hpp"
// | -------------------------------
#include "nlohmann/json_fwd.hpp"
#include <nlohmann/json.hpp>
// | -------------------------------
#include <filesystem>
#include <fstream>
#include <ios>
#include <memory>
#include <optional>
#include <string>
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

namespace
{
  /// @brief Reads a JSON file; nullopt (logged) if it is missing (when @p required) or broken.
  std::optional<nlohmann::json> ReadJson(const std::filesystem::path& file, bool required)
  {
    std::ifstream f(file);
    if (!f.is_open())
    {
      if (required)
        LOG_ERROR("CONFIGURATION " + file.string() + " doesn't exist, using defaults");
      return std::nullopt;
    }
    // A broken file (bad syntax, wrong types) is not fatal: keep what we have.
    try
    {
      nlohmann::json j;
      f >> j;
      return j;
    }
    catch (const nlohmann::json::exception& e)
    {
      LOG_ERROR("CONFIGURATION " + file.string() + " is not valid, ignored: " + std::string(e.what()));
      return std::nullopt;
    }
  }
}

int main(void)
{
  // The window of a fatal error, in the language of the game.
  auto& crashTexts = ENG::CrashReport::GetTexts();
  crashTexts.m_intro   = "El juego encontró un error y tiene que cerrarse.";
  crashTexts.m_savedIn = "Los detalles se guardaron en:";
  // Configurations object: defaults, overwritten by the game's eng.json, then by the player's.
  ENG::EngineConfig config;
  config.m_eFullscreen = false;
  config.m_title       = "Project_AK";
  config.m_viewHeight  = 1080;
  config.m_viewWidth   = 1920;
  auto& path = ENG::Path::Get();
  // 1. The game's defaults (read-only, next to the executable): also names the user folder.
  if (auto j = ReadJson(path.ConfigPath / "eng.json", true))
  {
    try { config.Load(*j); }
    catch (const nlohmann::json::exception& e) { LOG_ERROR("CONFIGURATION eng.json has a wrong type: " + std::string(e.what())); }
  }
  // 2. The per-user folder (player settings, input.json, imgui.ini, saves).
  path.InitUserPath(config.m_orgName, config.GetAppName());
  // 3. The player's settings over the game's (window, fullscreen, audio).
  const std::filesystem::path userConfig = path.UserPath / "eng.json";
  if (auto j = ReadJson(userConfig, false))
  {
    try { config.LoadUser(*j); }
    catch (const nlohmann::json::exception& e) { LOG_ERROR("CONFIGURATION user eng.json has a wrong type: " + std::string(e.what())); }
  }
  // Pointer to the Engine object.
  auto engine = std::make_unique<ENG::Engine>(config, std::make_unique<APP::Game>());
  // First configurations of the engine.
  if(!engine->OnInit())
    LOG_FATAL("Engine::OnInit failed");
  // Engine running.
  engine->OnRun();
  // Engine saving all configurations.
  engine->OnSave();
  // Save the player's settings. Failing only loses them for the next run: log it and
  // keep shutting down cleanly.
  std::ofstream fOut(userConfig, std::ios::out | std::ios::trunc);
  if(!fOut.is_open())
  {
    LOG_ERROR("CONFIGURATION could not be written [OUT]: " + userConfig.string());
  }
  else
  {
    fOut << config.Save().dump(2);
    fOut.close();
  }
  // Cleaning the engine resources.
  engine->OnDestroy();
  // Reset the engine to destroy everything.
  engine.reset();
  // Out
  LOG_INFO("Engine Out, cya.");
  return 0;
}
