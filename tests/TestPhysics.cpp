// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Events/EventQueue.hpp"
#include "Engine/Map/CollisionGrid.hpp"
#include "Engine/Map/MapData.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Physics/PhysicsEvents.hpp"
#include "Engine/Physics/PhysicsSystem.hpp"
// | -------------------------------
#include <memory>
// | -------------------------------

using namespace ENG;

namespace
{
  /// @brief A 40x10 map of 16 px cells: floor on row 9 (top at y=144), one wall cell at
  ///        x 480..496 / y 128..144, plus counters of the physics events.
  struct World
  {
    EventQueue    ev;
    ObjectPool    pool;
    CollisionGrid grid;
    PhysicsWorld  phys;
    int           tEnter = 0, tExit = 0, cEnter = 0, cExit = 0;
    Vector2       lastNormal{0, 0};
    Subscription  s1, s2, s3, s4;

    World()
    {
      pool.SetEventQueue(&ev);
      MapData m;
      m.m_tileSize = {16, 16};
      m.m_width    = 40;
      m.m_height   = 10;
      grid = CollisionGrid(m);
      for (int c = 0; c < 40; ++c)
        grid.SetSolid(c, 9, true);
      grid.SetSolid(30, 8, true);
      s1 = ev.Subscribe<TriggerEnter>([this](const TriggerEnter&) { ++tEnter; });
      s2 = ev.Subscribe<TriggerExit>([this](const TriggerExit&) { ++tExit; });
      s3 = ev.Subscribe<CollisionEnter>([this](const CollisionEnter& e) { ++cEnter; lastNormal = e.m_normal; });
      s4 = ev.Subscribe<CollisionExit>([this](const CollisionExit&) { ++cExit; });
    }

    ObjectID Body(Vector2 pos, Vector2 size, BodyType t, float mass = 1, float gravity = 900, bool trigger = false)
    {
      const ObjectID id = pool.Add(std::make_unique<Object>("o"));
      Object* o = pool.Get(id);
      o->AddComponent<IBoundingBox>(size, trigger);
      auto& rb = o->AddComponent<IRigidBody>();
      rb.SetBodyType(t);
      rb.SetMass(mass);
      rb.SetGravity(gravity);
      o->SetPosition(pos);
      return id;
    }

    /// @brief @p n fixed steps; @p drive (if any) gets horizontal speed @p vx each step.
    void Steps(int n, ObjectID drive = NULL_ID, float vx = 0)
    {
      for (int i = 0; i < n; ++i)
      {
        pool.PushObjects();
        if (drive)
        {
          auto* rb = pool.Get(drive)->GetComponent<IRigidBody>();
          Vector2 v = rb->GetVelocity();
          v.x = vx;
          rb->SetVelocity(v);
        }
        phys.Step(pool, grid, 1.0f / 60.0f);
        ev.Dispatch();
      }
    }

    Object*     O(ObjectID id) { return pool.Get(id); }
    IRigidBody* RB(ObjectID id) { return pool.Get(id)->GetComponent<IRigidBody>(); }
  };
}

TEST_CASE("Physics: a box falls on a static body and rests")
{
  World w;
  const ObjectID plat = w.Body({100, 112}, {32, 32}, BodyType::Static, 1, 0);   // top at 112
  const ObjectID box  = w.Body({108, 50}, {16, 16}, BodyType::Dynamic);
  w.Steps(120);
  CHECK(w.O(box)->GetPosition().y == doctest::Approx(96.0f).epsilon(0.01));
  CHECK(w.RB(box)->GetMoveContacts().m_ground);
  CHECK(w.cEnter == 1);
  CHECK(w.cExit == 0);
  CHECK(w.lastNormal.y == doctest::Approx(-1.0f));
  CHECK(w.phys.IsTouching(plat, box));
}

TEST_CASE("Physics: mass decides how far a push goes")
{
  float moved[2];
  const float masses[2] = {1, 4};
  for (int k = 0; k < 2; ++k)
  {
    World w;
    const ObjectID player = w.Body({100, 130}, {12, 14}, BodyType::Dynamic);
    const ObjectID crate  = w.Body({120, 128}, {16, 16}, BodyType::Dynamic, masses[k]);
    w.RB(crate)->SetFriction(900);
    w.Steps(10);
    const float start = w.O(crate)->GetPosition().x;
    w.Steps(60, player, 140);
    moved[k] = w.O(crate)->GetPosition().x - start;
    CHECK(w.O(player)->GetPosition().x + 12 <= w.O(crate)->GetPosition().x + 0.05f);   // no overlap
    CHECK(w.cEnter == 1);
  }
  CHECK(moved[0] > 30.0f);
  CHECK(moved[1] > 1.0f);
  CHECK(moved[1] < moved[0] * 0.8f);
}

TEST_CASE("Physics: the map blocks a pushed crate")
{
  World w;
  const ObjectID player = w.Body({440, 130}, {12, 14}, BodyType::Dynamic);
  const ObjectID crate  = w.Body({460, 128}, {16, 16}, BodyType::Dynamic);
  w.Steps(120, player, 140);
  CHECK(w.O(crate)->GetPosition().x <= 464.01f);   // wall at 480
  CHECK(w.O(player)->GetPosition().x + 12 <= w.O(crate)->GetPosition().x + 0.05f);
}

TEST_CASE("Physics: triggers report enter and exit and never push")
{
  World w;
  w.Body({200, 128}, {10, 10}, BodyType::Static, 1, 0, true);
  const ObjectID player = w.Body({150, 130}, {12, 14}, BodyType::Dynamic);
  w.Steps(10);
  w.Steps(60, player, 120);   // walks through it
  CHECK(w.tEnter == 1);
  CHECK(w.tExit == 1);
  CHECK(w.O(player)->GetPosition().x > 215);
}

TEST_CASE("Physics: removing a trigger publishes its exit")
{
  World w;
  const ObjectID zone = w.pool.Add(std::make_unique<Object>("zone"));
  w.O(zone)->AddComponent<IBoundingBox>(Vector2{40, 40}, true);
  w.O(zone)->SetPosition({90, 100});
  w.Body({100, 130}, {12, 14}, BodyType::Dynamic);
  w.Steps(5);
  CHECK(w.tEnter == 1);
  w.pool.Remove(zone);
  w.Steps(2);
  CHECK(w.tExit == 1);
}

TEST_CASE("Physics: category / mask filters")
{
  World w;
  w.Body({100, 112}, {32, 32}, BodyType::Static, 1, 0);
  const ObjectID box = w.Body({108, 50}, {16, 16}, BodyType::Dynamic);
  w.O(box)->GetComponent<IBoundingBox>()->SetMask(0x2);
  w.Steps(120);
  CHECK(w.O(box)->GetPosition().y == doctest::Approx(128.0f).epsilon(0.01));   // on the map floor
  CHECK(w.cEnter == 0);
}

TEST_CASE("Physics: a stack settles and stays quiet")
{
  World w;
  const ObjectID a = w.Body({100, 128}, {16, 16}, BodyType::Dynamic);
  const ObjectID b = w.Body({100, 100}, {16, 16}, BodyType::Dynamic);
  const ObjectID c = w.Body({100, 70}, {16, 16}, BodyType::Dynamic);
  w.Steps(180);
  CHECK(w.O(a)->GetPosition().y == doctest::Approx(128.0f).epsilon(0.01));
  CHECK(w.O(b)->GetPosition().y == doctest::Approx(112.0f).epsilon(0.01));
  CHECK(w.O(c)->GetPosition().y == doctest::Approx(96.0f).epsilon(0.01));
  const int enters = w.cEnter;
  w.Steps(60);
  CHECK(w.cEnter == enters);   // no flicker of contacts
  CHECK(w.cExit == 0);
}

TEST_CASE("Physics: a kinematic platform carries a box")
{
  World w;
  const ObjectID platform = w.Body({100, 120}, {32, 8}, BodyType::Kinematic, 1, 0);
  w.RB(platform)->SetVelocity({0, -30});
  const ObjectID box = w.Body({108, 100}, {16, 16}, BodyType::Dynamic);
  w.Steps(60);
  CHECK(w.O(box)->GetPosition().y + 16 == doctest::Approx(w.O(platform)->GetPosition().y).epsilon(0.01));
}
