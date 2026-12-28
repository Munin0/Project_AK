// | -------------------------------
#include "Light.hpp"
// | -------------------------------
#include <algorithm>
#include <cmath>
// | -------------------------------

namespace
{
  constexpr float DEGREES = 57.29577951308232f;   // of a radian

  float Smooth(float from, float to, float value)
  {
    const float t = std::clamp((value - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
  }
}

namespace ENG
{
  float Light::GetStrength(const Vector2& point) const
  {
    if (m_radius <= 0.0f)
      return 0.0f;
    const Vector2 to       = point - m_position;
    const float   distance = to.Length() / m_radius;
    if (distance >= 1.0f)
      return 0.0f;
    float strength = std::pow(1.0f - distance * distance, m_falloff);
    if (m_cone < 360.0f && distance > 0.0f)
    {
      const float half = m_cone * 0.5f;
      const float away = std::abs(std::remainder(std::atan2(to.y, to.x) * DEGREES - m_angle, 360.0f));
      const float edge = std::max(half * std::clamp(m_softness, 0.0f, 1.0f), 0.01f);
      strength *= 1.0f - Smooth(half - edge, half, away);
    }
    return strength;
  }

  bool Light::Touches(const Rectangle& rect) const
  {
    // The nearest point of the rectangle. The cone counts as the whole circle.
    const Vector2 nearest{std::clamp(m_position.x, rect.x, rect.x + rect.w), std::clamp(m_position.y, rect.y, rect.y + rect.h)};
    return (nearest - m_position).Length() < m_radius;
  }
}
