// | -------------------------------
#include "SceneMap.hpp"
// | -------------------------------
#include "Engine/Debug/DebugView.hpp"
#include "Engine/Map/CollisionGrid.hpp"
#include "Engine/Map/MapData.hpp"
#include "Engine/Map/MapLayerRules.hpp"
#include "Engine/Map/TileMap/TileMap.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Image/AtlasData.hpp"
#include "Engine/Services/AssetsManager.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
// | -------------------------------

namespace ENG
{
  bool SceneMap::Load(const MapData& map, const std::vector<std::string>& atlasKeys,
                      const MapLayerRules& rules, float scale)
  {
    Clear();
    if (atlasKeys.empty())
    {
      LOG_ERROR("SceneMap::Load: no atlas keys given");
      return false;
    }

    m_collision = CollisionGrid(map, scale);

    for (const TileLayerData& layer : map.m_layers)
    {
      const MapLayerRule rule = ResolveLayerRule(layer, rules);

      if (rule.m_collision)
        m_collision.AddLayer(layer);

      if (!rule.m_render)
        continue;

      const size_t keyIndex = std::min(static_cast<size_t>(layer.m_tileset), atlasKeys.size() - 1);
      const AtlasData* atlas = Services::Assets().GetAtlas(atlasKeys[keyIndex]);
      if (!atlas)
      {
        LOG_ERROR("SceneMap::Load: atlas '" + atlasKeys[keyIndex] + "' is not loaded (layer '" +
                  layer.m_name + "')");
        continue;
      }

      TileMap tileMap = TileMap::Build(map, layer, *atlas, scale);
      tileMap.SetLayer(rule.m_drawLayer);
      Add(std::move(tileMap));
    }
    return true;
  }

  void SceneMap::Clear(void)
  {
    m_tileMaps.clear();
    m_collision = CollisionGrid{};
  }

  void SceneMap::Add(TileMap map)
  {
    m_tileMaps.push_back(std::move(map));
    std::stable_sort(m_tileMaps.begin(), m_tileMaps.end(), [](const TileMap& a, const TileMap& b)
    {
      return a.GetLayer() < b.GetLayer();
    });
  }

  const TileMap* SceneMap::Get(uint8_t layer) const
  {
    for (const auto& map : m_tileMaps)
    {
      if (map.GetLayer() == layer)
        return &map;
    }
    return nullptr;
  }

  void SceneMap::Render(Batch& b, uint8_t minLayer, uint8_t maxLayer) const
  {
    b.SetMaterial(nullptr);
    DebugView::NoteMap(this, b.GetCamera2D());   // debug overlays (collision grid); nothing in Release

    for (const auto& map : m_tileMaps)
    {
      if (map.GetLayer() >= minLayer && map.GetLayer() < maxLayer && !DebugView::IsLayerHidden(map.GetLayer()))
        map.Render(b);
    }
  }

  bool SceneMap::IsEmpty(void) const
  {
    return m_tileMaps.empty() && m_collision.GetWidth() == 0 && m_collision.GetHeight() == 0;
  }

  Rectangle SceneMap::GetBounds(void) const
  {
    const float w = static_cast<float>(m_collision.GetWidth());
    const float h = static_cast<float>(m_collision.GetHeight());
    if (w <= 0.0f || h <= 0.0f)
      return {0.0f, 0.0f, 0.0f, 0.0f};

    // The four corners of the grid: a rectangle (orthogonal) or a diamond (isometric).
    const Vector2 corners[] = {m_collision.GridToWorld(0.0f, 0.0f), m_collision.GridToWorld(w, 0.0f),
                               m_collision.GridToWorld(0.0f, h), m_collision.GridToWorld(w, h)};
    Vector2 min = corners[0];
    Vector2 max = corners[0];
    for (const Vector2& c : corners)
    {
      min.x = std::min(min.x, c.x);
      min.y = std::min(min.y, c.y);
      max.x = std::max(max.x, c.x);
      max.y = std::max(max.y, c.y);
    }
    return {min.x, min.y, max.x - min.x, max.y - min.y};
  }
}
