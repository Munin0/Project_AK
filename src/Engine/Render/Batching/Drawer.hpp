// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Image/Image.hpp"
#include "Engine/Render/Image/SpriteTransform.hpp"
// | -------------------------------
#include <memory>
#include <vector>
#include <cstdint>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Immediate drawing helpers for basic shapes and textures.
   *
   * Drawer groups static functions to draw lines, rectangles, circles,
   * triangles, polygons and textures directly, without creating an Object.
   * It is meant to be used while a frame is being drawn.
   *
   * Usage:
   * @code
   * ENG::Drawer::DrawRectangle({100.0f, 100.0f}, {50.0f, 30.0f}, ENG::Color::Red);
   * ENG::Drawer::DrawCircle({200.0f, 150.0f}, 25.0f, ENG::Color::Blue, 32);
   * @endcode
   *
   * @note Drawer only has static functions and is not meant to be instantiated.
   */
  class Drawer
  {
    public:
      /**
       * @brief Draws a line between two points.
       *
       * @param[in] pInit     Start point.
       * @param[in] pEnd      End point.
       * @param[in] color     Color of the line.
       * @param[in] thickness Thickness of the line. Defaults to 1.0.
       */
      static void DrawLine(const Vector2& pInit, const Vector2& pEnd, const Color& color, float thickness = 1.0f);

      /**
       * @brief Draws a texture at a position with a given size.
       *
       * @param[in] position  Position of the texture.
       * @param[in] size      Size to draw the texture with: { width, height }.
       * @param[in] texture   Texture to draw.
       */
      static void DrawTexture(const Vector2& position, const Vector2& size, std::shared_ptr<RImage> texture);

      /**
       * @brief Draws a texture rotated and/or mirrored.
       *
       * @param[in] position  Top-left corner of the texture before rotating.
       * @param[in] size      Size to draw the texture with: { width, height }.
       * @param[in] texture   Texture to draw.
       * @param[in] xf        Rotation (degrees, around xf.m_pivot) and mirroring.
       */
      static void DrawTexture(const Vector2& position, const Vector2& size, std::shared_ptr<RImage> texture, const SpriteTransform& xf);

      /**
       * @brief Draws a texture inside a rectangle.
       *
       * @param[in] rectangle  Area to draw the texture in: position { x, y }
       *                       and size { w, h }.
       * @param[in] texture    Texture to draw.
       */
      static void DrawTexture(const Rectangle& rectangle, std::shared_ptr<RImage> texture);

      /**
       * @brief Draws a filled rectangle.
       *
       * @param[in] position  Position of the rectangle.
       * @param[in] size      Size of the rectangle: { width, height }.
       * @param[in] color     Fill color.
       */
      static void DrawRectangle(const Vector2& position, const Vector2& size, const Color& color);

      /**
       * @brief Draws a filled rectangle.
       *
       * @param[in] rectangle  Rectangle to draw: position { x, y } and size { w, h }.
       * @param[in] color      Fill color.
       */
      static void DrawRectangle(const Rectangle& rectangle, const Color& color);


      /**
       * @brief Draws the outline of a rectangle.
       *
       * @param[in] position  Position of the rectangle.
       * @param[in] size      Size of the rectangle: { width, height }.
       * @param[in] color     Color of the outline.
       * @param[in] thickness Thickness of the outline. Defaults to 1.0.
       */
      static void DrawRectangleOutline(const Vector2& position, const Vector2& size, const Color& color, float thickness = 1.0f);

      /**
       * @brief Draws the outline of a rectangle.
       *
       * @param[in] rectangle  Rectangle to draw: position { x, y } and size { w, h }.
       * @param[in] color      Color of the outline.
       * @param[in] thickness  Thickness of the outline. Defaults to 1.0.
       */
      static void DrawRectangleOutline(const Rectangle& rectangle, const Color& color, float thickness = 1.0f);

      /**
       * @brief Draws a filled circle.
       *
       * The circle is approximated with a number of segments: more segments
       * give a smoother circle.
       *
       * @param[in] center    Center of the circle.
       * @param[in] radius    Radius of the circle.
       * @param[in] color     Fill color.
       * @param[in] segments  Number of segments used to approximate the circle.
       */
      static void DrawCircle(const Vector2& center, float radius, const Color& color, uint32_t segments);

      /**
       * @brief Draws the outline of a circle.
       *
       * The circle is approximated with a number of segments: more segments
       * give a smoother circle.
       *
       * @param[in] center    Center of the circle.
       * @param[in] radius    Radius of the circle.
       * @param[in] color     Color of the outline.
       * @param[in] segments  Number of segments used to approximate the circle.
       * @param[in] thickness Thickness of the outline. Defaults to 1.0.
       */
      static void DrawCircleOutline(const Vector2& center, float radius, const Color& color, float thickness = 1.0f, uint32_t segments = 32);

      /**
       * @brief Draws a filled triangle from its three vertices.
       *
       * @param[in] pointA First vertex.
       * @param[in] pointB Second vertex.
       * @param[in] pointC Third vertex.
       * @param[in] color  Fill color.
       */
      static void DrawTriangle(const Vector2& pointA, const Vector2& pointB, const Vector2& pointC, const Color& color);

      /**
       * @brief Draws a filled triangle from a list of vertices.
       *
       * @param[in] points  Vertices of the triangle. Three points are expected.
       * @param[in] color   Fill color.
       */
      static void DrawTriangle(const std::vector<Vector2>& points, const Color& color);

      /**
       * @brief Draws the outline of a triangle.
       *
       * @param[in] pointA    First vertex.
       * @param[in] pointB    Second vertex.
       * @param[in] pointC    Third vertex.
       * @param[in] color     Color of the outline.
       * @param[in] thickness Thickness of the outline. Defaults to 1.0.
       */
      static void DrawTriangleOutline(const Vector2& pointA, const Vector2& pointB, const Vector2& pointC, const Color& color, float thickness = 1.0f);

      /**
       * @brief Draws a filled polygon.
       *
       * @param[in] points  Vertices of the polygon, in order.
       * @param[in] color   Fill color.
       */
      static void DrawPolygon(const std::vector<Vector2>& points, const Color& color);

      /**
       * @brief Draws the outline of a polygon.
       *
       * @param[in] points    Vertices of the polygon, in order.
       * @param[in] color     Color of the outline.
       * @param[in] thickness Thickness of the outline. Defaults to 1.0.
       */
      static void DrawPolygonOutline(const std::vector<Vector2>& points, const Color& color, float thickness = 1.0f);
  };
}
