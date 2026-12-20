// | -------------------------------
#include "SceneTransition.hpp"
// | -------------------------------
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Utils/Easing.hpp"
#include "Engine/Utils/RawGeometry.hpp"
// | -------------------------------
#include <algorithm>
#include <string>
// | -------------------------------

namespace ENG
{
  SceneTransition::SceneTransition(float outTime, float inTime)
    : m_outTime{outTime}, m_inTime{inTime}
  {}

  void SceneTransition::OnBegin(const std::string& from, const std::string& to)
  {
    (void)from;
    (void)to;
  }

  float SceneTransition::Coverage(TransitionPhase phase, float t)
  {
    t = std::clamp(t, 0.0f, 1.0f);
    return phase == TransitionPhase::Out ? t : 1.0f - t;
  }

  FadeTransition::FadeTransition(const Color& color, float outTime, float inTime, Ease ease)
    : SceneTransition(outTime, inTime), m_color{color}, m_ease{ease}
  {}

  void FadeTransition::Draw(Batch& b, const Rectangle& view, TransitionPhase phase, float t)
  {
    const float alpha = m_color.m_a * std::clamp(ApplyEase(m_ease, Coverage(phase, t)), 0.0f, 1.0f);
    if (alpha <= 0.0f)
      return;
    b.DrawQuad({view.x, view.y}, {view.w, view.h}, {m_color.m_r, m_color.m_g, m_color.m_b, alpha});
  }
}
