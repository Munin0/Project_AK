// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Component/ComponentSerializers.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Services/WorldSaver.hpp"
// | -------------------------------
#include "nlohmann/json.hpp"
// | -------------------------------
#include <filesystem>
#include <stdexcept>
#include <string>
// | -------------------------------

namespace
{
  using Serializers = ENG::ComponentSerializers;

  struct Health : ENG::IComponent
  {
    int m_hp = 0;
    NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Health, m_hp)
  };

  struct Mana : ENG::IComponent
  {
    int m_mp = 0;
    NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Mana, m_mp)
  };

  /// @brief A component whose to_json always fails.
  struct Broken : ENG::IComponent {};
  void to_json(nlohmann::json&, const Broken&) { throw std::runtime_error("broken to_json"); }
  void from_json(const nlohmann::json&, Broken&) {}

  /// @brief Leaves the registry (global) empty for the other tests, also if a check fails.
  struct CleanRegistry
  {
    CleanRegistry() { Serializers::Clear(); }
    ~CleanRegistry() { Serializers::Clear(); }
  };
}

TEST_CASE("Serializers: a component that fails to save does not stop the others")
{
  CleanRegistry clean;
  Serializers::Register<Broken>("broken");   // first: the one after it must still be saved
  Serializers::Register<Health>("health");

  ENG::Object obj("obj");
  obj.AddComponent<Broken>();
  obj.AddComponent<Health>().m_hp = 7;

  ENG::ObjectState state;
  REQUIRE_NOTHROW(state = obj.Save());
  CHECK_FALSE(state.m_components.contains("broken"));
  REQUIRE(state.m_components.contains("health"));
  CHECK(state.m_components.at("health").at("m_hp") == 7);
}

TEST_CASE("Serializers: a component with wrong data is not loaded, the others are")
{
  CleanRegistry clean;
  Serializers::Register<Health>("health");
  Serializers::Register<Mana>("mana");

  ENG::ObjectState state = ENG::Object("obj").Save();
  state.m_components["health"]  = {{"m_hp", "text"}};
  state.m_components["mana"]    = {{"m_mp", 5}};
  state.m_components["unknown"] = {{"x", 1}};   // nobody registered it: logged

  ENG::Object fresh("fresh");
  REQUIRE_NOTHROW(fresh.Load(state));
  CHECK_FALSE(fresh.HasComponent<Health>());
  REQUIRE(fresh.HasComponent<Mana>());
  CHECK(fresh.GetComponent<Mana>()->m_mp == 5);

  ENG::Object had("had");
  had.AddComponent<Health>().m_hp = 3;
  had.Load(state);
  CHECK(had.GetComponent<Health>()->m_hp == 3);   // keeps what it had
}

TEST_CASE("Serializers: data that nobody registered survives a load and a save")
{
  CleanRegistry clean;
  const nlohmann::json data = {{"m_hp", 300}, {"list", {1, 2, 3}}};
  ENG::ObjectState saved = ENG::Object("obj").Save();
  saved.m_components["health"] = data;

  ENG::Object obj("obj");
  obj.Load(saved);
  CHECK_FALSE(obj.HasComponent<Health>());

  // Through the file too: it is written like any other component.
  const std::string file = (std::filesystem::temp_directory_path() / "ak_tests" / "unknown.ak").string();
  std::filesystem::create_directories(std::filesystem::path(file).parent_path());
  ENG::WorldSaver out, in;
  out.SaveObject(obj.Save());
  REQUIRE(out.SaveToDisk(file));
  REQUIRE(in.LoadFromDisk(file));
  const auto loaded = in.GetObject("obj");
  REQUIRE(loaded);
  CHECK(loaded->m_components.at("health") == data);

  // Registered at last: the data is there, and what the object has now is what is saved.
  Serializers::Register<Health>("health");
  obj.Load(*loaded);
  REQUIRE(obj.HasComponent<Health>());
  CHECK(obj.GetComponent<Health>()->m_hp == 300);
  obj.GetComponent<Health>()->m_hp = 5;
  CHECK(obj.Save().m_components.at("health").at("m_hp") == 5);

  // Loading a state without unknown data forgets the previous one.
  Serializers::Clear();
  obj.Load(saved);
  obj.Load(ENG::Object("obj").Save());
  CHECK(obj.Save().m_components.empty());
}

TEST_CASE("Serializers: a repeated key or type is ignored")
{
  CleanRegistry clean;
  Serializers::Register<Health>("health");
  Serializers::Register<Mana>("health");
  Serializers::Register<Health>("health2");
  CHECK(Serializers::GetAll().size() == 1);
  CHECK(Serializers::IsRegistered(typeid(Health)));
  CHECK_FALSE(Serializers::IsRegistered(typeid(Mana)));
}
