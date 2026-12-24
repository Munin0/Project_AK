// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Map/MapData.hpp"
#include "Engine/Map/MapLayerRules.hpp"
#include "Engine/Map/SceneMap.hpp"
#include "Engine/Render/Camera/Camera2D.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <numbers>
// | -------------------------------

using doctest::Approx;

namespace
{
  void CheckPos(const ENG::Camera2D& cam, float x, float y)
  {
    CHECK(cam.GetPosition().x == Approx(x));
    CHECK(cam.GetPosition().y == Approx(y));
  }
}

TEST_CASE("Camera2D: SetClamp keeps the view inside the rectangle")
{
  ENG::Camera2D cam(1280.0f, 720.0f);   // view 1280x720 at zoom 1
  CHECK_FALSE(cam.HasClamp());

  cam.SetClamp({0.0f, 0.0f, 2000.0f, 1000.0f});
  CHECK(cam.HasClamp());
  CheckPos(cam, 640.0f, 360.0f);        // clamped at once from (0, 0)

  cam.SetPosition(5000.0f, 5000.0f);
  CheckPos(cam, 1360.0f, 640.0f);       // right / bottom edges
  cam.Move({-10000.0f, 0.0f});
  CheckPos(cam, 640.0f, 640.0f);
  cam.Follow({1000.0f, 500.0f}, 0.016f);
  CheckPos(cam, 1000.0f, 500.0f);       // inside: untouched
}

TEST_CASE("Camera2D: zoom, viewport size and rotation change the clamp range")
{
  ENG::Camera2D cam(1280.0f, 720.0f);
  cam.SetClamp({0.0f, 0.0f, 2000.0f, 1000.0f});

  // Zoom in: the view is smaller, so the camera reaches closer to the edges.
  cam.SetZoom(2.0f);                    // view 640x360
  cam.SetPosition(0.0f, 0.0f);
  CheckPos(cam, 320.0f, 180.0f);

  // Zoom out from there: the view grows and is pushed back inside.
  cam.SetZoom(1.0f);
  CheckPos(cam, 640.0f, 360.0f);

  // A bigger window does the same.
  cam.Resize(1600.0f, 900.0f);
  CheckPos(cam, 800.0f, 450.0f);

  // Rotated 90 degrees the visible box is 900x1600: taller than the clamp, so Y is free.
  cam.Resize(1280.0f, 720.0f);
  cam.SetClamp({0.0f, 0.0f, 2000.0f, 2000.0f});
  cam.SetRotation(std::numbers::pi_v<float> * 0.5f);   // box 720x1280
  cam.SetPosition(0.0f, 0.0f);
  CheckPos(cam, 360.0f, 640.0f);
}

TEST_CASE("Camera2D: an axis the view does not fit in is left as given; {} removes the clamp")
{
  ENG::Camera2D cam(1280.0f, 720.0f);
  cam.SetClamp({0.0f, 0.0f, 2000.0f, 500.0f});   // shorter than the view
  cam.SetPosition(0.0f, -999.0f);
  CheckPos(cam, 640.0f, -999.0f);                // X clamped, Y untouched

  cam.SetZoom(0.5f);                             // view 2560x1440: larger on both axes
  cam.SetPosition(-50.0f, 7.0f);
  CheckPos(cam, -50.0f, 7.0f);

  cam.SetZoom(1.0f);
  cam.SetClamp({});
  CHECK_FALSE(cam.HasClamp());
  cam.SetPosition(-5.0f, -5.0f);
  CheckPos(cam, -5.0f, -5.0f);
}

TEST_CASE("SceneMap::GetBounds: orthogonal and isometric maps")
{
  ENG::SceneMap empty;
  const ENG::Rectangle none = empty.GetBounds();
  CHECK(none.w == 0.0f);
  CHECK(none.h == 0.0f);

  // No layers: only the grid is built, so no atlas is needed.
  ENG::MapData ortho;
  ortho.m_width    = 64;
  ortho.m_height   = 18;
  ortho.m_tileSize = {16.0f, 16.0f};
  ENG::SceneMap map;
  REQUIRE(map.Load(ortho, {"unused"}, ENG::MapLayerRules{}, 2.0f));
  ENG::Rectangle b = map.GetBounds();
  CHECK(b.x == Approx(0.0f));
  CHECK(b.y == Approx(0.0f));
  CHECK(b.w == Approx(2048.0f));
  CHECK(b.h == Approx(576.0f));

  // Isometric 4x2 cells of 64x32: the box around the diamond.
  ENG::MapData iso;
  iso.m_orientation = ENG::TileOrientation::Isometric;
  iso.m_width       = 4;
  iso.m_height      = 2;
  iso.m_tileSize    = {64.0f, 32.0f};
  REQUIRE(map.Load(iso, {"unused"}, ENG::MapLayerRules{}, 1.0f));
  b = map.GetBounds();
  CHECK(b.x == Approx(-32.0f));
  CHECK(b.y == Approx(0.0f));
  CHECK(b.w == Approx(192.0f));
  CHECK(b.h == Approx(96.0f));
}

TEST_CASE("Camera2D: dead zone, Follow only moves when the target leaves it")
{
  ENG::Camera2D cam(1000.0f, 500.0f);   // view 1000x500
  cam.SetDeadZone(0.2f, 0.4f);          // zone 200x200 centered on the camera
  const ENG::Rectangle zone = cam.GetDeadZoneRect();
  CHECK(zone.w == Approx(200.0f));
  CHECK(zone.h == Approx(200.0f));
  CHECK(zone.x == Approx(-100.0f));

  // Inside the zone: the camera stays.
  cam.Follow({90.0f, -90.0f}, 0.016f);
  CheckPos(cam, 0.0f, 0.0f);

  // 30 past the right edge: the camera moves 30, the target stays on the edge.
  cam.Follow({130.0f, 0.0f}, 0.016f);
  CheckPos(cam, 30.0f, 0.0f);
  // Back inside (it walks back a bit): still.
  cam.Follow({60.0f, 0.0f}, 0.016f);
  CheckPos(cam, 30.0f, 0.0f);
  // Out through the top-left: both axes.
  cam.Follow({-100.0f, -150.0f}, 0.016f);
  CheckPos(cam, 0.0f, -50.0f);

  // SetPosition ignores it.
  cam.SetPosition(500.0f, 500.0f);
  CheckPos(cam, 500.0f, 500.0f);

  // 0 on an axis = follows exactly there; values are clamped to [0, 1].
  cam.SetDeadZone(0.0f, 7.0f);
  CHECK(cam.GetDeadZone().y == Approx(1.0f));
  cam.Follow({510.0f, 520.0f}, 0.016f);
  CheckPos(cam, 510.0f, 500.0f);
}

TEST_CASE("Camera2D: the clamp is applied after the dead zone")
{
  ENG::Camera2D cam(1000.0f, 500.0f);
  cam.SetClamp({0.0f, 0.0f, 3000.0f, 1000.0f});   // camera starts clamped at (500, 250)
  cam.SetDeadZone(0.2f, 0.4f);

  cam.Follow({2950.0f, 250.0f}, 0.016f);           // far right: zone says 2850, clamp says 2500
  CheckPos(cam, 2500.0f, 250.0f);
}
