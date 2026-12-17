// | -------------------------------
#include "Easing.hpp"
// | -------------------------------
#include <algorithm>
#include <cmath>
#include <numbers>
// | -------------------------------

namespace ENG
{
  namespace // Private Methods for the Easing archive.
  {
    float OutBounce(float t)
    {
      constexpr float n = 7.5625f;
      constexpr float d = 2.75f;
      if (t < 1.0f / d)
        return n * t * t;
      if (t < 2.0f / d)
      {
        t -= 1.5f / d;
        return n * t * t + 0.75f;
      }
      if (t < 2.5f / d)
      {
        t -= 2.25f / d;
        return n * t * t + 0.9375f;
      }
      t -= 2.625f / d;
      return n * t * t + 0.984375f;
    }
  }

  float ApplyEase(Ease ease, float t)
  {
    constexpr float pi = std::numbers::pi_v<float>;
    constexpr float c1 = 1.70158f;   // Back overshoot
    constexpr float c3 = c1 + 1.0f;

    t = std::clamp(t, 0.0f, 1.0f);
    switch (ease)
    {
      case Ease::Linear:     return t;
      case Ease::InQuad:     return t * t;
      case Ease::OutQuad:    return 1.0f - (1.0f - t) * (1.0f - t);
      case Ease::InOutQuad:  return t < 0.5f ? 2.0f * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 2.0f) * 0.5f;
      case Ease::InCubic:    return t * t * t;
      case Ease::OutCubic:   return 1.0f - std::pow(1.0f - t, 3.0f);
      case Ease::InOutCubic: return t < 0.5f ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f;
      case Ease::InSine:     return 1.0f - std::cos(t * pi * 0.5f);
      case Ease::OutSine:    return std::sin(t * pi * 0.5f);
      case Ease::InOutSine:  return -(std::cos(pi * t) - 1.0f) * 0.5f;
      case Ease::InBack:     return c3 * t * t * t - c1 * t * t;
      case Ease::OutBack:    return 1.0f + c3 * std::pow(t - 1.0f, 3.0f) + c1 * std::pow(t - 1.0f, 2.0f);
      case Ease::OutElastic:
      {
        if (t <= 0.0f || t >= 1.0f)
          return t;
        constexpr float c4 = (2.0f * pi) / 3.0f;
        return std::pow(2.0f, -10.0f * t) * std::sin((t * 10.0f - 0.75f) * c4) + 1.0f;
      }
      case Ease::OutBounce:  return OutBounce(t);
      case Ease::SmoothStep: return t * t * (3.0f - 2.0f * t);
      case Ease::Count:      break;
    }
    return t;
  }

  const char* EaseName(Ease ease)
  {
    switch (ease)
    {
      case Ease::Linear:     return "Linear";
      case Ease::InQuad:     return "InQuad";
      case Ease::OutQuad:    return "OutQuad";
      case Ease::InOutQuad:  return "InOutQuad";
      case Ease::InCubic:    return "InCubic";
      case Ease::OutCubic:   return "OutCubic";
      case Ease::InOutCubic: return "InOutCubic";
      case Ease::InSine:     return "InSine";
      case Ease::OutSine:    return "OutSine";
      case Ease::InOutSine:  return "InOutSine";
      case Ease::InBack:     return "InBack";
      case Ease::OutBack:    return "OutBack";
      case Ease::OutElastic: return "OutElastic";
      case Ease::OutBounce:  return "OutBounce";
      case Ease::SmoothStep: return "SmoothStep";
      case Ease::Count:      break;
    }
    return "?";
  }
}
