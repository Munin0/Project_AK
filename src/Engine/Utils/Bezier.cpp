// | ------------------------------------ |
#include "Bezier.hpp"
// | ------------------------------------ |
#include "Engine/Render/Batching/Drawer.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Utils/Interpolation.hpp"
#include "Engine/Utils/Vector2.hpp"
// | ------------------------------------ |
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>
// | ------------------------------------ |

namespace
{
  constexpr std::size_t SAMPLES      = 64;       // of the table of lengths, per stretch
  constexpr std::size_t DRAW_SAMPLES = 24;       // quads per stretch of Draw()
  constexpr float       SAME_POINT   = 0.001f;

  ENG::Vector2 At(const ENG::CubicBezier& cb, float factor)
  {
    return ENG::Cubic(cb.pointA, cb.pointB, cb.controlA, cb.controlB, factor);
  }

  // Controls of the stretch between b and c so that the curve passes through a, b, c and d.
  ENG::CubicBezier CatmullRom(const ENG::Vector2& a, const ENG::Vector2& b, const ENG::Vector2& c, const ENG::Vector2& d)
  {
    // Centripetal: the time between two points is the square root of their distance.
    const float ab = std::sqrt((b - a).Length());
    const float bc = std::sqrt((c - b).Length());
    const float cd = std::sqrt((d - c).Length());

    ENG::CubicBezier cb;
    cb.pointA   = b;
    cb.pointB   = c;
    cb.controlA = (c * (ab * ab) - a * (bc * bc) + b * (2.0f * ab * ab + 3.0f * ab * bc + bc * bc)) /
                  (3.0f * ab * (ab + bc));
    cb.controlB = (b * (cd * cd) - d * (bc * bc) + c * (2.0f * cd * cd + 3.0f * cd * bc + bc * bc)) /
                  (3.0f * cd * (cd + bc));
    return cb;
  }
}

namespace ENG
{
  Bezier Bezier::FromPoints(const std::vector<Vector2>& points, bool closed)
  {
    // Two equal points in a row have no direction between them.
    std::vector<Vector2> p;
    for (const Vector2& point : points)
    {
      if (p.empty() || (point - p.back()).Length() > SAME_POINT)
        p.push_back(point);
    }
    while (closed && p.size() > 1 && (p.front() - p.back()).Length() <= SAME_POINT)
      p.pop_back();

    Bezier curve;
    const std::size_t n = p.size();
    if (n < (closed ? 3u : 2u))
      return curve;

    for (std::size_t i = 0; i < (closed ? n : n - 1); ++i)
    {
      const Vector2& b = p[i];
      const Vector2& c = p[(i + 1) % n];
      // An open curve has no neighbour at its ends: one is made up, straight on.
      const Vector2 a = closed || i > 0 ? p[(i + n - 1) % n] : b * 2.0f - c;
      const Vector2 d = closed || i + 2 < n ? p[(i + 2) % n] : c * 2.0f - b;
      curve.AddPath(CatmullRom(a, b, c, d));
    }
    return curve;
  }

  void Bezier::AddPath(const CubicBezier& cb)
  {
    if (m_lengths.empty())
      m_lengths.push_back(0.0f);
    m_pathing.push_back(cb);

    double  length   = m_lengths.back();   // double: many small sums
    Vector2 previous = cb.pointA;
    for (std::size_t i = 1; i <= SAMPLES; ++i)
    {
      const Vector2 point = At(cb, static_cast<float>(i) / static_cast<float>(SAMPLES));
      length += static_cast<double>((point - previous).Length());
      m_lengths.push_back(static_cast<float>(length));
      previous = point;
    }
  }

  void Bezier::PopLast(void)
  {
    if (this->m_pathing.empty())
      return;
    this->m_pathing.pop_back();
    m_lengths.resize(m_pathing.empty() ? 0 : m_pathing.size() * SAMPLES + 1);
  }

  bool Bezier::IsClosed(void) const
  {
    return !m_pathing.empty() && (m_pathing.front().pointA - m_pathing.back().pointB).Length() <= SAME_POINT;
  }

  Bezier::Place Bezier::Find(float distance) const
  {
    const float length = GetLength();
    if (IsClosed() && length > 0.0f)
    {
      distance = std::fmod(distance, length);
      if (distance < 0.0f)
        distance += length;
    }
    distance = std::clamp(distance, 0.0f, length);

    // First sample past the distance: the place is between the one before and it.
    const auto        it     = std::upper_bound(m_lengths.begin(), m_lengths.end(), distance);
    const std::size_t next   = std::clamp<std::size_t>(static_cast<std::size_t>(it - m_lengths.begin()), 1, m_lengths.size() - 1);
    const float       before = m_lengths[next - 1];
    const float       span   = m_lengths[next] - before;
    const float       part   = span > 0.0f ? (distance - before) / span : 0.0f;
    const std::size_t path   = (next - 1) / SAMPLES;
    return {path, (static_cast<float>((next - 1) % SAMPLES) + part) / static_cast<float>(SAMPLES)};
  }

  Vector2 Bezier::GetPoint(float distance) const
  {
    if (m_pathing.empty())
      return {0.0f, 0.0f};
    const Place place = Find(distance);
    return At(m_pathing[place.m_path], place.m_factor);
  }

  Vector2 Bezier::GetDirection(float distance) const
  {
    if (m_pathing.empty())
      return {1.0f, 0.0f};
    const Place        place = Find(distance);
    const CubicBezier& cb    = m_pathing[place.m_path];
    Vector2 tangent = CubicTangent(cb.pointA, cb.pointB, cb.controlA, cb.controlB, place.m_factor);
    if (tangent.Length() <= SAME_POINT)
    {
      // A control on its end: there is no derivative there, but there is one very close.
      const float close = place.m_factor < 0.5f ? place.m_factor + 0.01f : place.m_factor - 0.01f;
      tangent = CubicTangent(cb.pointA, cb.pointB, cb.controlA, cb.controlB, close);
    }
    return tangent.Length() > 0.0f ? tangent.Normalize() : Vector2{1.0f, 0.0f};
  }

  std::vector<Vector2> Bezier::GetSide(float offset, std::size_t count) const
  {
    std::vector<Vector2> side;
    if (m_pathing.empty())
      return side;
    count = std::max<std::size_t>(count, 2);
    side.reserve(count);
    const bool closed = IsClosed();
    for (std::size_t i = 0; i < count; ++i)
    {
      if (closed && i + 1 == count)
      {
        side.push_back(side.front());   // exactly the same point: no gap where it closes
        break;
      }
      const float   distance  = GetLength() * static_cast<float>(i) / static_cast<float>(count - 1);
      const Vector2 direction = GetDirection(distance);
      side.push_back(GetPoint(distance) + Vector2{-direction.y, direction.x} * offset);
    }
    return side;
  }

  void Bezier::Draw(float width, const Color& color) const
  {
    const std::size_t          count = m_pathing.size() * DRAW_SAMPLES + 1;
    const std::vector<Vector2> left  = GetSide(-width * 0.5f, count);
    const std::vector<Vector2> right = GetSide(width * 0.5f, count);
    for (std::size_t i = 1; i < left.size(); ++i)
    {
      Drawer::DrawTriangle(left[i - 1], right[i - 1], right[i], color);
      Drawer::DrawTriangle(left[i - 1], right[i], left[i], color);
    }
  }
}
