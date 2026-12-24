// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Map/MapData.hpp"
#include "Engine/Map/TileMap/TileMap.hpp"
#include "Engine/Render/Image/AtlasData.hpp"
#include "Engine/Utils/RawGeometry.hpp"
// | -------------------------------
#include <cstddef>
#include <vector>
// | -------------------------------

using doctest::Approx;

namespace
{
  constexpr int SIZE  = 10;   // map of SIZE x SIZE cells of 16x16
  constexpr int CELL  = 1;    // 16x16 tile
  constexpr int TALL  = 2;    // 16x40
  constexpr int WIDE  = 3;    // 40x16
  constexpr int SMALL = 4;    // 8x8

  /// Map with one tile in (col, row), or that tile in every cell with col < 0.
  ENG::TileMap MakeMap(int id, int col, int row, float scale = 1.0f)
  {
    ENG::AtlasData atlas;   // never uploaded: only the sizes matter here
    atlas.m_atlasLayer     = 0;
    atlas.m_atlasWidth     = atlas.m_atlasHeight     = 64;
    atlas.m_containerWidth = atlas.m_containerHeight = 64;
    atlas.m_tilesById[CELL]  = {0, 0, 16, 16, CELL};
    atlas.m_tilesById[TALL]  = {0, 0, 16, 40, TALL};
    atlas.m_tilesById[WIDE]  = {0, 0, 40, 16, WIDE};
    atlas.m_tilesById[SMALL] = {0, 0, 8, 8, SMALL};

    ENG::MapData map;
    map.m_tileSize = {16.0f, 16.0f};
    map.m_width = map.m_height = SIZE;

    ENG::TileLayerData layer;
    layer.m_name  = "Test";
    layer.m_width = layer.m_height = SIZE;
    layer.m_tiles.assign(static_cast<size_t>(SIZE * SIZE), col < 0 ? id : ENG::EMPTY_TILE);
    if (col >= 0)
      layer.m_tiles[static_cast<size_t>(row * SIZE + col)] = id;
    return ENG::TileMap::Build(map, layer, atlas, scale);
  }

  std::vector<ENG::TileDraw> Collect(const ENG::TileMap& map, const ENG::Rectangle& view)
  {
    std::vector<ENG::TileDraw> tiles;
    map.CollectVisible(view, tiles);
    return tiles;
  }
}

TEST_CASE("TileMap: a tile keeps its bottom-left corner on its cell's")
{
  const ENG::Rectangle all{0.0f, 0.0f, 640.0f, 640.0f};

  // Cell (2, 3): x 32..48, y 48..64.
  struct Case { int m_id; float m_x, m_y; };
  for (const Case& c : {Case{CELL, 32, 48}, Case{TALL, 32, 24}, Case{WIDE, 32, 48}, Case{SMALL, 32, 56}})
  {
    CAPTURE(c.m_id);
    const ENG::TileMap map = MakeMap(c.m_id, 2, 3);
    const auto tiles = Collect(map, all);
    REQUIRE(tiles.size() == 1);
    CHECK(tiles[0].m_pos.x == Approx(c.m_x));
    CHECK(tiles[0].m_pos.y == Approx(c.m_y));
    CHECK(tiles[0].m_pos.y + tiles[0].m_size.y == Approx(64));
    CHECK(tiles[0].m_sortY == Approx(64));   // ordered by its real base
  }

  // The scale counts too: the cell is y 144..192, the tile 40 * 3 tall.
  const ENG::TileMap scaled = MakeMap(TALL, 2, 3, 3.0f);
  const auto tiles = Collect(scaled, all);
  REQUIRE(tiles.size() == 1);
  CHECK(tiles[0].m_pos.y == Approx(72));
  CHECK(tiles[0].m_size.y == Approx(120));
}

TEST_CASE("TileMap: a big tile is visible while any part of it is, not only its cell")
{
  // Tall tile: drawn in y 24..64, cell y 48..64.
  const ENG::TileMap tall = MakeMap(TALL, 2, 3);
  CHECK(Collect(tall, {0.0f, 0.0f, 100.0f, 30.0f}).size() == 1);    // only its top
  CHECK(Collect(tall, {0.0f, 0.0f, 100.0f, 10.0f}).empty());
  CHECK(Collect(tall, {0.0f, 64.0f, 100.0f, 30.0f}).empty());       // nothing below its cell

  // Wide tile: drawn in x 32..72, cell x 32..48.
  const ENG::TileMap wide = MakeMap(WIDE, 2, 3);
  CHECK(Collect(wide, {60.0f, 0.0f, 100.0f, 100.0f}).size() == 1);  // only its right side
  CHECK(Collect(wide, {80.0f, 0.0f, 100.0f, 100.0f}).empty());
  CHECK(Collect(wide, {0.0f, 0.0f, 32.0f, 100.0f}).empty());        // nothing left of its cell
}

TEST_CASE("TileMap: with cell-sized tiles only the cells in the view are collected")
{
  const ENG::TileMap map = MakeMap(CELL, -1, -1);
  CHECK(Collect(map, {16.0f, 16.0f, 32.0f, 48.0f}).size() == 2 * 3);
  CHECK(Collect(map, {0.0f, 0.0f, 640.0f, 640.0f}).size() == SIZE * SIZE);
}
