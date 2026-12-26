// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Services/CSVManager.hpp"
#include "Engine/Utils/Path.hpp"
// | -------------------------------
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
// | -------------------------------

namespace fs = std::filesystem;

namespace
{
  /// @brief Assets folder of the test with a dialog.csv; Path is put back at the end.
  struct CsvFolder
  {
    fs::path old = ENG::Path::Get().AssetsPath;
    CsvFolder()
    {
      const fs::path dir = fs::temp_directory_path() / "ak_tests" / "csv";
      fs::create_directories(dir);
      std::ofstream(dir / "dialog.csv", std::ios::binary)
        << "id,es,en\n"
           "hello,¡Hola!,Hello!\n"
           "ask,\"¿Vienes, o no?\",\"Coming, or not?\"\n"
           "bye,Adiós,Bye\n";
      ENG::Path::Get().AssetsPath = dir;
    }
    ~CsvFolder() { ENG::Path::Get().AssetsPath = old; }
  };
}

TEST_CASE("CSVManager: texts by language and id")
{
  CsvFolder folder;
  ENG::CSVManager csv;
  REQUIRE(csv.Load("dialog.csv", "Dialogs"));
  CHECK(csv.GetText("es", "hello", "Dialogs") == "¡Hola!");
  CHECK(csv.GetText("en", "ask", "Dialogs") == "Coming, or not?");   // quoted comma

  CHECK(csv.GetText("fr", "hello", "Dialogs") == "##ERROR##");
  CHECK(csv.GetText("es", "nothing", "Dialogs") == "##ERROR##");
  CHECK(csv.GetText("es", "hello", "Other") == "##ERROR##");
}

TEST_CASE("CSVManager: ranges include both ends, a wrong one is empty")
{
  CsvFolder folder;
  ENG::CSVManager csv;
  REQUIRE(csv.Load("dialog.csv", "Dialogs"));
  CHECK(csv.GetRangeText("es", "hello", "bye", "Dialogs") ==
        std::vector<std::string>{"¡Hola!", "¿Vienes, o no?", "Adiós"});
  CHECK(csv.GetRangeText("en", "ask", "ask", "Dialogs").size() == 1);
  CHECK(csv.GetRangeText("es", "bye", "hello", "Dialogs").empty());
  CHECK(csv.GetRangeText("es", "hello", "nothing", "Dialogs").empty());
  CHECK(csv.GetRangeText("fr", "hello", "bye", "Dialogs").empty());
}

TEST_CASE("CSVManager: a missing file or a used key is not loaded")
{
  CsvFolder folder;
  ENG::CSVManager csv;
  CHECK_FALSE(csv.Load("missing.csv", "Dialogs"));
  REQUIRE(csv.Load("dialog.csv", "Dialogs"));      // the failed load did not take the key
  CHECK_FALSE(csv.Load("dialog.csv", "Dialogs"));
  csv.Clear();
  CHECK(csv.GetText("es", "hello", "Dialogs") == "##ERROR##");
}
