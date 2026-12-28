// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Object/PoolSystems.hpp"
#include "Engine/Render/Light/Light.hpp"
#include "Engine/Render/Light/Lighting.hpp"
// | -------------------------------
#include <memory>
// | -------------------------------

TEST_CASE("Light: a round one is strongest in its center and ends at its radius")
{
  const ENG::Light light{.m_position = {100, 50}, .m_radius = 40};
  CHECK(light.GetStrength({100, 50}) == doctest::Approx(1.0));
  CHECK(light.GetStrength({120, 50}) == doctest::Approx(0.5625));   // (1 - 0.5^2)^2
  CHECK(light.GetStrength({100, 70}) == doctest::Approx(light.GetStrength({80, 50})));
  CHECK(light.GetStrength({140, 50}) == 0.0f);
  CHECK(light.GetStrength({500, 50}) == 0.0f);

  ENG::Light flat = light;
  flat.m_falloff  = 0.5f;
  CHECK(flat.GetStrength({120, 50}) > light.GetStrength({120, 50}));
  flat.m_radius = 0.0f;
  CHECK(flat.GetStrength({100, 50}) == 0.0f);
}

TEST_CASE("Light: a cone only lights where it looks")
{
  // Down, 60 degrees: 30 to each side.
  const ENG::Light cone{.m_radius = 100, .m_angle = 90, .m_cone = 60, .m_softness = 0.5f};
  const ENG::Light round{.m_radius = 100};
  CHECK(cone.GetStrength({0, 50}) == doctest::Approx(round.GetStrength({0, 50})));
  CHECK(cone.GetStrength({0, -50}) == 0.0f);
  CHECK(cone.GetStrength({50, 0}) == 0.0f);
  const float side = cone.GetStrength({20, 50});   // 22 degrees: in the part that fades out
  CHECK(side > 0.0f);
  CHECK(side < round.GetStrength({20, 50}));

  // Through the left, where the angles go from 180 to -180.
  const ENG::Light left{.m_radius = 100, .m_angle = 180, .m_cone = 40, .m_softness = 0.0f};
  CHECK(left.GetStrength({-50, 5}) > 0.5f);
  CHECK(left.GetStrength({-50, -5}) > 0.5f);
  ENG::Light turned = left;
  turned.m_angle    = 180 + 720;
  CHECK(turned.GetStrength({-50, 5}) == doctest::Approx(left.GetStrength({-50, 5})));
}

TEST_CASE("Light: touches a rectangle")
{
  const ENG::Light light{.m_position = {0, 0}, .m_radius = 10};
  CHECK(light.Touches({-100, -100, 200, 200}));
  CHECK(light.Touches({9, -5, 50, 10}));
  CHECK_FALSE(light.Touches({11, -5, 50, 10}));
  CHECK_FALSE(light.Touches({8, 8, 50, 50}));   // the corner is farther than the radius
}

TEST_CASE("Lighting: adds the lights to the ambient")
{
  ENG::Lighting lighting;
  CHECK_FALSE(lighting.IsNeeded());   // by day and without lights there is nothing to draw
  lighting.SetAmbient({0.1f, 0.2f, 0.3f});
  CHECK(lighting.IsNeeded());
  lighting.Add({.m_radius = 100, .m_color = {1.0f, 0.5f, 0.0f}, .m_intensity = 2.0f});
  lighting.Add({.m_position = {1000, 0}, .m_radius = 100});

  const ENG::Color lit = lighting.GetLightAt({0, 0});
  CHECK(lit.m_r == doctest::Approx(2.1));
  CHECK(lit.m_g == doctest::Approx(1.2));
  CHECK(lit.m_b == doctest::Approx(0.3));
  CHECK(lighting.GetLightAt({500, 0}) == lighting.GetAmbient());

  lighting.Clear();
  CHECK(lighting.GetLights().empty());
  CHECK(lighting.GetAmbient().m_b == doctest::Approx(0.3));
  lighting.SetAmbient({});
  CHECK_FALSE(lighting.IsNeeded());
}

TEST_CASE("CollectLights: the lights go with their objects")
{
  ENG::ObjectPool pool;
  const auto add = [&](ENG::Vector2 at) -> ENG::Object&
  {
    ENG::Object* obj = pool.Get(pool.Add(std::make_unique<ENG::Object>("Lamp")));
    obj->SetPosition(at);
    obj->UpdateRenderPosition();
    obj->AddComponent<ENG::ILight>(ENG::Light{.m_position = {5, 0}, .m_radius = 20, .m_angle = 10, .m_cone = 90});
    return *obj;
  };
  add({100, 200}).SetAngle(30);
  add({1, 1}).SetVisible(false);
  add({2, 2}).GetComponent<ENG::ILight>()->m_on = false;
  add({3, 3}).SetRenderSpace(ENG::RenderSpace::Screen);
  pool.Add(std::make_unique<ENG::Object>("Dark"));
  pool.PushObjects();
  for (const ENG::ObjectID id : pool.GetAllIDs())
    pool.Get(id)->UpdateRenderPosition();

  ENG::Lighting lighting;
  ENG::CollectLights(pool, lighting);
  REQUIRE(lighting.GetLights().size() == 1);
  CHECK(lighting.GetLights()[0].m_position == ENG::Vector2{105, 200});
  CHECK(lighting.GetLights()[0].m_angle == doctest::Approx(40));
}
