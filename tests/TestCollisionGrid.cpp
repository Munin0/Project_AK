// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Map/CollisionGrid.hpp"
#include "Engine/Map/MapData.hpp"
// | -------------------------------

using namespace ENG;

namespace
{
  /// @brief 3 x 2 orthogonal map of 16 x 8 cells.
  MapData MakeMap()
  {
    MapData map;
    map.m_tileSize = {16.0f, 8.0f};
    map.m_width    = 3;
    map.m_height   = 2;
    return map;
  }

  TileLayerData MakeLayer(int width, int height)
  {
    TileLayerData layer;
    layer.m_width  = width;
    layer.m_height = height;
    layer.m_tiles.assign(static_cast<size_t>(width) * static_cast<size_t>(height), EMPTY_TILE);
    return layer;
  }
}

TEST_CASE("CollisionGrid: outside the grid is solid, also in an empty grid")
{
  const CollisionGrid grid(MakeMap());
  CHECK_FALSE(grid.IsSolid(0, 0));
  CHECK_FALSE(grid.IsSolid(2, 1));
  CHECK(grid.IsSolid(-1, 0));
  CHECK(grid.IsSolid(3, 0));
  CHECK(grid.IsSolid(0, 2));
  CHECK(CollisionGrid{}.IsSolid(0, 0));
}

TEST_CASE("CollisionGrid: layers are merged and tile id 0 is a tile")
{
  CollisionGrid grid(MakeMap());
  TileLayerData a = MakeLayer(3, 2);
  a.m_tiles[1] = 0;                    // cell (1, 0)
  TileLayerData b = MakeLayer(3, 2);
  b.m_tiles[5] = 7;                    // cell (2, 1)
  REQUIRE(grid.AddLayer(a));
  REQUIRE(grid.AddLayer(b));
  CHECK(grid.IsSolid(1, 0));
  CHECK(grid.IsSolid(2, 1));
  CHECK_FALSE(grid.IsSolid(0, 0));

  grid.SetSolid(1, 0, false);
  CHECK_FALSE(grid.IsSolid(1, 0));
  grid.SetSolid(99, 99, true);         // ignored
}

TEST_CASE("CollisionGrid: a layer of another size is refused whole")
{
  CollisionGrid grid(MakeMap());
  TileLayerData wide = MakeLayer(4, 2);
  wide.m_tiles.assign(wide.m_tiles.size(), 1);
  CHECK_FALSE(grid.AddLayer(wide));

  TileLayerData cut = MakeLayer(3, 2);
  cut.m_tiles.assign(2, 1);            // says 3 x 2, brings 2 tiles
  CHECK_FALSE(grid.AddLayer(cut));
  CHECK_FALSE(grid.IsSolid(0, 0));
}

TEST_CASE("CollisionGrid: world and grid coordinates, with position and scale")
{
  CollisionGrid grid(MakeMap(), 2.0f);  // cells of 32 x 16
  grid.SetPosition({100.0f, 50.0f});
  const Vector2 center = grid.GridToWorld(1.5f, 0.5f);
  CHECK(center.x == doctest::Approx(148.0f));
  CHECK(center.y == doctest::Approx(58.0f));
  const Vector2 back = grid.WorldToGrid(center);
  CHECK(back.x == doctest::Approx(1.5f));
  CHECK(back.y == doctest::Approx(0.5f));

  grid.SetSolid(1, 0, true);
  CHECK(grid.IsBlockedAtWorld(center));
  CHECK_FALSE(grid.IsBlockedAtWorld({101.0f, 51.0f}));
  CHECK(grid.IsBlockedAtWorld({99.0f, 51.0f}));   // just left of the map: cell -1, not 0
}
