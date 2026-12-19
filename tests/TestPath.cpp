// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Services/WorldSaver.hpp"
#include "Engine/Utils/Config.hpp"
#include "Engine/Utils/Path.hpp"
// | -------------------------------
#include "nlohmann/json.hpp"
// | -------------------------------
#include <filesystem>
#include <fstream>
// | -------------------------------

using ENG::Path;
namespace fs = std::filesystem;

namespace
{
  /// @brief Puts Path's user folders back as they were when the test ends.
  struct KeepUserPath
  {
    fs::path user  = Path::Get().UserPath;
    fs::path saves = Path::Get().SavesPath;
    ~KeepUserPath() { Path::Get().UserPath = user; Path::Get().SavesPath = saves; }
  };
}

TEST_CASE("Path: SetUserPath creates the user and saves folders")
{
  KeepUserPath keep;
  const fs::path dir = fs::temp_directory_path() / "ak_tests" / "user_dir";
  fs::remove_all(dir);
  REQUIRE(Path::Get().SetUserPath(dir));
  CHECK(fs::is_directory(dir / "saves"));
  CHECK(Path::Get().SavesPath == Path::Get().UserPath / "saves/");
}

TEST_CASE("Path: portable.txt next to the executable keeps everything there")
{
  KeepUserPath keep;
  const fs::path exe      = Path::Get().ExecutableDir();
  const fs::path marker   = exe / Path::PORTABLE_FILE;
  const fs::path portable = exe / Path::PORTABLE_DIR;
  std::ofstream(marker) << "portable";
  REQUIRE(Path::Get().InitUserPath("AKEngine", "AKTests"));   // never reaches SDL_GetPrefPath
  CHECK(Path::Get().IsPortable());
  CHECK(fs::equivalent(Path::Get().UserPath, portable));
  CHECK(fs::is_directory(portable / "saves"));
  fs::remove(marker);
  fs::remove_all(portable);
}

TEST_CASE("WorldSaver: save names go to the saves folder")
{
  KeepUserPath keep;
  REQUIRE(Path::Get().SetUserPath(fs::temp_directory_path() / "ak_tests" / "user_saves"));
  CHECK(ENG::WorldSaver::ResolveSavePath("slot1.ak") == Path::Get().SavesPath / "slot1.ak");
  const fs::path absolute = fs::temp_directory_path() / "elsewhere.ak";
  CHECK(ENG::WorldSaver::ResolveSavePath(absolute.string()) == absolute);
}

TEST_CASE("EngineConfig: the player's file only changes the player's settings")
{
  ENG::EngineConfig config;
  config.Load(nlohmann::json::parse(R"({
    "name": "Game", "app": {"org": "Studio", "name": "GameDir"},
    "screen": {"w": 1280, "h": 720}, "canvas": {"w": 1920, "h": 1080},
    "fullscreen": false, "audio": {"music": 70, "sfx": 60}})"));
  CHECK(config.m_orgName == "Studio");
  CHECK(config.GetAppName() == "GameDir");

  config.LoadUser(nlohmann::json::parse(R"({
    "name": "Hacked", "canvas": {"w": 10, "h": 10}, "app": {"org": "X"},
    "screen": {"w": 800, "h": 600}, "fullscreen": true, "audio": {"music": 10}})"));
  CHECK(config.m_title == "Game");          // not the player's
  CHECK(config.m_canvasWidth == 1920);
  CHECK(config.m_orgName == "Studio");
  CHECK(config.m_viewWidth == 800);         // the player's
  CHECK(config.m_eFullscreen);
  CHECK(config.m_musicVolume == 10.0f);
  CHECK(config.m_sfxVolume == 60.0f);       // missing key: kept

  const nlohmann::json saved = config.Save();
  CHECK_FALSE(saved.contains("name"));
  CHECK_FALSE(saved.contains("canvas"));
  CHECK(saved["screen"]["w"] == 800);
}

TEST_CASE("EngineConfig: without an app name the title names the folder")
{
  ENG::EngineConfig config;
  config.Load(nlohmann::json::parse(R"({"name": "Only Title"})"));
  CHECK(config.m_orgName == "AKEngine");
  CHECK(config.GetAppName() == "Only Title");
}
