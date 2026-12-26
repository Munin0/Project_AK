// | ------------------------------------ |
#include "Interpolation.hpp"
// | ------------------------------------ |
#include "Vector2.hpp"
// | ------------------------------------ |

namespace
{
  ENG::Vector2 Lerp(const ENG::Vector2& init, const ENG::Vector2& dest, float t)
  {
    return ENG::Vector2(init + (dest - init) * t);
  }
  
  ENG::Vector2 LerpTwo(const ENG::Vector2& init, const ENG::Vector2& dest, const ENG::Vector2& crtl, float t)
  {
    float tm = (1-t);
    float tm2 = tm * tm;
    float t2 = t*t;
    return ENG::Vector2{
      tm2 * init.x + (2*tm*t*crtl.x) + t2*dest.x,
      tm2 * init.y + (2*tm*t*crtl.y) + t2*dest.y
    };
  }

  ENG::Vector2 LerpThree(const ENG::Vector2& init, const ENG::Vector2& dest, const ENG::Vector2& crtl1, const ENG::Vector2& crtl2, float t)
  {
    float tm = (1-t);
    float tm2 = tm * tm;
    float tm3 = tm*tm*tm;
    float t2 = t*t;
    float t3 = t*t*t;

    return ENG::Vector2{
      tm3 * init.x + (3*tm2*t*crtl1.x) + (3*tm*t2*crtl2.x) + t3*dest.x,
      tm3 * init.y + (3*tm2*t*crtl1.y) + (3*tm*t2*crtl2.y) + t3*dest.y
    };
  }

  // | ------------------------------------ Easing
  // Each one maps a factor in [0, 1] to another factor in [0, 1]: the curve
  // (Linear / Quadratic / Cubic) gives the path, the easing gives the speed.

  // Starts slow, ends fast.
  float EaseIn(float t)
  {
    return t * t;
  }

  // Starts fast, ends slow.
  float EaseOut(float t)
  {
    return t * (2 - t);
  }

  // Slow at both ends, fast in the middle.
  float InOut(float t)
  {
    return t < 0.5f ? 2 * t * t : -1 + (4 - 2 * t) * t;
  }

  // Like InOut, but smoother (zero speed at both ends).
  float SmoothStep(float t)
  {
    return t * t * (3 - 2 * t);
  }
}

namespace ENG
{
  Vector2 Linear(const Vector2& start, const Vector2& dest, float factor)
  {
    return Lerp(start, dest, factor);
  }

  Vector2 LinearEaseIn(const Vector2& start, const Vector2& dest, float factor)
  {
    return Lerp(start, dest, EaseIn(factor));
  }

  Vector2 LinearEaseOut(const Vector2& start, const Vector2& dest, float factor)
  {
    return Lerp(start, dest, EaseOut(factor));
  }

  Vector2 LinearInOut(const Vector2& start, const Vector2& dest, float factor)
  {
    return Lerp(start, dest, InOut(factor));
  }

  Vector2 LinearSmoothStep(const Vector2& start, const Vector2& dest, float factor)
  {
    return Lerp(start, dest, SmoothStep(factor));
  }

  // | Quadratic
  Vector2 Quadratic(const Vector2 &start, const Vector2 &dest, const Vector2 &ctrlPoint, float factor)
  {
    return LerpTwo(start, dest, ctrlPoint, factor);
  }

  Vector2 QuadraticEaseIn(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint, float factor)
  {
    return LerpTwo(start, dest, ctrlPoint, EaseIn(factor));
  }

  Vector2 QuadraticEaseOut(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint, float factor)
  {
    return LerpTwo(start, dest, ctrlPoint, EaseOut(factor));
  }

  Vector2 QuadraticInOut(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint, float factor)
  {
    return LerpTwo(start, dest, ctrlPoint, InOut(factor));
  }

  Vector2 QuadraticSmoothStep(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint, float factor)
  {
    return LerpTwo(start, dest, ctrlPoint, SmoothStep(factor));
  }

  // | Cubic
  Vector2 Cubic(const Vector2 &start, const Vector2 &dest, const Vector2 &ctrlPoint1, const Vector2 &ctrlPoint2, float factor)
  {
    return LerpThree(start, dest, ctrlPoint1, ctrlPoint2, factor);
  }

  Vector2 CubicEaseIn(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint1, const Vector2& ctrlPoint2, float factor)
  {
    return LerpThree(start, dest, ctrlPoint1, ctrlPoint2, EaseIn(factor));
  }

  Vector2 CubicEaseOut(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint1, const Vector2& ctrlPoint2, float factor)
  {
    return LerpThree(start, dest, ctrlPoint1, ctrlPoint2, EaseOut(factor));
  }

  Vector2 CubicInOut(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint1, const Vector2& ctrlPoint2, float factor)
  {
    return LerpThree(start, dest, ctrlPoint1, ctrlPoint2, InOut(factor));
  }

  Vector2 CubicSmoothStep(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint1, const Vector2& ctrlPoint2, float factor)
  {
    return LerpThree(start, dest, ctrlPoint1, ctrlPoint2, SmoothStep(factor));
  }

  // | ------------------------------------ Tangents
  Vector2 QuadraticTangent(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint, float factor)
  {
    const float inverse = 1.0f - factor;
    return (ctrlPoint - start) * (2.0f * inverse) + (dest - ctrlPoint) * (2.0f * factor);
  }

  Vector2 CubicTangent(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint1, const Vector2& ctrlPoint2, float factor)
  {
    // A quadratic Bezier of the differences between the points, times 3.
    const float inverse = 1.0f - factor;
    return (ctrlPoint1 - start) * (3.0f * inverse * inverse) +
           (ctrlPoint2 - ctrlPoint1) * (6.0f * inverse * factor) +
           (dest - ctrlPoint2) * (3.0f * factor * factor);
  }
}
