// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <algorithm>
#include <cmath>
#include <string>

#include <glm/glm.hpp>
#include <glm/common.hpp>
#include <glm/matrix.hpp>
#include <glm/ext/vector_float2.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/ext/vector_float4.hpp>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>
// | -------------------------------

namespace ENG
{
  /**
   * @brief 2D camera with position, zoom and rotation.
   *
   * Camera2D defines which part of the world is visible. It stores the
   * position of the camera (the center of the view), the size of the
   * viewport, a zoom factor and a rotation, and provides the matrices needed
   * to render the world and to convert screen coordinates to world
   * coordinates.
   *
   * The camera does not keep a pointer to what it follows: the scene passes
   * the position every frame with Follow(). So it can never dangle when the
   * followed object is removed; the camera simply stays where it was.
   *
   * The world uses screen-like axes: X grows to the right and Y grows
   * downwards.
   *
   * Clamp: SetClamp() keeps the visible area (GetRectCamera(), so zoom and
   * rotation count) inside a rectangle of the world, usually the map
   * (SceneMap::GetBounds()). It is applied after every change of position,
   * zoom, rotation or viewport size. On an axis where the view is as large as
   * the rectangle or larger, nothing is clamped: the position stays where it
   * was put (a map that fits the screen is placed with SetPosition()).
   *
   * Dead zone: with SetDeadZone(), Follow() leaves the camera still while the
   * target moves inside a rectangle centered on the view, and only moves it
   * as much as needed to bring the target back to its edge. SetPosition() and
   * Move() ignore it (they place the camera). The clamp is applied after it.
   *
   * Usage:
   * @code
   * ENG::Camera2D camera(1280.0f, 720.0f);
   * camera.SetZoom(2.0f);
   * camera.SetClamp(map.GetBounds());   // never shows outside the map
   * camera.SetDeadZone(0.2f, 0.3f);     // 20% x 30% of the view
   * // every frame, while the player exists:
   * if (ENG::Object* player = pool.Get(playerId))
   *   camera.Follow(player->GetPosition(), dt);
   * glm::mat4 vp = camera.GetViewProjectionMatrix();
   * @endcode
   */
  class Camera2D
  {
    public:
      /**
       * @brief Creates a camera from the size of the viewport.
       *
       * The camera starts at position { 0, 0 }, with zoom 1.0 and no rotation.
       * With the debug UI it is listed in the Debug draw panel until destroyed.
       *
       * @param[in] viewportWidth  Width of the viewport, in pixels.
       * @param[in] viewportHeight Height of the viewport, in pixels.
       */
      Camera2D(float viewportWidth, float viewportHeight);

      /**
       * @brief Creates a camera from the size of the viewport.
       *
       * The camera starts at position { 0, 0 }, with zoom 1.0 and no rotation.
       *
       * @param[in] viewportSize Size of the viewport: { width, height }, in pixels.
       */
      Camera2D(const Vector2& viewportSize);

      /// @brief Copies the camera (the copy is a new camera for the debug UI).
      Camera2D(const Camera2D& other);

      /// @brief Copies the settings of @p other (this camera keeps being itself).
      Camera2D& operator=(const Camera2D& other) = default;

      /// @brief Unregisters the camera from the debug UI.
      ~Camera2D();

      /**
       * @brief Sets a name, shown by the debug UI (e.g. "Main", "Minimap").
       * @param[in] name Any text; empty = the debug UI numbers it.
       */
      void SetName(const std::string& name) { m_name = name; }

      /// @brief The name given with SetName() (empty by default).
      const std::string& GetName() const { return m_name; }

      /**
       * @brief Follows a point of the world (call it every frame).
       *
       * Without a dead zone the camera is centered on @p target instantly. With
       * one (SetDeadZone()) it only moves when @p target is outside the dead
       * zone, just enough to put it back on its edge. No smoothing; then the
       * clamp is applied. The point is passed by value, so nothing the camera
       * stores can dangle.
       *
       * @param[in] target Point of the world to keep in view.
       * @param[in] dt     Time elapsed since the previous frame, in seconds.
       *                   Currently unused (reserved for smoothing).
       */
      void Follow(const Vector2& target, float dt)
      {
        (void)dt;
        const Rectangle zone = GetDeadZoneRect();
        // Per axis: only the distance by which the target left the zone.
        if (target.x < zone.x)
          m_position.x -= zone.x - target.x;
        else if (target.x > zone.x + zone.w)
          m_position.x += target.x - (zone.x + zone.w);
        if (target.y < zone.y)
          m_position.y -= zone.y - target.y;
        else if (target.y > zone.y + zone.h)
          m_position.y += target.y - (zone.y + zone.h);
        ApplyClamp();
      }

      /**
       * @brief Sets the dead zone of Follow(), as a fraction of the visible area.
       *
       * It keeps the same share of the screen at any zoom or window size. Each
       * value is clamped to [0, 1]; 0 on an axis means no dead zone there (the
       * camera follows the target exactly on that axis).
       *
       * @param[in] width  Width of the zone, as a fraction of the view width (0.2 = 20%).
       * @param[in] height Height of the zone, as a fraction of the view height.
       */
      void SetDeadZone(float width, float height)
      {
        m_deadZone = {std::clamp(width, 0.0f, 1.0f), std::clamp(height, 0.0f, 1.0f)};
      }

      /**
       * @brief Returns the dead zone.
       * @return { width, height } as fractions of the view; { 0, 0 } = none.
       */
      const Vector2& GetDeadZone() const { return m_deadZone; }

      /**
       * @brief Returns the dead zone in the world, centered on the camera.
       *
       * Its size is GetDeadZone() times the visible area (GetRectCamera()).
       * Useful to draw it while tuning it.
       *
       * @return The zone (`x`/`y` = top-left corner); with no dead zone it has
       *         size 0 at the camera position.
       */
      Rectangle GetDeadZoneRect() const
      {
        const Rectangle view = GetRectCamera();
        const float     w    = view.w * m_deadZone.x;
        const float     h    = view.h * m_deadZone.y;
        return Rectangle{.x = m_position.x - w * 0.5f, .y = m_position.y - h * 0.5f, .w = w, .h = h};
      }

      /**
       * @brief Sets the position of the camera.
       *
       * @param[in] position New position: the point of the world at the
       *                     center of the view.
       */
      void SetPosition(const Vector2 &position) { m_position = position; ApplyClamp(); }

      /**
       * @brief Sets the position of the camera.
       *
       * @param[in] x New X coordinate.
       * @param[in] y New Y coordinate.
       */
      void SetPosition(float x, float y) { m_position.x = x; m_position.y = y; ApplyClamp(); }

      /**
       * @brief Returns the position of the camera.
       * @return The point of the world at the center of the view.
       */
      const Vector2& GetPosition() const { return m_position; }

      /**
       * @brief Moves the camera by an offset.
       *
       * @param[in] delta Offset to add to the position of the camera.
       */
      void Move(const Vector2 &delta) { m_position += delta; ApplyClamp(); }

      /**
       * @brief Sets the zoom of the camera.
       *
       * @param[in] zoom New zoom. 1.0 is the normal scale; values above 1.0
       *                 zoom in and values below 1.0 zoom out. It must be
       *                 greater than 0.
       */
      void SetZoom(float zoom) { m_zoom = zoom; ApplyClamp(); }

      /**
       * @brief Returns the zoom of the camera.
       * @return The current zoom. 1.0 is the normal scale.
       */
      float GetZoom() const { return m_zoom; }

      /**
       * @brief Sets the rotation of the camera.
       *
       * @param[in] radians New rotation, in radians.
       */
      void SetRotation(float radians) { m_rotation = radians; ApplyClamp(); }

      /**
       * @brief Returns the rotation of the camera.
       * @return The current rotation, in radians.
       */
      float GetRotation() const { return m_rotation; }

      /**
       * @brief Changes the size of the viewport.
       *
       * @param[in] width  New width, in pixels.
       * @param[in] height New height, in pixels.
       */
      void Resize(float width, float height) { m_viewportSize = {width, height}; ApplyClamp(); }

      /**
       * @brief Changes the size of the viewport.
       *
       * @param[in] size New size: { width, height }, in pixels.
       */
      void Resize(const Vector2& size) { m_viewportSize = size; ApplyClamp(); }

      /**
       * @brief Sets the rectangle of the world the view must stay inside.
       *
       * The rectangle is copied, and the current position is clamped at once.
       * See the class notes for when it is applied and what happens when the
       * view is larger than the rectangle.
       *
       * @param[in] rClamp Area of the world (`x`/`y` = top-left corner); an
       *                   empty one (`w` or `h` <= 0, e.g. `{}`) removes the clamp.
       */
      void SetClamp(const Rectangle& rClamp) { m_clamp = rClamp; ApplyClamp(); }

      /**
       * @brief Returns the clamp rectangle.
       * @return The rectangle given to SetClamp(); empty if there is no clamp.
       */
      const Rectangle& GetClamp() const { return m_clamp; }

      /**
       * @brief Tells whether the camera is clamped.
       * @return true if SetClamp() was given a non-empty rectangle.
       */
      bool HasClamp() const { return m_clamp.w > 0.0f && m_clamp.h > 0.0f; }

      /**
       * @brief Returns the size of the viewport.
       * @return The size of the viewport: { width, height }, in pixels.
       */
      const Vector2 &GetViewportSize() const { return m_viewportSize; }

      /**
       * @brief Returns the axis-aligned bounding box (AABB) of the visible area.
       *
       * The area is centered on the camera position and takes the zoom into
       * account (zoom > 1 shows less of the world). If the camera is rotated,
       * it is the AABB that contains the whole rotated view.
       *
       * @return The visible area of the world, as a usual Rectangle:
       *         `x`/`y` = top-left corner, `w`/`h` = width and height.
       */
      Rectangle GetRectCamera() const
      {
        // Half size of the view in world units (the view matrix scales by m_zoom).
        const float zoom  = m_zoom != 0.0f ? m_zoom : 1.0f;
        const float halfW = m_viewportSize.x * 0.5f / zoom;
        const float halfH = m_viewportSize.y * 0.5f / zoom;

        // AABB of the rotated view: project both half extents on each axis.
        const float c = std::abs(std::cos(m_rotation));
        const float s = std::abs(std::sin(m_rotation));
        const float extentX = halfW * c + halfH * s;
        const float extentY = halfW * s + halfH * c;

        return Rectangle{
          .x = m_position.x - extentX,
          .y = m_position.y - extentY,
          .w = extentX * 2.0f,
          .h = extentY * 2.0f
        };
      }

      /**
       * @brief Returns the view matrix of the camera.
       *
       * It is the inverse of the camera's transform (position, rotation and
       * zoom), so it moves the world into the camera's point of view.
       *
       * @return The view matrix.
       */
      glm::mat4 GetViewMatrix() const
      {
        glm::vec2 position = {m_position.x,m_position.y};
        glm::mat4 transform = glm::translate(glm::mat4(1.0f), glm::vec3(position, 0.0f));
        transform = glm::rotate(transform, m_rotation, glm::vec3(0.0f, 0.0f, 1.0f));
        transform = glm::scale(transform, glm::vec3(1.0f/m_zoom,1.0f/ m_zoom, 1.0f));
        return glm::inverse(transform);
      }

      /**
       * @brief Returns the projection matrix of the camera.
       *
       * Orthographic projection centered at the origin, in world units. The
       * Y axis points downwards.
       *
       * @return The projection matrix.
       */
      glm::mat4 GetProjectionMatrix() const
      {
        float halfW = m_viewportSize.x * 0.5f;
        float halfH = m_viewportSize.y * 0.5f;
        return glm::ortho(-halfW, halfW, halfH, -halfH, -1.0f, 1.0f);
      }

      /**
       * @brief Returns the combined view-projection matrix.
       *
       * @return projection * view. It transforms world coordinates to clip
       *         space, ready to be sent to a shader.
       */
      glm::mat4 GetViewProjectionMatrix() const
      {
        return GetProjectionMatrix() * GetViewMatrix();
      }

      /**
       * @brief Converts a screen position to world coordinates.
       *
       * The screen position is given in pixels with the origin at the top-left
       * corner. The viewport size is used as the size of the screen, so it
       * must match the size of the window (or render area).
       *
       * @param[in] screenPos Position on the screen, in pixels.
       * @return The corresponding position in the world.
       */
      Vector2 ScreenToWorld(const Vector2 &screenPos) const
      {
        glm::vec2 ndc = {(screenPos.x / m_viewportSize.x) * 2.0f - 1.0f, 1.0f - (screenPos.y / m_viewportSize.y) * 2.0f};
        glm::mat4 invVP = glm::inverse(GetViewProjectionMatrix());
        glm::vec4 worldPos = invVP * glm::vec4(ndc, 0.0f, 1.0f);
        glm::vec2 wPos = glm::vec2(worldPos);

        return {wPos.x,wPos.y};
      }

    private:
      /// @brief Moves the position so the visible area stays inside m_clamp, on
      ///        each axis where the view is smaller than it (no-op without a clamp).
      void ApplyClamp()
      {
        if (!HasClamp())
          return;
        const Rectangle view  = GetRectCamera();
        const float     halfW = view.w * 0.5f;
        const float     halfH = view.h * 0.5f;
        // A view as large as the clamp or larger has no valid range (min > max): left as is.
        if (view.w < m_clamp.w)
          m_position.x = std::clamp(m_position.x, m_clamp.x + halfW, m_clamp.x + m_clamp.w - halfW);
        if (view.h < m_clamp.h)
          m_position.y = std::clamp(m_position.y, m_clamp.y + halfH, m_clamp.y + m_clamp.h - halfH);
      }

      /// @brief Position of the camera: the point of the world at the center of the view.
      Vector2 m_position;

      /// @brief Size of the viewport: { width, height }, in pixels.
      Vector2 m_viewportSize;

      /// @brief Zoom factor. 1.0 is the normal scale.
      float m_zoom;

      /// @brief Rotation of the camera, in radians.
      float m_rotation;

      /// @brief Area of the world the view stays inside (SetClamp()); empty = no clamp.
      Rectangle m_clamp{0.0f, 0.0f, 0.0f, 0.0f};

      /// @brief Dead zone of Follow(), as fractions of the view (SetDeadZone()); {0, 0} = none.
      Vector2 m_deadZone{0.0f, 0.0f};

      /// @brief Name for the debug UI (SetName()).
      std::string m_name;
  };
}
