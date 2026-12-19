// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Component/ComponentSerializers.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Services/WorldSaver.hpp"
#include "Engine/Utils/Path.hpp"
// | -------------------------------
#include "nlohmann/json.hpp"
// | -------------------------------
#include <filesystem>
// | -------------------------------

namespace
{
  /// @brief A "game" component: registered from outside the engine, like APP::IStats.
  class TestHealth : public ENG::IComponent
  {
    public:
      int m_hp    = 0;
      int m_armor = 0;
      NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(TestHealth, m_hp, m_armor)
  };
}

TEST_CASE("WorldSaver: a registered game component survives a save to disk")
{
  namespace fs = std::filesystem;
  auto& path = ENG::Path::Get();
  const fs::path oldUser = path.UserPath, oldSaves = path.SavesPath;
  REQUIRE(path.SetUserPath(fs::temp_directory_path() / "ak_tests" / "user_save"));

  // The registry the engine's WorldSaver reads must be the one this code registers in
  // (one list for the whole program, also with the engine as a shared library).
  ENG::ComponentSerializers::Register<TestHealth>("test_health");
  REQUIRE(ENG::ComponentSerializers::Find("test_health") != nullptr);

  ENG::Object hero("Hero");
  hero.SetPosition({12, 34});
  auto& health = hero.AddComponent<TestHealth>();
  health.m_hp    = 7;
  health.m_armor = 3;

  ENG::WorldSaver out;
  out.SaveObject(hero.Save());
  REQUIRE(out.SaveToDisk("roundtrip.ak"));
  CHECK(fs::exists(path.SavesPath / "roundtrip.ak"));

  ENG::WorldSaver in;
  REQUIRE(in.LoadFromDisk("roundtrip.ak"));
  const ENG::ObjectState* state = in.GetObject("Hero");
  REQUIRE(state != nullptr);

  ENG::Object copy("Hero");
  copy.Load(*state);
  CHECK(copy.GetPosition().x == doctest::Approx(12));
  CHECK(copy.GetPosition().y == doctest::Approx(34));
  const TestHealth* loaded = copy.GetComponent<TestHealth>();
  REQUIRE(loaded != nullptr);
  CHECK(loaded->m_hp == 7);
  CHECK(loaded->m_armor == 3);

  ENG::ComponentSerializers::Clear();
  path.UserPath  = oldUser;
  path.SavesPath = oldSaves;
}
