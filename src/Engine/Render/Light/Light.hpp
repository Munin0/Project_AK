// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------

namespace ENG
{
  /**
   * @brief A 2D light: a round one (a lamp, a fire) or a cone (a torch, a headlight).
   *
   * Only data, in world units like everything the camera shows. It lights nothing by
   * itself: give it to an ENG::Lighting, or put it on an object with ENG::ILight.
   * @code
   * const ENG::Light lamp{.m_position = {200, 80}, .m_radius = 160, .m_color = {1.0f, 0.85f, 0.6f}};
   * const ENG::Light torch{.m_position = hand, .m_radius = 300, .m_angle = 90, .m_cone = 50};
   * @endcode
   */
  struct Light
  {
    Vector2 m_position{0.0f, 0.0f};   ///< Center, or tip of the cone.
    float   m_radius    = 100.0f;     ///< Where the light ends.
    Color   m_color{};                ///< Its alpha is not used.
    float   m_intensity = 1.0f;       ///< Multiplies the color: 1 shows what it lights as it was drawn.
    float   m_falloff   = 2.0f;       ///< How soon it gets weaker: less than 1 = almost flat, 4 = only the middle.
    float   m_angle     = 0.0f;       ///< Where the cone looks, in degrees clockwise (0 = right, 90 = down).
    float   m_cone      = 360.0f;     ///< Opening of the cone, in degrees. 360 = all around.
    float   m_softness  = 0.3f;       ///< Part of the cone that fades out at its sides, from 0 to 1.
    float   m_glow      = 0.0f;       ///< Part of the light that is seen in the air, also over black.

    /**
     * @brief How much of the light gets to a point, from 0 (nothing) to 1 (its center).
     *
     * The same formula as shaders/gl/light.fs, without the color and the intensity.
     */
    float GetStrength(const Vector2& point) const;

    /// @brief Whether it can light something inside a rectangle.
    bool Touches(const Rectangle& rect) const;
  };
}
