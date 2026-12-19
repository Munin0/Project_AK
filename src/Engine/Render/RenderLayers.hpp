// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Map/SceneMap.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Render/Batching/Batch.hpp"
// | -------------------------------
#include <cstdint>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Draws the tile maps of @p map and the objects of @p pool whose layer is in
   *        [minLayer, maxLayer), layer by layer.
   *
   * The same as calling SceneMap::Render() and RenderObjects() for each layer in turn,
   * except on the layers where ObjectPool::GetLayerSort() is LayerSort::Y: there the
   * visible tiles of that layer and its World objects are merged by their feet (the
   * bottom of the cell, Object::GetSortY()), lowest first, so the player can walk in
   * front of and behind the same tree or wall. A tile and an object with the same Y:
   * the object is drawn in front. Screen objects of the layer go after them.
   * On the other layers the tiles go first, then the objects (in queue order).
   *
   * Uses the batcher's active camera for World (restored at the end) and none for
   * Screen objects, like RenderObjects(); layers hidden in the debug UI are skipped.
   *
   * @code
   * m_pool.SetLayerSort(LAYER_WORLD, ENG::LayerSort::Y);              // once, in Init
   * ENG::RenderLayers(m_pool, m_map, b, LAYER_GROUND, LAYER_UI_BG);   // world
   * ENG::RenderObjects(m_pool, b, LAYER_UI_BG, LAYER_MAX);            // UI
   * @endcode
   *
   * @param[in,out] pool     Objects to draw.
   * @param[in]     map      Tile maps to draw.
   * @param[in,out] b        Batch that collects the draw data of this frame.
   * @param[in]     minLayer First layer to draw (included).
   * @param[in]     maxLayer Layer where the range ends (excluded).
   */
  void RenderLayers(ObjectPool& pool, const SceneMap& map, Batch& b, uint8_t minLayer, uint8_t maxLayer);
}
