// | ------------------------------------ |
#pragma once
// | ------------------------------------ |
#include "Engine/Render/RenderSpace.hpp"
#include "Engine/Render/Shaders/Shader.hpp"
// | ------------------------------------ |
#include <cstdint>
// | ------------------------------------ |

namespace ENG
{
  /**
   * @brief How the objects of one draw layer are ordered (ObjectPool::SetLayerSort()).
   *
   * - Default: by render space, then shader, then ObjectID (fewest flushes).
   * - Y:       World objects by Object::GetSortY() (their feet), lowest first, so what
   *            is lower on screen is drawn in front (top-down, RPG, isometric). The
   *            shader no longer groups them. Tiles of a SceneMap on that layer are
   *            interleaved by the same rule (ENG::RenderLayers()).
   */
  enum class LayerSort : uint8_t
  {
    Default,
    Y
  };

  /**
   * @brief Entry of a render list: what to draw, on which layer and with
   *        which shader.
   *
   * RenderEntry is a lightweight record that identifies an object to be
   * drawn together with the data needed to order it (its layer) and to
   * choose how it is drawn (its shader). It does not hold any drawing data
   * itself.
   */
  struct RenderEntry
  {
    /// @brief Identifier of the object to draw.
    uint32_t m_id;

    /// @brief Layer the object is drawn on.
    uint8_t m_layer;

    /// @brief World (moves with the camera) or Screen (fixed on screen).
    RenderSpace m_space;

    /// @brief Shader used to draw the object. Not owned by the entry.
    Shader* m_shader;

    /// @brief Object::GetSortY() when the queue was last sorted (LayerSort::Y layers only).
    float m_sortY = 0.0f;
  };
}
