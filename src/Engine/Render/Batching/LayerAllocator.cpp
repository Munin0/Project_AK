// | ------------------------------------ |
#include "LayerAllocator.hpp"
// | ------------------------------------ |
#include <algorithm>
#include <cstddef>
// | ------------------------------------ |

namespace ENG
{
  void LayerAllocator::Reset(int maxLayers)
  {
    m_used.assign(static_cast<size_t>(std::max(0, maxLayers)), false);
    m_usedCount = 0;
  }

  int LayerAllocator::Allocate(void)
  {
    for (size_t i = 0; i < m_used.size(); ++i)
    {
      if (!m_used[i])
      {
        m_used[i] = true;
        ++m_usedCount;
        return static_cast<int>(i);
      }
    }
    return -1;
  }

  bool LayerAllocator::Free(int layer)
  {
    if (!IsUsed(layer))
      return false;
    m_used[static_cast<size_t>(layer)] = false;
    --m_usedCount;
    return true;
  }

  bool LayerAllocator::IsUsed(int layer) const
  {
    return layer >= 0 && layer < GetMaxLayers() && m_used[static_cast<size_t>(layer)];
  }

  int LayerAllocator::GetLayerEnd(void) const
  {
    for (int i = GetMaxLayers(); i > 0; --i)
    {
      if (m_used[static_cast<size_t>(i - 1)])
        return i;
    }
    return 0;
  }
}
