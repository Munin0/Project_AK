// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Utils/CrashReport.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Path.hpp"
// | -------------------------------
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
// | -------------------------------

// Fatal() is not tested here: it opens a window and closes the program.

namespace fs = std::filesystem;
using ENG::Path;

namespace
{
  /// @brief Puts Path's user folders back as they were when the test ends.
  struct KeepUserPath
  {
    fs::path user  = Path::Get().UserPath;
    fs::path saves = Path::Get().SavesPath;
    ~KeepUserPath() { Path::Get().UserPath = user; Path::Get().SavesPath = saves; }
  };

  std::string ReadAll(const fs::path& file)
  {
    std::ifstream in(file, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  }
}

TEST_CASE("CrashReport: the report has the error, the place and the last messages")
{
  LOG_INFO("TestCrashReport marker");
  const std::string report = ENG::CrashReport::BuildReport("No OpenGL", "Render.cpp:10, Init");
  CHECK(report.find("No OpenGL") != std::string::npos);
  CHECK(report.find("Render.cpp:10, Init") != std::string::npos);
#if defined(AK_ENABLE_LOG)
  CHECK(report.find("TestCrashReport marker") != std::string::npos);
#else
  CHECK(report.find("Last messages") == std::string::npos);   // Release has no log
#endif
  CHECK(ENG::CrashReport::BuildReport("No OpenGL").find("Where:") == std::string::npos);
}

TEST_CASE("CrashReport: reports go to <UserPath>/crash and never replace another one")
{
  KeepUserPath keep;
  const fs::path dir = fs::temp_directory_path() / "ak_tests" / "user_crash";
  fs::remove_all(dir);
  REQUIRE(Path::Get().SetUserPath(dir));
  CHECK_FALSE(fs::exists(dir / ENG::CrashReport::DIR));   // only created with the first report

  const fs::path first  = ENG::CrashReport::WriteReport("first");
  const fs::path second = ENG::CrashReport::WriteReport("second");
  REQUIRE_FALSE(first.empty());
  REQUIRE_FALSE(second.empty());
  CHECK(fs::equivalent(first.parent_path(), dir / ENG::CrashReport::DIR));
  CHECK(first != second);
  CHECK(ReadAll(first) == "first");
  CHECK(ReadAll(second) == "second");
}

TEST_CASE("CrashReport: a folder that cannot be created gives an empty path")
{
  KeepUserPath keep;
  const fs::path file = fs::temp_directory_path() / "ak_tests" / "not_a_folder";
  fs::create_directories(file.parent_path());
  std::ofstream(file) << "x";
  Path::Get().UserPath = file;
  CHECK(ENG::CrashReport::WriteReport("lost").empty());
}
