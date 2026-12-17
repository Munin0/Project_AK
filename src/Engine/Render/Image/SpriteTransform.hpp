// | -------------------------------
#pragma once
// | -------------------------------
#include <glm/ext/vector_float2.hpp>
// | -------------------------------
#include <array>
// | -------------------------------

namespace ENG
{
  /**
   * @brief How a sprite quad is rotated and mirrored when it is drawn.
   *
   * Passed to the Batch::DrawAtlasSprite() / Batch::DrawTexture() overloads.
   * The quad is first laid out as the axis-aligned rectangle (pos, size);
   * then it is mirrored (by swapping its UVs) and rotated around the pivot.
   * Built with designated initializers:
   * @code
   * b.DrawAtlasSprite(pos, size, layer, uvMin, uvMax, {.m_angle = 45.0f, .m_pivot = {0.5f, 0.5f}});
   * @endcode
   */
  struct SpriteTransform
  {
    float     m_angle = 0.0f;          ///< Rotation in degrees; positive turns clockwise (Y goes down).
    glm::vec2 m_pivot = {0.0f, 0.0f};  ///< Rotation center, normalized over the quad: {0,0} top-left, {0.5,0.5} center.
    bool      m_flipX = false;         ///< Mirror horizontally (swaps the U coordinates).
    bool      m_flipY = false;         ///< Mirror vertically (swaps the V coordinates).
  };

  /// The 4 corners of a quad, in the order the Batch pushes them:
  /// top-left, top-right, bottom-right, bottom-left (before rotating).
  using SpriteCorners = std::array<glm::vec2, 4>;

  /**
   * @brief Corners of the rectangle (pos, size) rotated by xf.m_angle around its pivot.
   *
   * Without rotation the corners are the plain rectangle (no sin/cos).
   * Mirroring does not move the corners (see ApplySpriteFlip()).
   *
   * @param[in] pos  Top-left corner of the unrotated quad.
   * @param[in] size Size of the quad: { width, height }.
   * @param[in] xf   Rotation and pivot.
   * @return The 4 corners, in SpriteCorners order.
   */
  SpriteCorners ComputeSpriteCorners(const glm::vec2& pos, const glm::vec2& size, const SpriteTransform& xf);

  /**
   * @brief Swaps the UV coordinates of a quad for the mirroring in xf.
   *
   * @param[in,out] uvMin UV of the top-left corner.
   * @param[in,out] uvMax UV of the bottom-right corner.
   * @param[in]     xf    m_flipX / m_flipY are read.
   */
  void ApplySpriteFlip(glm::vec2& uvMin, glm::vec2& uvMax, const SpriteTransform& xf);
}
