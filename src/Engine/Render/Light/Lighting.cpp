// | -------------------------------
#include "Lighting.hpp"
// | -------------------------------
#include "Engine/Debug/DebugView.hpp"
#include "Engine/Render/Light/LightRenderer.hpp"
#include "Engine/Render/Render.hpp"
// | -------------------------------

namespace ENG
{
  Color Lighting::GetLightAt(const Vector2& point) const
  {
    Color sum = m_ambient;
    for (const Light& light : m_lights)
    {
      const float strength = light.GetStrength(point) * light.m_intensity;
      sum.m_r += light.m_color.m_r * strength;
      sum.m_g += light.m_color.m_g * strength;
      sum.m_b += light.m_color.m_b * strength;
    }
    sum.m_a = 1.0f;
    return sum;
  }

  bool Lighting::IsNeeded(void) const
  {
    return !m_lights.empty() || m_ambient.m_r != 1.0f || m_ambient.m_g != 1.0f || m_ambient.m_b != 1.0f;
  }

  void Lighting::Render(Batch& b) const
  {
    DebugView::NoteLighting(this, b.GetCamera2D());
    if (IsNeeded() && !DebugView::IsLightingOff())
      ENG::Render::Get().GetLightRenderer().Draw(b, *this);
  }
}
