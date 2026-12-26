// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Utils/Bezier.hpp"
#include "Engine/Utils/Interpolation.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <cmath>
#include <vector>
// | -------------------------------

using namespace ENG;

namespace
{
  constexpr float PI = 3.14159265f;

  void CheckPoint(const Vector2& p, float x, float y, float margin = 0.01f)
  {
    CHECK(std::abs(p.x - x) <= margin);
    CHECK(std::abs(p.y - y) <= margin);
  }

  float Distance(const Vector2& a, const Vector2& b)
  {
    return (a - b).Length();
  }

  // Points of a circle, clockwise on screen (y down).
  std::vector<Vector2> CirclePoints(int count, float radius)
  {
    std::vector<Vector2> points;
    for (int i = 0; i < count; ++i)
    {
      const float angle = 2.0f * PI * static_cast<float>(i) / static_cast<float>(count);
      points.push_back({radius * std::cos(angle), radius * std::sin(angle)});
    }
    return points;
  }
}

TEST_CASE("Interpolation: the tangents are the derivative of the curves")
{
  const Vector2 start{10.0f, 20.0f}, dest{110.0f, -20.0f}, c1{0.0f, 100.0f}, c2{50.0f, 60.0f};
  const float   h = 0.005f;
  for (float t : {0.1f, 0.35f, 0.5f, 0.8f})
  {
    const Vector2 quadratic = (Quadratic(start, dest, c1, t + h) - Quadratic(start, dest, c1, t - h)) / (2.0f * h);
    CheckPoint(QuadraticTangent(start, dest, c1, t), quadratic.x, quadratic.y, 0.1f);
    const Vector2 cubic = (Cubic(start, dest, c1, c2, t + h) - Cubic(start, dest, c1, c2, t - h)) / (2.0f * h);
    CheckPoint(CubicTangent(start, dest, c1, c2, t), cubic.x, cubic.y, 0.1f);
  }
  CheckPoint(CubicTangent(start, dest, c1, c2, 0.0f), 3.0f * (c1.x - start.x), 3.0f * (c1.y - start.y));
}

TEST_CASE("Bezier: an empty curve answers without breaking")
{
  Bezier curve;
  CHECK(curve.IsEmpty());
  CHECK_FALSE(curve.IsClosed());
  CHECK(curve.GetLength() == 0.0f);
  CheckPoint(curve.GetPoint(5.0f), 0.0f, 0.0f);
  CHECK(curve.GetDirection(5.0f).Length() == doctest::Approx(1.0f));
  CHECK(curve.GetSide(1.0f, 10).empty());
  curve.PopLast();
  CHECK(Bezier::FromPoints({}, true).IsEmpty());
  CHECK(Bezier::FromPoints({{1.0f, 1.0f}, {1.0f, 1.0f}}, false).IsEmpty());
  CHECK(Bezier::FromPoints({{0.0f, 0.0f}, {9.0f, 0.0f}, {0.0f, 0.0f}}, true).IsEmpty());
}

TEST_CASE("Bezier: an open curve is travelled by distance and stays at its ends")
{
  // Controls all over the place: the factor does not advance evenly, the distance does.
  Bezier curve;
  curve.AddPath({{0.0f, 0.0f}, {100.0f, 0.0f}, {5.0f, 0.0f}, {10.0f, 0.0f}});
  CHECK(curve.GetLength() == doctest::Approx(100.0f));
  CHECK_FALSE(curve.IsClosed());
  CheckPoint(curve.GetPoint(25.0f), 25.0f, 0.0f, 0.05f);
  CheckPoint(curve.GetPoint(80.0f), 80.0f, 0.0f, 0.05f);
  CheckPoint(curve.GetPoint(-10.0f), 0.0f, 0.0f);
  CheckPoint(curve.GetPoint(500.0f), 100.0f, 0.0f);

  curve.AddPath({{100.0f, 0.0f}, {100.0f, 50.0f}, {100.0f, 20.0f}, {100.0f, 30.0f}});
  CHECK(curve.GetLength() == doctest::Approx(150.0f));
  CheckPoint(curve.GetPoint(125.0f), 100.0f, 25.0f, 0.05f);
  CheckPoint(curve.GetDirection(125.0f), 0.0f, 1.0f);
  curve.PopLast();
  CHECK(curve.GetLength() == doctest::Approx(100.0f));
  CheckPoint(curve.GetPoint(500.0f), 100.0f, 0.0f);
}

TEST_CASE("Bezier: a closed curve through points goes around, smooth and at constant speed")
{
  const float  radius = 100.0f;
  const auto   points = CirclePoints(12, radius);
  const Bezier curve  = Bezier::FromPoints(points, true);
  REQUIRE(curve.GetPaths().size() == 12);
  CHECK(curve.IsClosed());
  const float length = curve.GetLength();
  CHECK(length == doctest::Approx(2.0f * PI * radius).epsilon(0.005));
  for (std::size_t i = 0; i < points.size(); ++i)
    CheckPoint(curve.GetPoint(length * static_cast<float>(i) / 12.0f), points[i].x, points[i].y, 0.1f);

  const float step = length / 500.0f;
  for (int i = 0; i < 500; ++i)
  {
    const float d = step * static_cast<float>(i);
    CHECK(Distance(curve.GetPoint(d), curve.GetPoint(d + step)) == doctest::Approx(step).epsilon(0.02));
    // No peak between stretches: the direction turns the same everywhere.
    CHECK(Distance(curve.GetDirection(d), curve.GetDirection(d + step)) < 0.03f);
  }
  const Vector2 inside = curve.GetPoint(37.0f);
  CheckPoint(curve.GetPoint(37.0f + length), inside.x, inside.y, 0.02f);
  CheckPoint(curve.GetPoint(37.0f - length), inside.x, inside.y, 0.02f);
}

TEST_CASE("Bezier: points at very different distances make no loops")
{
  const Bezier curve = Bezier::FromPoints({{0.0f, 0.0f}, {300.0f, 0.0f}, {305.0f, 5.0f}, {305.0f, 200.0f}}, false);
  // With loops the curve would be much longer than the lines between the points.
  CHECK(curve.GetLength() < 520.0f);
  for (float d = 0.0f; d < 290.0f; d += 5.0f)
    CHECK(curve.GetDirection(d).x > 0.9f);
}

TEST_CASE("Bezier: repeated points are ignored, also the first one at the end of a closed curve")
{
  const Bezier a = Bezier::FromPoints({{0.0f, 0.0f}, {50.0f, 0.0f}, {50.0f, 50.0f}}, true);
  const Bezier b = Bezier::FromPoints({{0.0f, 0.0f}, {50.0f, 0.0f}, {50.0f, 0.0f}, {50.0f, 50.0f}, {0.0f, 0.0f}}, true);
  REQUIRE(a.GetPaths().size() == 3);
  CHECK(b.GetPaths().size() == 3);
  CHECK(a.GetLength() == b.GetLength());
}

TEST_CASE("Bezier: the direction exists even with a control on its end")
{
  Bezier curve;
  curve.AddPath({{0.0f, 0.0f}, {0.0f, 80.0f}, {0.0f, 0.0f}, {0.0f, 80.0f}});
  CheckPoint(curve.GetDirection(0.0f), 0.0f, 1.0f);
  CheckPoint(curve.GetDirection(80.0f), 0.0f, 1.0f);
}

TEST_CASE("Bezier: the sides are parallel to the curve")
{
  const Bezier circle = Bezier::FromPoints(CirclePoints(16, 100.0f), true);
  // Clockwise on screen, the right side is the inside.
  const auto inside = circle.GetSide(10.0f, 65), outside = circle.GetSide(-10.0f, 65);
  REQUIRE(inside.size() == 65);
  for (std::size_t i = 0; i < inside.size(); ++i)
  {
    CHECK(inside[i].Length() == doctest::Approx(90.0f).epsilon(0.01));
    CHECK(outside[i].Length() == doctest::Approx(110.0f).epsilon(0.01));
  }
  CHECK(inside.front() == inside.back());
}
