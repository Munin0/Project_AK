// | -------------------------------
#include "TileMap.hpp"
// | -------------------------------
#include "Engine/Map/MapData.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Camera/Camera2D.hpp"
#include "Engine/Render/Image/AtlasData.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <glm/ext/vector_float2.hpp>
// | -------------------------------
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <unordered_map>
#include <unordered_set>
// | -------------------------------

namespace ENG
{
  TileMap TileMap::Build(const MapData& map, const TileLayerData& layer, const AtlasData& atlas,
                         float scale)
  {
    TileMap tm;
    tm.m_name        = layer.m_name;
    tm.m_width       = layer.m_width;
    tm.m_height      = layer.m_height;
    tm.m_offset      = layer.m_offset;
    tm.m_scale       = scale;
    tm.m_tileSize    = map.m_tileSize;
    tm.m_orientation = map.m_orientation;
    tm.m_atlasLayer  = atlas.m_atlasLayer;

    const size_t cellCount = static_cast<size_t>(layer.m_width) * static_cast<size_t>(layer.m_height);
    if (layer.m_tiles.size() != cellCount)
    {
      LOG_ERROR("TileMap: layer '" + layer.m_name + "' has " +
                std::to_string(layer.m_tiles.size()) + " tiles, expected " + std::to_string(cellCount));
      tm.m_width = tm.m_height = 0;
      return tm;
    }

    tm.m_cells.assign(cellCount, -1);
    std::unordered_map<int32_t, int16_t> resolved;  // atlas tile id -> palette index
    std::unordered_set<int32_t>          missing;   // ids already reported

    for (size_t i = 0; i < cellCount; i++)
    {
      const int32_t id = layer.m_tiles[i];
      if (id == EMPTY_TILE)
        continue;

      if (auto it = resolved.find(id); it != resolved.end())
      {
        tm.m_cells[i] = it->second;
        continue;
      }

      if (!atlas.m_tilesById.contains(id))
      {
        if (missing.insert(id).second)
          LOG_ERROR("TileMap: atlas '" + atlas.m_name + "' has no tile with id " +
                    std::to_string(id) + " (layer '" + layer.m_name + "')");
        continue;
      }

      if (tm.m_palette.size() >= static_cast<size_t>(std::numeric_limits<int16_t>::max()))
      {
        LOG_ERROR("TileMap: layer '" + layer.m_name + "' uses too many distinct tiles");
        break;
      }

      const UVRect uv = GetTileUV(atlas, id);
      const auto index = static_cast<int16_t>(tm.m_palette.size());
      tm.m_palette.push_back({uv, (uv.m_pixelSize.y - map.m_tileSize.y) * scale});
      tm.m_overhang = glm::max(tm.m_overhang, (uv.m_pixelSize - map.m_tileSize) * scale);
      resolved[id]  = index;
      tm.m_cells[i] = index;
    }

    return tm;
  }

  Rectangle TileMap::GetView(const Batch& b)
  {
    // Visible area in world space: { x, y } = top-left corner, { w, h } = size.
    if (const Camera2D* cam = b.GetCamera2D())
      return cam->GetRectCamera();
    return Render::Get().GetCanvasView();   // no camera: canvas units
  }

  void TileMap::Render(Batch& b) const
  {
    if (m_cells.empty() || m_atlasLayer < 0)
      return;
    ForEachVisible(GetView(b), [&b](const TileDraw& tile) { DrawTile(b, tile); });
  }

  void TileMap::CollectVisible(const Rectangle& view, std::vector<TileDraw>& out) const
  {
    if (m_cells.empty() || m_atlasLayer < 0)
      return;
    ForEachVisible(view, [&out](const TileDraw& tile) { out.push_back(tile); });
  }

  void TileMap::DrawTile(Batch& b, const TileDraw& tile)
  {
    if (tile.m_isometric)
      b.DrawAtlasIsometric(tile.m_atlasLayer, tile.m_entry->m_uv, tile.m_pos, tile.m_size, tile.m_entry->m_offsetY);
    else
      b.DrawAtlasSprite(tile.m_pos, tile.m_size, tile.m_atlasLayer, tile.m_entry->m_uv.m_uvMin, tile.m_entry->m_uv.m_uvMax);
  }

  template <typename F>
  void TileMap::ForEachVisible(const Rectangle& view, F&& fn) const
  {
    const glm::vec2 cell   = m_tileSize * m_scale;
    const glm::vec2 origin = glm::vec2{m_position.x, m_position.y} + m_offset * m_scale;
    if (cell.x <= 0.0f || cell.y <= 0.0f)
      return;
    const bool iso = m_orientation == TileOrientation::Isometric;

    int colStart, colEnd, rowStart, rowEnd;
    if (!iso)
    {
      // Tiles bigger than a cell stick out to the right and upwards: also the cells
      // left of the view and below it can have a visible part.
      const int extraCols = static_cast<int>(std::ceil(m_overhang.x / cell.x));
      const int extraRows = static_cast<int>(std::ceil(m_overhang.y / cell.y));
      colStart = std::max(static_cast<int>(std::floor((view.x - origin.x) / cell.x)) - extraCols, 0);
      colEnd   = std::min(static_cast<int>(std::ceil((view.x + view.w - origin.x) / cell.x)), m_width);
      rowStart = std::max(static_cast<int>(std::floor((view.y - origin.y) / cell.y)), 0);
      rowEnd   = std::min(static_cast<int>(std::ceil((view.y + view.h - origin.y) / cell.y)) + extraRows, m_height);
    }
    else
    {
      const glm::vec2 halfCell = cell * 0.5f;
      // Inverse of GridToScreen(): sx = (col - row) * halfW, sy = (col + row) * halfH
      auto screenToGrid = [&](glm::vec2 p) -> glm::vec2
      {
        const glm::vec2 local = p - origin;
        return {(local.x / halfCell.x + local.y / halfCell.y) * 0.5f,
                (local.y / halfCell.y - local.x / halfCell.x) * 0.5f};
      };

      const float right  = view.x + view.w;
      const float bottom = view.y + view.h;
      const glm::vec2 corners[4] = {
        screenToGrid({view.x, view.y}), screenToGrid({right, view.y}),
        screenToGrid({view.x, bottom}), screenToGrid({right, bottom}),
      };

      float minCol = corners[0].x, maxCol = corners[0].x;
      float minRow = corners[0].y, maxRow = corners[0].y;
      for (int i = 1; i < 4; i++)
      {
        minCol = std::min(minCol, corners[i].x);
        maxCol = std::max(maxCol, corners[i].x);
        minRow = std::min(minRow, corners[i].y);
        maxRow = std::max(maxRow, corners[i].y);
      }

      // Margin for tiles taller than a cell, which stick out of their diamond.
      const int margin = 2;
      colStart = std::max(static_cast<int>(std::floor(minCol)) - margin, 0);
      colEnd   = std::min(static_cast<int>(std::ceil(maxCol)) + margin, m_width);
      rowStart = std::max(static_cast<int>(std::floor(minRow)) - margin, 0);
      rowEnd   = std::min(static_cast<int>(std::ceil(maxRow)) + margin, m_height);
    }

    // Row-major, top-to-bottom / left-to-right: painter's algorithm.
    for (int row = rowStart; row < rowEnd; row++)
    {
      for (int col = colStart; col < colEnd; col++)
      {
        const int index = m_cells[static_cast<size_t>(row) * m_width + col];
        if (index < 0)
          continue;

        const TilePaletteEntry& entry = m_palette[index];
        const glm::vec2 pos = origin + GridToScreen(col, row);
        // Feet of the tile: bottom of its cell (orthogonal) or of its diamond (isometric).
        // Orthogonal: the bottom of the tile on the bottom of the cell (DrawAtlasIsometric
        // applies the offset itself).
        const glm::vec2 drawPos = iso ? pos : glm::vec2{pos.x, pos.y - entry.m_offsetY};
        fn(TileDraw{pos.y + cell.y, drawPos, entry.m_uv.m_pixelSize * m_scale, &entry, m_atlasLayer, iso});
      }
    }
  }

  glm::vec2 TileMap::GridToScreen(int col, int row) const
  {
    const glm::vec2 cell = m_tileSize * m_scale;
    if (m_orientation == TileOrientation::Isometric)
      return {(col - row) * cell.x * 0.5f, (col + row) * cell.y * 0.5f};
    return {col * cell.x, row * cell.y};
  }
}
