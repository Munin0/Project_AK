// | ------------------------------------ |
#pragma once
// | ------------------------------------ |
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Utils/Vector2.hpp"
// | ------------------------------------ |
#include <cstddef>
#include <vector>
// | ------------------------------------ |

namespace ENG
{

  /// @brief One stretch: from pointA to pointB, leaving towards controlA and arriving from controlB.
  struct CubicBezier
  {
    Vector2 pointA, pointB;
    Vector2 controlA, controlB;
  };

  /**
   * @brief A curve made of stretches joined end to end, travelled by distance.
   *
   * For a race track, the path of an enemy or of a camera. The factor of Cubic() does not
   * advance at a constant speed (it goes slower where the curve closes), so the curve keeps a
   * table of lengths and everything is asked by the distance from its start, in the units of
   * the points: adding speed * dt to a distance moves at that speed everywhere.
   *
   * If the last stretch ends where the first one starts the curve is closed, and a distance
   * past its end (or negative) goes on around it. In an open curve it stays at the end.
   *
   * @code
   * const ENG::Bezier track = ENG::Bezier::FromPoints(points, true);
   * m_distance += speed * dt;
   * const ENG::Vector2 position  = track.GetPoint(m_distance);
   * const ENG::Vector2 direction = track.GetDirection(m_distance);   // angle: atan2(y, x)
   * @endcode
   */
  class Bezier
  {
    public:
      /**
       * @brief Smooth curve that passes through all the points (centripetal Catmull-Rom).
       *
       * Easier to design than placing control points, and it makes no loops when some points
       * are much closer than others. A point equal to the previous one is ignored.
       *
       * @param[in] points Points in order. A closed curve does not repeat the first one.
       * @param[in] closed true to come back to the first point.
       * @return The curve; empty with fewer than 2 different points (3 if closed).
       */
      static Bezier FromPoints(const std::vector<Vector2>& points, bool closed);

      /// @brief Adds a stretch at the end. It should start where the last one ends: a gap is
      ///        jumped at once, it has no length.
      void AddPath(const CubicBezier& cb);

      /// @brief Removes the last stretch.
      void PopLast(void);

      /// @brief The stretches, in order.
      const std::vector<CubicBezier>& GetPaths(void) const { return m_pathing; }

      /// @brief Whether it has no stretches (its points are {0, 0}).
      bool IsEmpty(void) const { return m_pathing.empty(); }

      /// @brief Whether it ends where it starts.
      bool IsClosed(void) const;

      /// @brief Length of the whole curve.
      float GetLength(void) const { return m_lengths.empty() ? 0.0f : m_lengths.back(); }

      /// @brief Point at that distance from the start.
      Vector2 GetPoint(float distance) const;

      /// @brief Where the curve goes at that distance (length 1).
      Vector2 GetDirection(float distance) const;

      /**
       * @brief A line parallel to the curve: the edge of a track, a lane...
       *
       * On the inside of a bend tighter than @p offset the line crosses itself.
       *
       * @param[in] offset Distance to the curve; positive = right of the direction (y down).
       * @param[in] count  Points, evenly spaced from the start to the end, both included (2 at least).
       */
      std::vector<Vector2> GetSide(float offset, std::size_t count) const;

      /// @brief Draws it as a strip @p width wide (the asphalt of a track). It is computed on
      ///        every call; to draw a big one each frame, keep the GetSide() of both edges.
      void Draw(float width, const Color& color) const;

    private:
      /// @brief A place of the curve: stretch and factor in it.
      struct Place
      {
        std::size_t m_path;
        float       m_factor;
      };

      Place Find(float distance) const;

      std::vector<CubicBezier> m_pathing;
      std::vector<float>       m_lengths;   ///< Length up to each sample: SAMPLES per stretch, plus the start.
  };
}
