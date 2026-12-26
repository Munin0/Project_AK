// | ------------------------------------ |
#pragma once
// | ------------------------------------ |
#include "Vector2.hpp"
// | ------------------------------------ |

namespace ENG
{
  [[maybe_unused]] Vector2 Linear(const Vector2& start, const Vector2& dest, float factor);
  [[maybe_unused]] Vector2 LinearEaseIn(const Vector2& start, const Vector2& dest, float factor);
  [[maybe_unused]] Vector2 LinearEaseOut(const Vector2& start, const Vector2& dest, float factor);
  [[maybe_unused]] Vector2 LinearInOut(const Vector2& start, const Vector2& dest, float factor);
  [[maybe_unused]] Vector2 LinearSmoothStep(const Vector2& start, const Vector2& dest, float factor);

  [[maybe_unused]] Vector2 Quadratic(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint, float factor);
  [[maybe_unused]] Vector2 QuadraticEaseIn(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint, float factor);
  [[maybe_unused]] Vector2 QuadraticEaseOut(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint, float factor);
  [[maybe_unused]] Vector2 QuadraticInOut(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint, float factor);
  [[maybe_unused]] Vector2 QuadraticSmoothStep(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint, float factor);

  [[maybe_unused]] Vector2 Cubic(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint1, const Vector2& ctrlPoint2, float factor);
  [[maybe_unused]] Vector2 CubicEaseIn(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint1, const Vector2& ctrlPoint2, float factor);
  [[maybe_unused]] Vector2 CubicEaseOut(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint1, const Vector2& ctrlPoint2, float factor);
  [[maybe_unused]] Vector2 CubicInOut(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint1, const Vector2& ctrlPoint2, float factor);
  [[maybe_unused]] Vector2 CubicSmoothStep(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint1, const Vector2& ctrlPoint2, float factor);

  /// @brief Derivative of Quadratic() at @p factor: where the curve goes. Not normalized; {0, 0}
  ///        at an end whose control point is on it.
  [[maybe_unused]] Vector2 QuadraticTangent(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint, float factor);

  /// @brief Derivative of Cubic() at @p factor (see QuadraticTangent()).
  [[maybe_unused]] Vector2 CubicTangent(const Vector2& start, const Vector2& dest, const Vector2& ctrlPoint1, const Vector2& ctrlPoint2, float factor);
}
