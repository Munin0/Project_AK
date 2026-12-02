// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Map/CollisionGrid.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------

namespace ENG
{
  /**
   * @brief Checks whether an object collides with the solid cells of a map.
   *
   * Samples the footprint (the lower part of the sprite, or of the bounding
   * box if there is no sprite) of @p object against the solid cells of
   * @p grid. Works for orthogonal and isometric grids.
   *
   * The resolution moves the object back towards
   * ITransform::m_prevPosition, so move it with Object::SetPosition(x, y)
   * (which stores the previous position) before calling this.
   *
   * @param[in,out] object     Object to test. If @p resolution is true and a
   *                           collision is found, it is moved back to its
   *                           previous position.
   * @param[in]     grid       Collision grid to test against.
   * @param[in]     resolution true to resolve the collision, false to only
   *                           detect it.
   * @return true if the object collides with an occupied cell, false
   *         otherwise.
   */
  [[maybe_unused]] bool CollisionObjectGrid(Object& object, const CollisionGrid& grid, bool resolution);

  /**
   * @brief Checks whether two bounding boxes overlap.
   *
   * AABB stands for axis-aligned bounding box. Uses the boxes' own position
   * (object position + offset, see IBoundingBox::Update), so keep them in
   * sync by moving objects with Object::SetPosition. Only detects the
   * collision: it does not modify the boxes. To resolve it, the caller moves
   * the object (e.g. back to ITransform::m_prevPosition with SetPosition).
   *
   * @param[in] source First bounding box.
   * @param[in] target Second bounding box.
   * @return true if the bounding boxes overlap, false otherwise.
   */
  [[maybe_unused]] bool CollisionAABB(const IBoundingBox& source, const IBoundingBox& target);

/**
   * @brief Checks whether two rectangle's overlap.
   *
   * Only detects the collision: it does not modify the rects.
   *
   * @param[in] source First rectangle.
   * @param[in] target Second rectangle.
   * @return true if the rectangle's overlap, false otherwise.
   */
  [[maybe_unused]] bool CollisionAABB(const Rectangle& a, const Rectangle& b);

  /**
   * @brief Checks whether a point is inside a rectangle.
   *
   * @param[in] point Point to test.
   * @param[in] rect  Rectangle: position { x, y } and size { w, h }.
   * @return true if the point is inside the rectangle, false otherwise.
   */
  [[maybe_unused]] bool CollisionPointRect(const Vector2& point, const Rectangle& rect);

  /**
   * @brief Checks whether two circles overlap.
   *
   * @param[in] a First circle.
   * @param[in] b Second circle.
   * @return true if the circles overlap, false otherwise.
   */
  [[maybe_unused]] bool CollisionCircle(const Circle& a, const Circle& b);

  /**
   * @brief Checks a circle against the solid cells of a CollisionGrid.
   *
   * The circle is the ICircleBox center (world coordinates) and radius; the
   * ICircleBox is not moved by Object::SetPosition, so the caller keeps it up
   * to date. Works with orthogonal and isometric grids (each cell is tested
   * with its real shape: rectangle or diamond). Cells outside the grid count
   * as solid, like CollisionGrid::IsSolid(). Only touching is not a collision.
   *
   * @param[in] grid      Collision grid of the map.
   * @param[in] circleBox Circle to test.
   * @return true if the circle overlaps at least one solid cell.
   */
  [[maybe_unused]] bool CollisionTileToCircle(const CollisionGrid& grid, const ICircleBox& circleBox);

  /**
   * @brief Same test, and also computes how to push the circle out of the walls.
   *
   * @p push is the displacement that separates the circle from every solid
   * cell it overlaps (cells are resolved one after another, so corners and
   * corridors work). It is {0, 0} when there is no collision. Nothing is
   * moved: add @p push to the object position and to the ICircleBox center.
   *
   * @code
   * ENG::Vector2 push;
   * if (ENG::CollisionTileToCircle(m_map.GetCollision(), *circle, push))
   * {
   *   player->SetPosition(player->GetPosition() + push);
   *   circle->Update(circle->GetPosition() + push);
   * }
   * @endcode
   *
   * @param[in]  grid      Collision grid of the map.
   * @param[in]  circleBox Circle to test.
   * @param[out] push      Displacement that resolves the collision.
   * @return true if the circle overlapped at least one solid cell.
   */
  [[maybe_unused]] bool CollisionTileToCircle(const CollisionGrid& grid, const ICircleBox& circleBox, Vector2& push);

  [[maybe_unused]] bool CollisionRectTriangle(const ENG::Rectangle& rect, const ENG::Triangle& triangle);

}
