// | ------------------------------------ |
#pragma once
// | ------------------------------------ |
#include <vector>
// | ------------------------------------ |

namespace ENG
{
  /**
   * @brief Hands out the layer indices of a fixed-size array and takes them back.
   *
   * It only does the bookkeeping (no GPU calls), so TextureArray uses it for
   * its layers and the tests can check it without a GL context. Allocate()
   * always returns the lowest free index, so a freed layer is reused before
   * a new one is opened.
   *
   * Usage:
   * @code
   * ENG::LayerAllocator layers;
   * layers.Reset(16);
   * int a = layers.Allocate();   // 0
   * int b = layers.Allocate();   // 1
   * layers.Free(a);
   * int c = layers.Allocate();   // 0 again
   * @endcode
   */
  class LayerAllocator
  {
    public:
      /// @brief Creates an allocator with no layers (Allocate() fails until Reset()).
      LayerAllocator() = default;

      /**
       * @brief Sets the number of layers and marks them all free.
       *
       * @param[in] maxLayers Number of layers; a negative value counts as 0.
       */
      void Reset(int maxLayers);

      /**
       * @brief Takes the lowest free layer.
       *
       * @return The index of the layer, or -1 if every layer is in use.
       */
      int Allocate(void);

      /**
       * @brief Gives a layer back, so Allocate() can hand it out again.
       *
       * @param[in] layer Index of the layer.
       * @return false if the index is out of range or the layer was not in use
       *         (nothing changes).
       */
      bool Free(int layer);

      /**
       * @brief Tells whether a layer is in use.
       *
       * @param[in] layer Index of the layer.
       * @return true if it was allocated and not freed; false otherwise or out of range.
       */
      bool IsUsed(int layer) const;

      /// @brief Number of layers in use.
      int GetUsedCount(void) const { return m_usedCount; }

      /// @brief Total number of layers.
      int GetMaxLayers(void) const { return static_cast<int>(m_used.size()); }

      /// @brief One past the highest layer in use (0 if none): the range a tool must walk.
      int GetLayerEnd(void) const;

    private:
      std::vector<bool> m_used;       ///< One flag per layer.
      int               m_usedCount = 0; ///< Number of true flags in m_used.
  };
}
