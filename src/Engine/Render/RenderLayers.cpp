// | -------------------------------
#include "RenderLayers.hpp"
// | -------------------------------
#include "Engine/Debug/DebugView.hpp"
#include "Engine/Map/TileMap/TileMap.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Render/Batching/RenderEntry.hpp"
#include "Engine/Render/Camera/Camera2D.hpp"
#include "Engine/Render/RenderSpace.hpp"
#include "Engine/Utils/RawGeometry.hpp"
// | -------------------------------
#include <algorithm>
#include <cstddef>
#include <vector>
// | -------------------------------

namespace
{
  /// Draws one entry of the render queue (camera by space, its shader).
  void DrawEntry(ENG::ObjectPool& pool, ENG::Batch& b, const ENG::RenderEntry& entry, ENG::Camera2D* worldCamera)
  {
    ENG::Object* obj = pool.Get(entry.m_id);   // nullptr if removed
    if (!obj || !obj->IsVisible())
      return;
    b.SetCamera2D(entry.m_space == ENG::RenderSpace::World ? worldCamera : nullptr);
    b.SetMaterial(entry.m_shader);
    obj->Draw(b);
  }
}

namespace ENG
{
  void RenderLayers(ObjectPool& pool, const SceneMap& map, Batch& b, uint8_t minLayer, uint8_t maxLayer)
  {
    Camera2D* worldCamera = b.GetCamera2D();
    b.SetMaterial(nullptr);
    DebugView::NoteMap(&map, worldCamera);   // debug overlays; nothing in Release

    const std::vector<RenderEntry>& queue = pool.Sort();
    const std::vector<TileMap>&     maps  = map.GetTileMaps();   // sorted by layer
    const Rectangle view = TileMap::GetView(b);

    // Scratch of the visible tiles of a Y-sorted layer, kept between frames.
    static std::vector<TileDraw> tiles;

    std::size_t qi = 0;
    std::size_t mi = 0;
    while (qi < queue.size() && queue[qi].m_layer < minLayer) ++qi;
    while (mi < maps.size() && maps[mi].GetLayer() < minLayer) ++mi;

    for (;;)
    {
      // | Next layer that has tiles or objects.
      int layer = 256;
      if (qi < queue.size()) layer = queue[qi].m_layer;
      if (mi < maps.size())  layer = std::min<int>(layer, maps[mi].GetLayer());
      if (layer >= maxLayer)
        break;

      std::size_t qEnd = qi;
      while (qEnd < queue.size() && queue[qEnd].m_layer == layer) ++qEnd;
      std::size_t mEnd = mi;
      while (mEnd < maps.size() && maps[mEnd].GetLayer() == layer) ++mEnd;

      const uint8_t l8 = static_cast<uint8_t>(layer);
      if (!DebugView::IsLayerHidden(l8))
      {
        if (pool.GetLayerSort(l8) == LayerSort::Y)
        {
          // | Merge tiles and World objects by their feet.
          tiles.clear();
          for (std::size_t m = mi; m < mEnd; ++m)
            maps[m].CollectVisible(view, tiles);
          std::stable_sort(tiles.begin(), tiles.end(),
                           [](const TileDraw& a, const TileDraw& c) { return a.m_sortY < c.m_sortY; });

          std::size_t t = 0;
          std::size_t k = qi;
          auto worldLeft = [&] { return k < qEnd && queue[k].m_space == RenderSpace::World; };
          while (t < tiles.size() || worldLeft())
          {
            if (t < tiles.size() && (!worldLeft() || tiles[t].m_sortY <= queue[k].m_sortY))
            {
              b.SetCamera2D(worldCamera);
              b.SetMaterial(nullptr);
              TileMap::DrawTile(b, tiles[t++]);
            }
            else
              DrawEntry(pool, b, queue[k++], worldCamera);
          }
          for (; k < qEnd; ++k)   // Screen objects of the layer
            DrawEntry(pool, b, queue[k], worldCamera);
        }
        else
        {
          // | Tiles first, then the objects.
          b.SetCamera2D(worldCamera);
          b.SetMaterial(nullptr);
          for (std::size_t m = mi; m < mEnd; ++m)
            maps[m].Render(b);
          for (std::size_t k = qi; k < qEnd; ++k)
            DrawEntry(pool, b, queue[k], worldCamera);
        }
      }
      qi = qEnd;
      mi = mEnd;
    }

    b.SetCamera2D(worldCamera);   // what comes next is in the world again
    b.SetMaterial(nullptr);
  }
}
