// | -------------------------------
#include "SpriteTransform.hpp"
// | -------------------------------
#include <glm/ext/vector_float2.hpp>
#include <glm/trigonometric.hpp>
// | -------------------------------
#include <cmath>
#include <utility>
// | -------------------------------

namespace ENG
{
  SpriteCorners ComputeSpriteCorners(const glm::vec2& pos, const glm::vec2& size, const SpriteTransform& xf)
  {
    SpriteCorners corners = {pos, {pos.x + size.x, pos.y}, pos + size, {pos.x, pos.y + size.y}};
    if (xf.m_angle == 0.0f)
      return corners;

    const float     rad   = glm::radians(xf.m_angle);
    const float     c     = std::cos(rad);
    const float     s     = std::sin(rad);
    const glm::vec2 pivot = pos + xf.m_pivot * size;
    for (glm::vec2& p : corners)
    {
      // Y goes down, so this standard rotation turns clockwise on screen.
      const glm::vec2 local = p - pivot;
      p = pivot + glm::vec2{c * local.x - s * local.y, s * local.x + c * local.y};
    }
    return corners;
  }

  void ApplySpriteFlip(glm::vec2& uvMin, glm::vec2& uvMax, const SpriteTransform& xf)
  {
    if (xf.m_flipX)
      std::swap(uvMin.x, uvMax.x);
    if (xf.m_flipY)
      std::swap(uvMin.y, uvMax.y);
  }
}
