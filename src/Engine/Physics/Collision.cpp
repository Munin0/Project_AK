// | -------------------------------
#include "Collision.hpp"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Map/CollisionGrid.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include "glm/ext/vector_float2.hpp"
#include "glm/geometric.hpp"
// | -------------------------------
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
// | -------------------------------

namespace ENG
{
  bool CollisionObjectGrid(Object& object, const CollisionGrid& grid, bool resolution)
  {
    IBoundingBox* box = object.GetComponent<ENG::IBoundingBox>();
    if (!box) return false;

    // Para colisionar con el mapa se usa el frame completo del sprite (si lo
    // hay) en vez de la caja: la caja puede ser mas pequena y estar centrada
    // para el combate, pero los muros deben seguir bloqueando igual.
    Vector2 size   = box->GetSize();
    Vector2 boxPos = box->GetPosition();
    if (auto* sprite = object.GetComponent<ENG::ISprite>())
    {
      size   = {(float)sprite->GetWidth(), (float)sprite->GetHeight()};
      boxPos = object.GetPosition();
    }

    const float footWidth  = size.x * 0.4f;
    const float footHeight = std::max(2.0f, size.y * 0.12f);

    auto blockedAt = [&](const Vector2& boxPos)
    {
      const float x = boxPos.x + (size.x - footWidth) * 0.5f;
      const float y = boxPos.y + size.y - footHeight;
      const Vector2 s[4] = {
        {x, y}, {x + footWidth, y},
        {x, y + footHeight}, {x + footWidth, y + footHeight}
      };
      for (const auto& p : s)
        if (grid.IsBlockedAtWorld(p)) return true;
      return false;
    };

    if (!blockedAt(boxPos)) return false;

    if (resolution)
    {
      const Vector2 cur  = object.GetPosition();
      const Vector2 prev = object.GetTransform().m_prevPosition;

      Vector2 tryX = {prev.x, cur.y};
      Vector2 tryY = {cur.x,  prev.y};

      Vector2 offX = boxPos + (tryX - cur);
      Vector2 offY = boxPos + (tryY - cur);

      if (!blockedAt(offX))      object.SetPosition(tryX);
      else if (!blockedAt(offY)) object.SetPosition(tryY);
      else                       object.SetPosition(prev);
    }
    return true;
  }

  bool CollisionAABB(const IBoundingBox& source, const IBoundingBox& target)
  {
    const Vector2 posA  = source.GetPosition();
    const Vector2 posB  = target.GetPosition();
    const Vector2 dimA = source.GetSize();
    const Vector2 dimB = target.GetSize();

    return (posA.x < posB.x + dimB.x &&
            posA.x + dimA.x > posB.x &&
            posA.y < posB.y + dimB.y &&
            posA.y + dimA.y > posB.y);
  }

  bool CollisionAABB(const Rectangle& a, const Rectangle& b)
  {
    return (a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y);
  }

  bool CollisionPointRect(const Vector2 &point, const Rectangle &rect)
  {
    return (point.x >= rect.x && point.x <= rect.x + rect.w) && (point.y >= rect.y && point.y <= rect.y + rect.h); 
  }

  bool CollisionCircle(const Circle& a, const Circle& b)
  {
    glm::vec2 d = {b.center.x - a.center.x, b.center.y - a.center.y};
    float distSq = glm::dot(d, d);
    float radiusSum = a.radius + b.radius;
    return distSq <= (radiusSum * radiusSum);
  }

  namespace
  {
    /// @brief Push that moves a circle out of a convex quad (vertices in order).
    /// @return false if they don't overlap (touching is not overlapping).
    bool PushCircleOutOfQuad(const std::array<glm::vec2, 4>& quad, glm::vec2 center, float radius,
                             glm::vec2& push)
    {
      const glm::vec2 centroid = (quad[0] + quad[1] + quad[2] + quad[3]) * 0.25f;

      bool      inside       = true;
      float     bestDist2    = std::numeric_limits<float>::max();
      glm::vec2 bestPoint    = quad[0];
      glm::vec2 bestNormal   = {0.0f, -1.0f};

      for (size_t i = 0; i < quad.size(); ++i)
      {
        const glm::vec2 a = quad[i];
        const glm::vec2 b = quad[(i + 1) % quad.size()];
        const glm::vec2 edge = b - a;
        const float edgeLen2 = glm::dot(edge, edge);
        if (edgeLen2 <= 0.0f)
          continue;

        // Outward normal of the edge (away from the centroid).
        glm::vec2 normal = {edge.y, -edge.x};
        if (glm::dot(normal, a - centroid) < 0.0f)
          normal = -normal;
        normal = glm::normalize(normal);

        if (glm::dot(normal, center - a) > 0.0f)
          inside = false;

        // Closest point of this edge to the center.
        const float t = std::clamp(glm::dot(center - a, edge) / edgeLen2, 0.0f, 1.0f);
        const glm::vec2 point = a + edge * t;
        const glm::vec2 d = center - point;
        const float dist2 = glm::dot(d, d);
        if (dist2 < bestDist2)
        {
          bestDist2  = dist2;
          bestPoint  = point;
          bestNormal = normal;
        }
      }

      constexpr float EPS  = 1e-6f;
      // Overlaps smaller than this are "touching": a circle that was just
      // pushed out (dist == radius up to rounding) must not hit again.
      constexpr float SLOP = 1e-3f;
      const float dist = std::sqrt(bestDist2);

      if (inside)
      {
        // Center inside the cell: leave through the nearest edge.
        const glm::vec2 dir = dist > EPS ? (bestPoint - center) / dist : bestNormal;
        push = dir * (dist + radius);
        return true;
      }

      if (dist >= radius - SLOP)
        return false;

      const glm::vec2 dir = dist > EPS ? (center - bestPoint) / dist : bestNormal;
      push = dir * (radius - dist);
      return true;
    }
  }

  bool CollisionTileToCircle(const CollisionGrid& grid, const ICircleBox& circleBox, Vector2& push)
  {
    push = {0.0f, 0.0f};

    const float radius = circleBox.GetRadius();
    const glm::vec2 cellSize = grid.GetCellSize();
    if (radius <= 0.0f || cellSize.x <= 0.0f || cellSize.y <= 0.0f)
      return false;

    const glm::vec2 start  = circleBox.GetPosition();
    glm::vec2       center = start;

    // Cells under the circle's bounding box (its 4 corners in grid space, so
    // it also works for isometric grids).
    const Vector2 corners[4] = {
      grid.WorldToGrid({center.x - radius, center.y - radius}),
      grid.WorldToGrid({center.x + radius, center.y - radius}),
      grid.WorldToGrid({center.x - radius, center.y + radius}),
      grid.WorldToGrid({center.x + radius, center.y + radius}),
    };
    float minCol = corners[0].x, maxCol = corners[0].x;
    float minRow = corners[0].y, maxRow = corners[0].y;
    for (const Vector2& c : corners)
    {
      minCol = std::min(minCol, c.x);
      maxCol = std::max(maxCol, c.x);
      minRow = std::min(minRow, c.y);
      maxRow = std::max(maxRow, c.y);
    }
    const int c0 = static_cast<int>(std::floor(minCol)), c1 = static_cast<int>(std::floor(maxCol));
    const int r0 = static_cast<int>(std::floor(minRow)), r1 = static_cast<int>(std::floor(maxRow));

    bool hit = false;
    for (int row = r0; row <= r1; ++row)
    {
      for (int col = c0; col <= c1; ++col)
      {
        if (!grid.IsSolid(col, row))
          continue;

        // Cell shape in world space: rectangle (orthogonal) or diamond (isometric).
        const std::array<glm::vec2, 4> quad = {
          glm::vec2(grid.GridToWorld(static_cast<float>(col),     static_cast<float>(row))),
          glm::vec2(grid.GridToWorld(static_cast<float>(col + 1), static_cast<float>(row))),
          glm::vec2(grid.GridToWorld(static_cast<float>(col + 1), static_cast<float>(row + 1))),
          glm::vec2(grid.GridToWorld(static_cast<float>(col),     static_cast<float>(row + 1))),
        };

        glm::vec2 cellPush;
        if (PushCircleOutOfQuad(quad, center, radius, cellPush))
        {
          center += cellPush;   // resolve this cell before testing the next one
          hit = true;
        }
      }
    }

    const glm::vec2 total = center - start;
    push = {total.x, total.y};
    return hit;
  }

  bool CollisionTileToCircle(const CollisionGrid& grid, const ICircleBox& circleBox)
  {
    Vector2 push;
    return CollisionTileToCircle(grid, circleBox, push);
  }

  bool CollisionRectTriangle(const ENG::Rectangle& rect, const ENG::Triangle& triangle)
  {
    const float left = std::min(rect.x, rect.x + rect.w);
    const float right = std::max(rect.x, rect.x + rect.w);
    const float top = std::min(rect.y, rect.y + rect.h);
    const float bottom = std::max(rect.y, rect.y + rect.h);

    const std::array<ENG::Vector2, 4> rectangleVertices = {{
      {left, top},
      {right, top},
      {right, bottom},
      {left, bottom}
    }};
    const std::array<ENG::Vector2, 3> triangleVertices = {{
      triangle.a,
      triangle.b,
      triangle.c
    }};

    const auto separatedOnAxis = [&](const ENG::Vector2& axis)
    {
      float rectMin = rectangleVertices[0].x * axis.x + rectangleVertices[0].y * axis.y;
      float rectMax = rectMin;
      for (const auto& vertex : rectangleVertices)
      {
        const float projection = vertex.x * axis.x + vertex.y * axis.y;
        rectMin = std::min(rectMin, projection);
        rectMax = std::max(rectMax, projection);
      }

      float triangleMin = triangleVertices[0].x * axis.x + triangleVertices[0].y * axis.y;
      float triangleMax = triangleMin;
      for (const auto& vertex : triangleVertices)
      {
        const float projection = vertex.x * axis.x + vertex.y * axis.y;
        triangleMin = std::min(triangleMin, projection);
        triangleMax = std::max(triangleMax, projection);
      }

      return rectMax < triangleMin || triangleMax < rectMin;
    };

    if (separatedOnAxis({1.0f, 0.0f}))
      return false;
    if (separatedOnAxis({0.0f, 1.0f}))
      return false;

    for (size_t i = 0; i < triangleVertices.size(); ++i)
    {
      const auto& start = triangleVertices[i];
      const auto& end = triangleVertices[(i + 1) % triangleVertices.size()];
      const ENG::Vector2 edge = end - start;
      const ENG::Vector2 normal{-edge.y, edge.x};
      if (separatedOnAxis(normal))
        return false;
    }

    return true;
  }

}
