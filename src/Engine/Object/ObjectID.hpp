// | -------------------------------
#pragma once
// | -------------------------------
#include <cstdint>
// | -------------------------------

namespace ENG
{
  /// @brief Unique identifier of an object inside an ObjectPool.
  using ObjectID = uint32_t;

  /// @brief ID that does not belong to any object. Valid IDs start at 1.
  constexpr ObjectID NULL_ID = 0;
}
