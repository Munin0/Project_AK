// | -------------------------------
#include "Curtain.hpp"
// | -------------------------------
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Utils/Easing.hpp"
// | -------------------------------

namespace APP
{
  CurtainTransition::CurtainTransition(const ENG::Color& color, float outTime, float inTime)
    : SceneTransition(outTime, inTime), m_color{color}
  {}

  void CurtainTransition::Draw(ENG::Batch& b, const ENG::Rectangle& view, ENG::TransitionPhase phase,
                               float t)
  {
    // Eased coverage: the bars start and stop softly in both phases.
    const float covered = ENG::ApplyEase(ENG::Ease::InOutCubic, Coverage(phase, t));
    const float h       = view.h * 0.5f * covered;
    if (h <= 0.0f)
      return;
    b.DrawQuad({view.x, view.y}, {view.w, h}, m_color);
    b.DrawQuad({view.x, view.y + view.h - h}, {view.w, h}, m_color);
  }
}
