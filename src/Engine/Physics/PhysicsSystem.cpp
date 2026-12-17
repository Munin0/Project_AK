// | -------------------------------
#include "PhysicsSystem.hpp"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Map/CollisionGrid.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include "glm/ext/vector_float2.hpp"
// | -------------------------------
#include <algorithm>
#include <cmath>
// | -------------------------------

namespace
{
  /// Keeps the far edge of a box just inside its last cell, so a box that ends
  /// exactly on a cell border does not count that next cell.
  constexpr float EDGE_EPS = 0.001f;

  /// A bounce slower than this (world units per second) stops instead, so a body
  /// with rebound does not jitter forever on the floor.
  constexpr float MIN_BOUNCE_SPEED = 20.0f;

  /// Whether the rectangle (x, y, w, h) overlaps any solid cell of the grid.
  bool AnySolid(const ENG::CollisionGrid& grid, float x, float y, float w, float h)
  {
    const ENG::Vector2 a = grid.WorldToGrid({x, y});
    const ENG::Vector2 b = grid.WorldToGrid({x + w - EDGE_EPS, y + h - EDGE_EPS});
    for (int row = static_cast<int>(std::floor(a.y)); row <= static_cast<int>(std::floor(b.y)); ++row)
      for (int col = static_cast<int>(std::floor(a.x)); col <= static_cast<int>(std::floor(b.x)); ++col)
        if (grid.IsSolid(col, row))
          return true;
    return false;
  }

  /// Velocity of an axis after hitting something: reversed and scaled by @p rebound
  /// (0 = stop, 1 = same speed), or 0 when the bounce would be too slow.
  float Bounce(float velocity, float rebound)
  {
    const float out = -velocity * std::clamp(rebound, 0.0f, 1.0f);
    return std::abs(out) < MIN_BOUNCE_SPEED ? 0.0f : out;
  }

  /**
   * @brief Moves the IBoundingBox of @p obj by v * dt against the grid, one axis at a time.
   *
   * Writes the new object position, and in @p v bounces (or zeroes) each axis that hit.
   *
   * @param[in,out] obj     Object to move.
   * @param[in,out] v       Velocity of the body.
   * @param[in]     grid    Collision of the map.
   * @param[in]     rebound Bounce of the body (IRigidBody::GetRebound()).
   * @param[in]     dt      Fixed delta time.
   * @return What the box touched.
   */
  ENG::MoveContacts MoveAndCollide(ENG::Object& obj, ENG::Vector2& v, const ENG::CollisionGrid& grid, float rebound, float dt)
  {
    ENG::MoveContacts contacts;

    const auto* box      = obj.GetComponent<ENG::IBoundingBox>();
    const glm::vec2 cell = grid.GetCellSize();
    if (!box || grid.GetWidth() <= 0 || grid.GetHeight() <= 0 || cell.x <= 0.0f || cell.y <= 0.0f)
    {
      obj.SetPosition(obj.GetPosition() + v * dt);   // nothing to collide with
      return contacts;
    }

    const ENG::Vector2 size  = box->GetSize();
    const ENG::Vector2 start = box->GetPosition();
    float x = start.x;
    float y = start.y;

    // Steps of at most half a cell: each one can only enter the leading row / column.
    const float dx    = v.x * dt;
    const float dy    = v.y * dt;
    const float cells = std::max(std::abs(dx) / (cell.x * 0.5f), std::abs(dy) / (cell.y * 0.5f));
    const int   steps = std::max(1, static_cast<int>(std::ceil(cells)));
    const float sx    = dx / static_cast<float>(steps);
    const float sy    = dy / static_cast<float>(steps);

    bool hitX = false;
    bool hitY = false;
    for (int i = 0; i < steps && !(hitX && hitY); ++i)
    {
      // | X first, so a body falling along a wall still falls.
      if (!hitX && sx != 0.0f)
      {
        x += sx;
        if (AnySolid(grid, x, y, size.x, size.y))
        {
          if (sx > 0.0f)
          {
            const int col = static_cast<int>(std::floor(grid.WorldToGrid({x + size.x - EDGE_EPS, y}).x));
            x = grid.GridToWorld(static_cast<float>(col), 0.0f).x - size.x;   // left side of that column
            contacts.m_wallR = true;
          }
          else
          {
            const int col = static_cast<int>(std::floor(grid.WorldToGrid({x, y}).x));
            x = grid.GridToWorld(static_cast<float>(col + 1), 0.0f).x;        // right side of that column
            contacts.m_wallL = true;
          }
          hitX = true;
        }
      }

      // | Then Y, with X already resolved.
      if (!hitY && sy != 0.0f)
      {
        y += sy;
        if (AnySolid(grid, x, y, size.x, size.y))
        {
          if (sy > 0.0f)
          {
            const int row = static_cast<int>(std::floor(grid.WorldToGrid({x, y + size.y - EDGE_EPS}).y));
            y = grid.GridToWorld(0.0f, static_cast<float>(row)).y - size.y;   // land on top of that row
            contacts.m_ground = true;
          }
          else
          {
            const int row = static_cast<int>(std::floor(grid.WorldToGrid({x, y}).y));
            y = grid.GridToWorld(0.0f, static_cast<float>(row + 1)).y;        // head under that row
            contacts.m_ceiling = true;
          }
          hitY = true;
        }
      }
    }

    if (hitX) v.x = Bounce(v.x, rebound);
    if (hitY) v.y = Bounce(v.y, rebound);

    // Also on the ground when standing still: something solid right under the feet.
    if (v.y >= 0.0f && AnySolid(grid, x, y + size.y, size.x, 0.5f))
      contacts.m_ground = true;

    // The box is the object position + its offset.
    obj.SetPosition(ENG::Vector2{x, y} - box->GetOffset());
    return contacts;
  }
}

namespace ENG
{
  void StepPhysics(ObjectPool& pool, const CollisionGrid& grid, float dt)
  {
    for (ObjectID id : pool.GetAllIDs())
    {
      Object* obj = pool.Get(id);   // nullptr if removed (deferred until PushObjects)
      auto* rb    = obj ? obj->GetComponent<IRigidBody>() : nullptr;
      if (!rb)
        continue;

      switch (rb->GetBodyType())
      {
        case BodyType::Static:
          // Never moves.
          rb->SetContacts({});
          break;

        case BodyType::Kinematic:
          // Moved by code through its velocity: no gravity, no collision.
          obj->SetPosition(obj->GetPosition() + rb->GetVelocity() * dt);
          rb->SetContacts({});
          break;

        case BodyType::Dynamic:
        {
          const float mass = rb->GetMass() > 0.0f ? rb->GetMass() : 1.0f;
          Vector2 v = rb->GetVelocity();
          v += rb->GetForce() / mass * dt;              // forces (F = m * a)
          v.y += rb->GetGravity() * dt;                 // gravity (Y grows downwards)
          v *= 1.0f / (1.0f + rb->GetDrag() * dt);      // drag
          rb->SetContacts(MoveAndCollide(*obj, v, grid, rb->GetRebound(), dt));
          rb->SetForce({0.0f, 0.0f});                   // a force lasts one step
          rb->SetVelocity(v);
          break;
        }
      }
    }
  }
}
