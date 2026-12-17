// | -------------------------------
#pragma once
// | -------------------------------
#include <cstdint>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Easing curves for tweens (see TimerManager::Tween).
   *
   * In: slow start. Out: slow end. InOut: slow at both ends. Back overshoots
   * a little, Elastic springs and Bounce bounces at the end.
   */
  enum class Ease : uint8_t
  {
    Linear,
    InQuad,
    OutQuad,
    InOutQuad,
    InCubic,
    OutCubic,
    InOutCubic,
    InSine,
    OutSine,
    InOutSine,
    InBack,
    OutBack,
    OutElastic,
    OutBounce,
    SmoothStep,
    Count   ///< Number of curves, not a curve.
  };

  /**
   * @brief Applies an easing curve.
   *
   * @param[in] ease Curve.
   * @param[in] t    Progress, clamped to [0, 1].
   * @return Eased progress: 0 for t = 0 and 1 for t = 1 (Back / Elastic go
   *         slightly outside [0, 1] in between).
   */
  float ApplyEase(Ease ease, float t);

  /**
   * @brief Returns the name of a curve, e.g. "OutQuad" (debug UI, logs).
   *
   * @param[in] ease Curve.
   * @return Its name, or "?" for Ease::Count / an invalid value.
   */
  const char* EaseName(Ease ease);
}
