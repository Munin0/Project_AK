#include "Drawer.hpp"
// | -------------------------------
#include "Engine/Render/Render.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Image/Image.hpp"
#include "Engine/Render/Image/SpriteTransform.hpp"
// | -------------------------------
#include <cstddef>
#include <glm/ext/vector_float2.hpp>
#include <glm/ext/vector_float4.hpp>
// | -------------------------------
#include <memory>
#include <vector>
#include <cstdint>
// | -------------------------------

namespace ENG
{
  namespace
  {
    // Drawer takes engine types (Vector2, Color); the Batch only takes glm.
    glm::vec2 ToVec2(const Vector2& v) { return {v.x, v.y}; }
    glm::vec4 ToVec4(const Color& c) { return {c.m_r, c.m_g, c.m_b, c.m_a}; }
  }

  void Drawer::DrawLine(const Vector2& pInit, const Vector2& pEnd, const Color& color, float thickness)
  {
    Render::Get().GetBatcher().DrawLine(ToVec2(pInit), ToVec2(pEnd), thickness, ToVec4(color));
  }

  void Drawer::DrawTexture(const Vector2& position, const Vector2& size, std::shared_ptr<RImage> texture)
  {
    Render::Get().GetBatcher().DrawTexture(ToVec2(position), ToVec2(size), texture);
  }

  void Drawer::DrawTexture(const Vector2& position, const Vector2& size, std::shared_ptr<RImage> texture, const SpriteTransform& xf)
  {
    Render::Get().GetBatcher().DrawTexture(ToVec2(position), ToVec2(size), texture, xf);
  }

  void Drawer::DrawTexture(const Rectangle& rectangle, std::shared_ptr<RImage> texture)
  {
    glm::vec2 pos = {rectangle.x, rectangle.y};
    glm::vec2 size = {rectangle.w, rectangle.h};
    Render::Get().GetBatcher().DrawTexture(pos, size, texture);
  }

  void Drawer::DrawRectangle(const Vector2& position, const Vector2& size, const Color& color)
  {
    Render::Get().GetBatcher().DrawQuad(ToVec2(position), ToVec2(size), ToVec4(color));
  }

  void Drawer::DrawRectangle(const Rectangle& rectangle, const Color& color)
  {
    glm::vec2 pos = {rectangle.x, rectangle.y};
    glm::vec2 size = {rectangle.w, rectangle.h};
    Render::Get().GetBatcher().DrawQuad(pos, size, ToVec4(color));
  }

  void Drawer::DrawRectangleOutline(const Vector2& position, const Vector2& size, const Color& color, float thickness)
  {
    Render::Get().GetBatcher().DrawQuadOutline(ToVec2(position), ToVec2(size), ToVec4(color), thickness);
  }

  void Drawer::DrawRectangleOutline(const Rectangle& rectangle, const Color& color, float thickness)
  {
    glm::vec2 pos = {rectangle.x, rectangle.y};
    glm::vec2 size = {rectangle.w, rectangle.h};
    Render::Get().GetBatcher().DrawQuadOutline(pos, size, ToVec4(color), thickness);
  }

  void Drawer::DrawCircle(const Vector2& center, float radius, const Color& color, uint32_t segments)
  {
    Render::Get().GetBatcher().DrawCircle(ToVec2(center), radius, ToVec4(color), segments);
  }

  void Drawer::DrawCircleOutline(const Vector2& center, float radius, const Color& color, float thickness, uint32_t segments)
  {
    Render::Get().GetBatcher().DrawCircleOutline(ToVec2(center), radius, ToVec4(color), thickness, segments);
  }

  void Drawer::DrawTriangle(const Vector2& pointA, const Vector2& pointB, const Vector2& pointC, const Color& color)
  {
    Render::Get().GetBatcher().DrawTriangle(ToVec2(pointA), ToVec2(pointB), ToVec2(pointC), ToVec4(color));
  }

  void Drawer::DrawTriangle(const std::vector<Vector2>& points, const Color& color)
  {
    if(points.size() != 3)
    {
      LOG_ERROR(" | << Size of the Vector is different of 3, need only 3 points for DrawTriangle");
      return;
    }
    DrawTriangle(points[0], points[1], points[2], color);
  }

  void Drawer::DrawTriangleOutline(const Vector2& pointA, const Vector2& pointB, const Vector2& pointC, const Color& color, float thickness)
  {
    auto& b = Render::Get().GetBatcher();
    const glm::vec2 pA = ToVec2(pointA);
    const glm::vec2 pB = ToVec2(pointB);
    const glm::vec2 pC = ToVec2(pointC);
    const glm::vec4 rgba = ToVec4(color);

    b.DrawLine(pA, pB, thickness, rgba);
    b.DrawLine(pB, pC, thickness, rgba);
    b.DrawLine(pC, pA, thickness, rgba);
  }

  void Drawer::DrawPolygon(const std::vector<Vector2>& points, const Color& color)
  {
    if(points.size() < 3)
    {
      LOG_ERROR(" | << Polygon needs >3 points to be drawed");
      return;
    }
    std::vector<glm::vec2> glPoints;
    glPoints.reserve(points.size());
    for(auto& p : points)
      glPoints.push_back(ToVec2(p));
    Render::Get().GetBatcher().DrawPolygon(glPoints, ToVec4(color));
  }

  void Drawer::DrawPolygonOutline(const std::vector<Vector2>& points, const Color& color, float thickness)
  {
    if(points.size() < 2)
    {
      LOG_ERROR(" | << Polygon outline needs at least 2 points to be drawed");
      return;
    }
    auto& b = Render::Get().GetBatcher();
    const glm::vec4 rgba = ToVec4(color);
    for(size_t i = 0; i < points.size(); ++i)
    {
      // The last point connects back to the first one.
      const Vector2& next = points[(i + 1) % points.size()];
      b.DrawLine(ToVec2(points[i]), ToVec2(next), thickness, rgba);
    }
  }
}
