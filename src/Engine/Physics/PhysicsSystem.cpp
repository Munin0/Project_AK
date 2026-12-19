// | -------------------------------
#include "PhysicsSystem.hpp"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Events/EventQueue.hpp"
#include "Engine/Map/CollisionGrid.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Physics/PhysicsEvents.hpp"
#include "Engine/Render/RenderSpace.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include "glm/ext/vector_float2.hpp"
// | -------------------------------
#include <algorithm>
#include <cmath>
#include <cstdint>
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

  /// Result of MoveBox(): what the box hit on the way.
  struct BoxMove
  {
    ENG::MoveContacts m_contacts;
    bool              m_hitX = false;
    bool              m_hitY = false;
  };

  /**
   * @brief Moves the IBoundingBox of @p obj by @p delta against the grid, one axis at a time.
   *
   * Writes the new object position. Without a box or with an empty grid it just moves.
   *
   * @param[in,out] obj   Object to move.
   * @param[in]     delta Displacement (world units).
   * @param[in]     grid  Collision of the map.
   * @return What the box touched and which axes were stopped.
   */
  BoxMove MoveBox(ENG::Object& obj, const ENG::Vector2& delta, const ENG::CollisionGrid& grid)
  {
    BoxMove out;

    const auto* box      = obj.GetComponent<ENG::IBoundingBox>();
    const glm::vec2 cell = grid.GetCellSize();
    if (!box || grid.GetWidth() <= 0 || grid.GetHeight() <= 0 || cell.x <= 0.0f || cell.y <= 0.0f)
    {
      obj.SetPosition(obj.GetPosition() + delta);   // nothing to collide with
      return out;
    }

    const ENG::Vector2 size  = box->GetSize();
    const ENG::Vector2 start = box->GetPosition();
    float x = start.x;
    float y = start.y;

    // Steps of at most half a cell: each one can only enter the leading row / column.
    const float cells = std::max(std::abs(delta.x) / (cell.x * 0.5f), std::abs(delta.y) / (cell.y * 0.5f));
    const int   steps = std::max(1, static_cast<int>(std::ceil(cells)));
    const float sx    = delta.x / static_cast<float>(steps);
    const float sy    = delta.y / static_cast<float>(steps);

    for (int i = 0; i < steps && !(out.m_hitX && out.m_hitY); ++i)
    {
      // | X first, so a body falling along a wall still falls.
      if (!out.m_hitX && sx != 0.0f)
      {
        x += sx;
        if (AnySolid(grid, x, y, size.x, size.y))
        {
          if (sx > 0.0f)
          {
            const int col = static_cast<int>(std::floor(grid.WorldToGrid({x + size.x - EDGE_EPS, y}).x));
            x = grid.GridToWorld(static_cast<float>(col), 0.0f).x - size.x;   // left side of that column
            out.m_contacts.m_wallR = true;
          }
          else
          {
            const int col = static_cast<int>(std::floor(grid.WorldToGrid({x, y}).x));
            x = grid.GridToWorld(static_cast<float>(col + 1), 0.0f).x;        // right side of that column
            out.m_contacts.m_wallL = true;
          }
          out.m_hitX = true;
        }
      }

      // | Then Y, with X already resolved.
      if (!out.m_hitY && sy != 0.0f)
      {
        y += sy;
        if (AnySolid(grid, x, y, size.x, size.y))
        {
          if (sy > 0.0f)
          {
            const int row = static_cast<int>(std::floor(grid.WorldToGrid({x, y + size.y - EDGE_EPS}).y));
            y = grid.GridToWorld(0.0f, static_cast<float>(row)).y - size.y;   // land on top of that row
            out.m_contacts.m_ground = true;
          }
          else
          {
            const int row = static_cast<int>(std::floor(grid.WorldToGrid({x, y}).y));
            y = grid.GridToWorld(0.0f, static_cast<float>(row + 1)).y;        // head under that row
            out.m_contacts.m_ceiling = true;
          }
          out.m_hitY = true;
        }
      }
    }

    // The box is the object position + its offset.
    obj.SetPosition(ENG::Vector2{x, y} - box->GetOffset());
    return out;
  }

  /**
   * @brief Moves a body by v * dt against the grid (MoveBox) and bounces the axes that hit.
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
    BoxMove move = MoveBox(obj, v * dt, grid);
    if (move.m_hitX) v.x = Bounce(v.x, rebound);
    if (move.m_hitY) v.y = Bounce(v.y, rebound);

    // Also on the ground when standing still: something solid right under the feet.
    if (const auto* box = obj.GetComponent<ENG::IBoundingBox>(); box && v.y >= 0.0f)
    {
      const ENG::Vector2 p = box->GetPosition();
      if (grid.GetWidth() > 0 && grid.GetHeight() > 0 && AnySolid(grid, p.x, p.y + box->GetSize().y, box->GetSize().x, 0.5f))
        move.m_contacts.m_ground = true;
    }
    return move.m_contacts;
  }

  /// Moves @p value towards 0 by at most @p amount.
  float Brake(float value, float amount)
  {
    if (value > 0.0f) return std::max(value - amount, 0.0f);
    if (value < 0.0f) return std::min(value + amount, 0.0f);
    return 0.0f;
  }

  /// Adds the flags of @p add to @p into.
  void MergeContacts(ENG::MoveContacts& into, const ENG::MoveContacts& add)
  {
    into.m_ground  = into.m_ground  || add.m_ground;
    into.m_ceiling = into.m_ceiling || add.m_ceiling;
    into.m_wallL   = into.m_wallL   || add.m_wallL;
    into.m_wallR   = into.m_wallR   || add.m_wallR;
  }

  bool IsDynamic(const ENG::IRigidBody* rb)
  {
    return rb && rb->GetBodyType() == ENG::BodyType::Dynamic;
  }

  float MassOf(const ENG::IRigidBody& rb)
  {
    return rb.GetMass() > 0.0f ? rb.GetMass() : 1.0f;
  }

  float Axis(const ENG::Vector2& v, int axis) { return axis == 0 ? v.x : v.y; }
  void  SetAxis(ENG::Vector2& v, int axis, float value) { (axis == 0 ? v.x : v.y) = value; }

  /// Overlap of two boxes on each axis (negative = gap).
  ENG::Vector2 Overlap(const ENG::IBoundingBox& a, const ENG::IBoundingBox& b)
  {
    const ENG::Vector2 ap = a.GetPosition(), as = a.GetSize();
    const ENG::Vector2 bp = b.GetPosition(), bs = b.GetSize();
    return {std::min(ap.x + as.x, bp.x + bs.x) - std::max(ap.x, bp.x),
            std::min(ap.y + as.y, bp.y + bs.y) - std::max(ap.y, bp.y)};
  }

  enum class PairKind : uint8_t { None, Solid, Trigger };
}

namespace ENG
{
  void PhysicsWorld::Step(ObjectPool& pool, const CollisionGrid& grid, float dt)
  {
    // | 1. Movement of every body against the map.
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
          // Moved by code through its velocity: no gravity, no map collision.
          obj->SetPosition(obj->GetPosition() + rb->GetVelocity() * dt);
          rb->SetContacts({});
          break;

        case BodyType::Dynamic:
        {
          const bool wasOnGround = rb->GetMoveContacts().m_ground;
          const float mass = MassOf(*rb);
          Vector2 v = rb->GetVelocity();
          v += rb->GetForce() / mass * dt;              // forces (F = m * a)
          v.y += rb->GetGravity() * dt;                 // gravity (Y grows downwards)
          v *= 1.0f / (1.0f + rb->GetDrag() * dt);      // drag
          if (wasOnGround)
            v.x = Brake(v.x, rb->GetFriction() * dt);   // ground friction
          rb->SetContacts(MoveAndCollide(*obj, v, grid, rb->GetRebound(), dt));
          rb->SetForce({0.0f, 0.0f});                   // a force lasts one step
          rb->SetVelocity(v);
          break;
        }
      }
    }

    // | 2-3. Bodies vs bodies and triggers. The last pass also records the contacts.
    m_prevContacts.swap(m_contacts);
    m_contacts.clear();
    BuildProxies(pool);
    for (int pass = 0; pass < SOLVER_ITERATIONS; ++pass)
      SolvePass(grid, pass == SOLVER_ITERATIONS - 1);

    // | 4. Enter / Exit events.
    PublishChanges(pool);
  }

  void PhysicsWorld::Clear(void)
  {
    m_proxies.clear();
    m_contacts.clear();
    m_prevContacts.clear();
  }

  bool PhysicsWorld::IsTouching(ObjectID a, ObjectID b) const
  {
    const ObjectID lo = std::min(a, b);
    const ObjectID hi = std::max(a, b);
    return std::any_of(m_contacts.begin(), m_contacts.end(),
                       [lo, hi](const Contact& c) { return c.m_lo == lo && c.m_hi == hi; });
  }

  void PhysicsWorld::BuildProxies(ObjectPool& pool)
  {
    m_proxies.clear();
    for (ObjectID id : pool.GetAllIDs())
    {
      Object* obj = pool.Get(id);
      if (!obj || obj->GetRenderSpace() != RenderSpace::World)
        continue;
      auto* box = obj->GetComponent<IBoundingBox>();
      auto* rb  = obj->GetComponent<IRigidBody>();
      // A solid box takes part only with a body; a trigger always.
      if (!box || (!rb && !box->IsTrigger()))
        continue;
      m_proxies.push_back({id, obj, box, rb, 0.0f, 0.0f});
    }
  }

  void PhysicsWorld::SolvePass(const CollisionGrid& grid, bool record)
  {
    // Sweep and prune on X: sorted by the left edge, a box is only tested against the
    // next ones while they start before it ends.
    for (Proxy& p : m_proxies)
    {
      p.m_minX = p.m_box->GetPosition().x;
      p.m_maxX = p.m_minX + p.m_box->GetSize().x;
    }
    std::sort(m_proxies.begin(), m_proxies.end(),
              [](const Proxy& a, const Proxy& b) { return a.m_minX < b.m_minX; });

    const std::size_t count = m_proxies.size();
    for (std::size_t i = 0; i < count; ++i)
    {
      for (std::size_t j = i + 1; j < count && m_proxies[j].m_minX <= m_proxies[i].m_maxX + CONTACT_SLOP; ++j)
      {
        Proxy& a = m_proxies[i];
        Proxy& b = m_proxies[j];
        if (!a.m_box->CanCollideWith(*b.m_box))
          continue;

        // | What kind of pair it is.
        const bool ta = a.m_box->IsTrigger();
        const bool tb = b.m_box->IsTrigger();
        PairKind kind = PairKind::None;
        if (ta != tb)
          kind = (ta ? b.m_rb : a.m_rb) ? PairKind::Trigger : PairKind::None;   // the solid side needs a body
        else if (!ta && (IsDynamic(a.m_rb) || IsDynamic(b.m_rb)))
          kind = PairKind::Solid;
        if (kind == PairKind::None)
          continue;

        Vector2 o = Overlap(*a.m_box, *b.m_box);
        const ObjectID lo = std::min(a.m_id, b.m_id);
        const ObjectID hi = std::max(a.m_id, b.m_id);

        if (kind == PairKind::Trigger)
        {
          if (record && o.x > 0.0f && o.y > 0.0f)
            m_contacts.push_back({lo, hi, true, ta ? a.m_id : b.m_id, {0.0f, 0.0f}});
          continue;
        }

        // | Solid: push apart along the axis of least penetration.
        if (o.x > 0.0f && o.y > 0.0f)
        {
          const int axis = o.x < o.y ? 0 : 1;
          ResolvePair(a, b, axis, axis == 0 ? o.x : o.y, grid);
          o = Overlap(*a.m_box, *b.m_box);
        }
        if (record && o.x >= -CONTACT_SLOP && o.y >= -CONTACT_SLOP)
        {
          const int   axis = o.x < o.y ? 0 : 1;
          const float side = Axis(b.m_box->GetCenter(), axis) >= Axis(a.m_box->GetCenter(), axis) ? 1.0f : -1.0f;
          Vector2 normal{0.0f, 0.0f};
          SetAxis(normal, axis, a.m_id == lo ? side : -side);   // from lo towards hi
          m_contacts.push_back({lo, hi, false, NULL_ID, normal});
        }
      }
    }
  }

  void PhysicsWorld::ResolvePair(Proxy& a, Proxy& b, int axis, float penetration, const CollisionGrid& grid)
  {
    const bool dynA = IsDynamic(a.m_rb);
    const bool dynB = IsDynamic(b.m_rb);
    const float massA = MassOf(*a.m_rb);
    const float massB = MassOf(*b.m_rb);
    const float invA  = dynA ? 1.0f / massA : 0.0f;   // Static / Kinematic never give way
    const float invB  = dynB ? 1.0f / massB : 0.0f;
    if (invA + invB <= 0.0f)
      return;

    // +1 when b is after a on the axis: a goes back (-side), b forward (+side).
    const float side = Axis(b.m_box->GetCenter(), axis) >= Axis(a.m_box->GetCenter(), axis) ? 1.0f : -1.0f;

    // Moves a body along the axis against the map; returns how far it really went.
    auto push = [&grid, axis](Proxy& p, float amount) -> float
    {
      const float before = Axis(p.m_box->GetPosition(), axis);
      Vector2 delta{0.0f, 0.0f};
      SetAxis(delta, axis, amount);
      const BoxMove move = MoveBox(*p.m_obj, delta, grid);
      MoveContacts c = p.m_rb->GetMoveContacts();
      MergeContacts(c, move.m_contacts);
      p.m_rb->SetContacts(c);
      return std::abs(Axis(p.m_box->GetPosition(), axis) - before);
    };

    // | Positions: split by inverse mass; what the map blocks goes to the other body.
    float shareA = penetration * invA / (invA + invB);
    float shareB = penetration - shareA;
    if (dynA)
      shareB += shareA - push(a, -side * shareA);
    if (dynB)
    {
      const float rest = shareB - push(b, side * shareB);
      if (dynA && rest > 0.0f)
        push(a, -side * rest);
    }

    // | Velocities: bodies moving into each other keep a common speed on the axis.
    Vector2 va = a.m_rb->GetVelocity();
    Vector2 vb = b.m_rb->GetVelocity();
    const float ak = Axis(va, axis);
    const float bk = Axis(vb, axis);
    if ((ak - bk) * side > 0.0f)   // approaching
    {
      if (dynA && dynB)
      {
        const float common = (massA * ak + massB * bk) / (massA + massB);
        SetAxis(va, axis, common);
        SetAxis(vb, axis, common);
      }
      else if (dynA)
        SetAxis(va, axis, bk);
      else
        SetAxis(vb, axis, ak);
      if (dynA) a.m_rb->SetVelocity(va);
      if (dynB) b.m_rb->SetVelocity(vb);
    }

    // | Contacts: standing on a body counts as ground.
    auto mark = [](Proxy& p, bool dyn, bool ground, bool ceiling, bool wallL, bool wallR)
    {
      if (!dyn)
        return;
      MoveContacts c = p.m_rb->GetMoveContacts();
      MergeContacts(c, {ground, ceiling, wallL, wallR});
      p.m_rb->SetContacts(c);
    };
    const bool bAfter = side > 0.0f;   // b below (Y) / to the right (X) of a
    if (axis == 1)
    {
      mark(a, dynA, bAfter, !bAfter, false, false);
      mark(b, dynB, !bAfter, bAfter, false, false);
    }
    else
    {
      mark(a, dynA, false, false, !bAfter, bAfter);
      mark(b, dynB, false, false, bAfter, !bAfter);
    }
  }

  void PhysicsWorld::PublishChanges(ObjectPool& pool)
  {
    auto less = [](const Contact& x, const Contact& y)
    {
      if (x.m_lo != y.m_lo) return x.m_lo < y.m_lo;
      if (x.m_hi != y.m_hi) return x.m_hi < y.m_hi;
      return x.m_trigger < y.m_trigger;
    };
    std::sort(m_contacts.begin(), m_contacts.end(), less);

    EventQueue* events = pool.GetEventQueue();
    if (!events)
      return;

    // Exits first (contacts of the last step that are gone), then Enters.
    for (const Contact& c : m_prevContacts)
    {
      if (std::binary_search(m_contacts.begin(), m_contacts.end(), c, less))
        continue;
      if (c.m_trigger)
        events->Publish(TriggerExit{c.m_triggerId, c.m_triggerId == c.m_lo ? c.m_hi : c.m_lo});
      else
        events->Publish(CollisionExit{c.m_lo, c.m_hi});
    }
    for (const Contact& c : m_contacts)
    {
      if (std::binary_search(m_prevContacts.begin(), m_prevContacts.end(), c, less))
        continue;
      if (c.m_trigger)
        events->Publish(TriggerEnter{c.m_triggerId, c.m_triggerId == c.m_lo ? c.m_hi : c.m_lo});
      else
        events->Publish(CollisionEnter{c.m_lo, c.m_hi, c.m_normal});
    }
  }
}
