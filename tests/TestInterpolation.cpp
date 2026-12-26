// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Utils/Interpolation.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------

using namespace ENG;

namespace
{
  const Vector2 START{10.0f, 20.0f};
  const Vector2 DEST{110.0f, -20.0f};
  const Vector2 CTRL1{0.0f, 100.0f};
  const Vector2 CTRL2{50.0f, 60.0f};

  void CheckPoint(const Vector2& p, float x, float y)
  {
    CHECK(p.x == doctest::Approx(x));
    CHECK(p.y == doctest::Approx(y));
  }
}

TEST_CASE("Interpolation: every curve starts at start and ends at dest")
{
  using LineFn  = Vector2 (*)(const Vector2&, const Vector2&, float);
  using QuadFn  = Vector2 (*)(const Vector2&, const Vector2&, const Vector2&, float);
  using CubicFn = Vector2 (*)(const Vector2&, const Vector2&, const Vector2&, const Vector2&, float);

  for (LineFn f : {&Linear, &LinearEaseIn, &LinearEaseOut, &LinearInOut, &LinearSmoothStep})
  {
    CheckPoint(f(START, DEST, 0.0f), START.x, START.y);
    CheckPoint(f(START, DEST, 1.0f), DEST.x, DEST.y);
  }
  for (QuadFn f : {&Quadratic, &QuadraticEaseIn, &QuadraticEaseOut, &QuadraticInOut, &QuadraticSmoothStep})
  {
    CheckPoint(f(START, DEST, CTRL1, 0.0f), START.x, START.y);
    CheckPoint(f(START, DEST, CTRL1, 1.0f), DEST.x, DEST.y);
  }
  for (CubicFn f : {&Cubic, &CubicEaseIn, &CubicEaseOut, &CubicInOut, &CubicSmoothStep})
  {
    CheckPoint(f(START, DEST, CTRL1, CTRL2, 0.0f), START.x, START.y);
    CheckPoint(f(START, DEST, CTRL1, CTRL2, 1.0f), DEST.x, DEST.y);
  }
}

TEST_CASE("Interpolation: points inside the curves")
{
  const Vector2 zero{0.0f, 0.0f};
  const Vector2 end{100.0f, 0.0f};
  CheckPoint(Linear(zero, end, 0.25f), 25.0f, 0.0f);
  // Bezier at t = 0.5: (start + 2 ctrl + dest) / 4 and (start + 3 c1 + 3 c2 + dest) / 8.
  CheckPoint(Quadratic(zero, end, {50.0f, 100.0f}, 0.5f), 50.0f, 50.0f);
  CheckPoint(Cubic(zero, end, {0.0f, 80.0f}, {100.0f, 80.0f}, 0.5f), 50.0f, 60.0f);
}

TEST_CASE("Interpolation: the easing changes the speed, not the path")
{
  const Vector2 zero{0.0f, 0.0f};
  const Vector2 end{100.0f, 0.0f};
  CHECK(LinearEaseIn(zero, end, 0.25f).x == doctest::Approx(6.25f));
  CHECK(LinearEaseOut(zero, end, 0.25f).x == doctest::Approx(43.75f));
  CHECK(LinearInOut(zero, end, 0.25f).x == doctest::Approx(12.5f));
  CHECK(LinearInOut(zero, end, 0.75f).x == doctest::Approx(87.5f));
  CHECK(LinearSmoothStep(zero, end, 0.25f).x == doctest::Approx(15.625f));
  // Same factor after the easing = same point of the curve.
  const Vector2 eased = QuadraticEaseIn(START, DEST, CTRL1, 0.5f);
  CheckPoint(Quadratic(START, DEST, CTRL1, 0.25f), eased.x, eased.y);
}
