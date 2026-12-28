// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Component/ComponentSerializers.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Services/WorldSaver.hpp"
#include "Engine/Utils/Path.hpp"
#include "Engine/Utils/RawGeometry.hpp"
// | -------------------------------
#include "nlohmann/json.hpp"
// | -------------------------------
#include <filesystem>
#include <vector>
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

TEST_CASE("WorldSaver: the native components survive a save to disk")
{
  namespace fs = std::filesystem;
  auto& path = ENG::Path::Get();
  const fs::path oldUser = path.UserPath, oldSaves = path.SavesPath;
  REQUIRE(path.SetUserPath(fs::temp_directory_path() / "ak_tests" / "user_save_native"));

  // Every value is different from its default, so a lost field is noticed.
  ENG::Object crate("Crate");
  crate.SetPosition({5, 6});
  auto& body = crate.AddComponent<ENG::IRigidBody>();
  body.SetBodyType(ENG::BodyType::Kinematic);
  body.SetVelocity({1, 2});
  body.SetForce({3, 4});
  body.SetDrag(0.5f);
  body.SetGravity(900.0f);
  body.SetMass(5.0f);
  body.SetRebound(0.25f);
  body.SetFriction(70.0f);
  auto& box = crate.AddComponent<ENG::IBoundingBox>(ENG::Vector2{10, 20}, true);
  box.SetOffset({1, 3});
  box.SetCategory(2u);
  box.SetMask(4u);
  crate.AddComponent<ENG::ICircleBox>(8.0f, true);
  crate.AddComponent<ENG::IColor>(0.1f, 0.2f, 0.3f, 0.4f);
  crate.AddComponent<ENG::ILight>(ENG::Light{.m_position = {3, 4}, .m_radius = 50, .m_color = {1.0f, 0.5f, 0.25f}, .m_intensity = 1.5f,
                                             .m_falloff = 3, .m_angle = 90, .m_cone = 60, .m_softness = 0.5f, .m_glow = 0.25f}).m_on = false;

  // Without a body: it must not get one on load.
  ENG::Object plain("Plain");

  ENG::WorldSaver out;
  out.SaveObject(crate.Save());
  out.SaveObject(plain.Save());
  REQUIRE(out.SaveToDisk("native.ak"));

  ENG::WorldSaver in;
  REQUIRE(in.LoadFromDisk("native.ak"));
  const ENG::ObjectState* state = in.GetObject("Crate");
  REQUIRE(state != nullptr);
  ENG::Object copy("Crate");
  copy.Load(*state);

  const auto* rb = copy.GetComponent<ENG::IRigidBody>();
  REQUIRE(rb != nullptr);
  CHECK(rb->GetBodyType() == ENG::BodyType::Kinematic);
  CHECK(rb->GetVelocity().x == doctest::Approx(1));
  CHECK(rb->GetVelocity().y == doctest::Approx(2));
  CHECK(rb->GetForce().x == doctest::Approx(3));
  CHECK(rb->GetForce().y == doctest::Approx(4));
  CHECK(rb->GetDrag() == doctest::Approx(0.5));
  CHECK(rb->GetGravity() == doctest::Approx(900));
  CHECK(rb->GetMass() == doctest::Approx(5));
  CHECK(rb->GetRebound() == doctest::Approx(0.25));
  CHECK(rb->GetFriction() == doctest::Approx(70));

  const auto* bb = copy.GetComponent<ENG::IBoundingBox>();
  REQUIRE(bb != nullptr);
  CHECK(bb->GetSize().x == doctest::Approx(10));
  CHECK(bb->GetSize().y == doctest::Approx(20));
  CHECK(bb->IsTrigger());
  CHECK(bb->GetOffset().x == doctest::Approx(1));
  CHECK(bb->GetOffset().y == doctest::Approx(3));
  CHECK(bb->GetCategory() == 2u);
  CHECK(bb->GetMask() == 4u);

  const auto* circle = copy.GetComponent<ENG::ICircleBox>();
  REQUIRE(circle != nullptr);
  CHECK(circle->GetRadius() == doctest::Approx(8));
  CHECK(circle->IsTrigger());

  const auto* light = copy.GetComponent<ENG::ILight>();
  REQUIRE(light != nullptr);
  CHECK_FALSE(light->m_on);
  CHECK(light->m_light.m_position == ENG::Vector2{3, 4});
  CHECK(light->m_light.m_radius == doctest::Approx(50));
  CHECK(light->m_light.m_color == ENG::Color(1.0f, 0.5f, 0.25f));
  CHECK(light->m_light.m_intensity == doctest::Approx(1.5));
  CHECK(light->m_light.m_falloff == doctest::Approx(3));
  CHECK(light->m_light.m_angle == doctest::Approx(90));
  CHECK(light->m_light.m_cone == doctest::Approx(60));
  CHECK(light->m_light.m_softness == doctest::Approx(0.5));
  CHECK(light->m_light.m_glow == doctest::Approx(0.25));

  const auto* color = copy.GetComponent<ENG::IColor>();
  REQUIRE(color != nullptr);
  CHECK(color->GetColor().m_r == doctest::Approx(0.1));
  CHECK(color->GetColor().m_a == doctest::Approx(0.4));

  const ENG::ObjectState* plainState = in.GetObject("Plain");
  REQUIRE(plainState != nullptr);
  CHECK_FALSE(plainState->m_rbData.has_value());

  path.UserPath  = oldUser;
  path.SavesPath = oldSaves;
}

TEST_CASE("WorldSaver: the animation playback survives a save to disk")
{
  namespace fs = std::filesystem;
  auto& path = ENG::Path::Get();
  const fs::path oldUser = path.UserPath, oldSaves = path.SavesPath;
  REQUIRE(path.SetUserPath(fs::temp_directory_path() / "ak_tests" / "user_save_anim"));

  // With rectangles: it needs no atlas (Object::Load() does, so the state is checked here).
  const std::vector<ENG::Rectangle> rects(4, ENG::Rectangle{0, 0, 8, 8});
  ENG::Object cat("Cat");
  auto& anim = cat.AddComponent<ENG::IAnimator>("Atlas", "Idle", rects, 10.0f);
  anim.Play();
  anim.Advance(0.25f);   // 10 frames/s: 2 frames and half of the next one
  REQUIRE(anim.GetCurrentFrame() == 2);

  ENG::WorldSaver out;
  out.SaveObject(cat.Save());
  REQUIRE(out.SaveToDisk("anim.ak"));
  ENG::WorldSaver in;
  REQUIRE(in.LoadFromDisk("anim.ak"));
  const ENG::ObjectState* state = in.GetObject("Cat");
  REQUIRE(state != nullptr);
  REQUIRE(state->m_anData.has_value());
  CHECK(state->m_anData->m_playing);
  CHECK(state->m_anData->m_currentFrame == 2);
  CHECK(state->m_anData->m_elapsed == doctest::Approx(0.05));

  // The restored animator goes on from there.
  ENG::IAnimator copy("Atlas", "Idle", rects, 10.0f);
  copy.RestorePlayback(state->m_anData->m_currentFrame, state->m_anData->m_elapsed, state->m_anData->m_playing);
  copy.Advance(0.06f);
  CHECK(copy.GetCurrentFrame() == 3);

  // Values outside the animation (a broken save) do not break it.
  copy.RestorePlayback(99, 1e30f, true);
  CHECK(copy.GetCurrentFrame() == 0);
  CHECK(copy.GetElapsed() == doctest::Approx(0));

  path.UserPath  = oldUser;
  path.SavesPath = oldSaves;
}
