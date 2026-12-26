// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Map/MapData.hpp"
#include "Engine/Utils/Path.hpp"
#include "Importers/Tiled/TiledLoader.hpp"
// | -------------------------------
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <vector>
// | -------------------------------

namespace fs = std::filesystem;

namespace
{
  /// @brief Writes @p json as a map of a temporary assets folder and loads it.
  std::optional<ENG::MapData> LoadMap(const std::string& json)
  {
    const fs::path old = ENG::Path::Get().AssetsPath;
    const fs::path dir = fs::temp_directory_path() / "ak_tests" / "tiled";
    fs::create_directories(dir);
    std::ofstream(dir / "map.json", std::ios::binary) << json;
    ENG::Path::Get().AssetsPath = dir;
    auto map = IMP::TiledLoader::Load("map.json");
    ENG::Path::Get().AssetsPath = old;
    return map;
  }

  std::string WithLayers(const std::string& layers)
  {
    return R"({"orientation": "orthogonal", "width": 2, "height": 2, "tilewidth": 16, "tileheight": 8,
      "tilesets": [{"firstgid": 101, "source": "b.tsx"}, {"firstgid": 1, "name": "a"}],
      "layers": [)" + layers + "]}";
  }
}

TEST_CASE("TiledLoader: size, class, properties and tile ids of a layer")
{
  const auto map = LoadMap(WithLayers(R"({"type": "tilelayer", "name": "Ground", "class": "Solid",
    "width": 2, "height": 2, "data": [1, 0, 3, 100],
    "properties": [{"name": "collision", "value": true}, {"name": "drawLayer", "value": 20}]})"));
  REQUIRE(map);
  CHECK(map->m_width == 2);
  CHECK(map->m_tileSize.x == 16.0f);
  REQUIRE(map->m_layers.size() == 1);
  const auto& layer = map->m_layers[0];
  CHECK(layer.m_name == "Ground");
  CHECK(layer.m_class == "Solid");
  CHECK(layer.m_tiles == std::vector<int32_t>{0, ENG::EMPTY_TILE, 2, 99});   // gid - firstgid
  CHECK(map->m_tilesets[static_cast<size_t>(layer.m_tileset)].m_name == "a");
  CHECK(ENG::GetProperty(layer.m_properties, "collision") == "true");
  CHECK(ENG::GetProperty(layer.m_properties, "drawLayer") == "20");
}

TEST_CASE("TiledLoader: tilesets out of order, mixed tilesets and flipped tiles")
{
  // 101 is the first tile of "b"; 1 belongs to "a", so it is left out of this layer.
  // 2147483750 = 102 with the horizontal flip bit.
  const auto map = LoadMap(WithLayers(R"({"type": "tilelayer", "name": "L",
    "width": 2, "height": 2, "data": [101, 1, 2147483750, 0]})"));
  REQUIRE(map);
  REQUIRE(map->m_layers.size() == 1);
  const auto& layer = map->m_layers[0];
  CHECK(map->m_tilesets[static_cast<size_t>(layer.m_tileset)].m_name == "b.tsx");
  CHECK(layer.m_tiles == std::vector<int32_t>{0, ENG::EMPTY_TILE, 1, ENG::EMPTY_TILE});
}

TEST_CASE("TiledLoader: a group gives its offset and visibility to its layers")
{
  const auto map = LoadMap(WithLayers(R"({"type": "group", "visible": false, "offsetx": 10, "offsety": 5,
    "layers": [{"type": "tilelayer", "name": "In", "width": 2, "height": 2, "offsetx": 1,
                "data": [0, 0, 0, 0]}]})"));
  REQUIRE(map);
  REQUIRE(map->m_layers.size() == 1);
  CHECK_FALSE(map->m_layers[0].m_visible);
  CHECK(map->m_layers[0].m_offset.x == 11.0f);
  CHECK(map->m_layers[0].m_offset.y == 5.0f);
}

TEST_CASE("TiledLoader: objects, with class (new) or type (old)")
{
  const auto map = LoadMap(WithLayers(R"({"type": "objectgroup", "name": "Things", "objects": [
    {"name": "p", "class": "PlayerSpawn", "x": 24, "y": 4, "width": 0, "height": 0},
    {"name": "c", "type": "Coin", "x": 0, "y": 8, "width": 16, "height": 8}]})"));
  REQUIRE(map);
  REQUIRE(map->m_objects.size() == 2);
  CHECK(map->m_objects[0].m_type == "PlayerSpawn");
  CHECK(map->m_objects[0].m_layer == "Things");
  CHECK(map->m_objects[0].m_gridPos.x == 1.5f);
  CHECK(map->m_objects[0].m_gridPos.y == 0.5f);
  CHECK(map->m_objects[1].m_type == "Coin");
  CHECK(map->m_objects[1].m_rect.w == 16.0f);
}

TEST_CASE("TiledLoader: a layer it cannot read is left out, the others are kept")
{
  const auto map = LoadMap(WithLayers(R"(
    {"type": "tilelayer", "name": "Base64", "encoding": "base64", "data": "AAAA"},
    {"type": "tilelayer", "name": "Infinite", "chunks": []},
    {"type": "tilelayer", "name": "Good", "width": 2, "height": 2, "data": [0, 0, 0, 0]})"));
  REQUIRE(map);
  REQUIRE(map->m_layers.size() == 1);
  CHECK(map->m_layers[0].m_name == "Good");
}

TEST_CASE("TiledLoader: a broken file gives no map")
{
  CHECK_FALSE(LoadMap("{ not json"));
  CHECK_FALSE(LoadMap(R"({"width": 2})"));                                      // no layers
  CHECK_FALSE(LoadMap(R"({"width": "two", "layers": []})"));                    // wrong type
  CHECK_FALSE(LoadMap(WithLayers(R"({"type": "tilelayer", "data": ["x"]})")));  // bad tile
  CHECK_FALSE(IMP::TiledLoader::Load("ak_tests_does_not_exist.json"));
}
