// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Map/CollisionGrid.hpp"
#include "Engine/Object/ObjectID.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <cstddef>
#include <vector>
// | -------------------------------

namespace ENG
{
  class Object;
  class IBoundingBox;
  class IRigidBody;

  /**
   * @brief Fixed-step physics of a scene: movement, map collision, body vs body
   *        collision and trigger detection. Owned by the scene that uses it.
   *
   * Step() does, in order:
   * 1. **Move** every object with an IRigidBody by its BodyType:
   *    - Static:    never moves.
   *    - Kinematic: position += velocity * dt; no gravity, no map collision (code moves
   *                 it, e.g. a moving platform). It pushes Dynamic bodies.
   *    - Dynamic:   force / mass, gravity, drag and ground friction change the velocity;
   *                 then its IBoundingBox moves against the map one axis at a time (it
   *                 slides along walls and lands exactly on the floor); an axis that hits
   *                 stops or bounces with IRigidBody::GetRebound(). The force is cleared.
   * 2. **Bodies vs bodies** (sweep and prune on X, then the exact test): two solid boxes
   *    with an IRigidBody and at least one Dynamic are separated along the axis of least
   *    penetration. The overlap is split by mass (the lighter one moves more); Static and
   *    Kinematic never give way, and what the map blocks goes to the other body. Bodies
   *    moving into each other keep a common velocity on that axis (mass-weighted, no
   *    bounce), so a pushed crate keeps moving until its friction stops it.
   *    Repeated SOLVER_ITERATIONS times, so stacks and chains settle.
   * 3. **Triggers**: a trigger box (IBoundingBox::SetTrigger(true); an IRigidBody is not
   *    needed) detects solid boxes that have an IRigidBody. It never pushes. Two triggers
   *    do not detect each other.
   * 4. **Events** in the pool's EventQueue (ObjectPool::GetEventQueue(); none if it has
   *    no queue): TriggerEnter / TriggerExit, CollisionEnter / CollisionExit
   *    (Engine/Physics/PhysicsEvents.hpp), once when the contact starts and once when it
   *    ends (also when an object is removed).
   *
   * Filters: IBoundingBox::SetCategory / SetMask (both boxes must accept each other).
   * Only World objects take part; a solid box without IRigidBody (widgets, decoration)
   * is ignored: a solid obstacle that is not a map tile needs a Static IRigidBody.
   * What a body touched (map and bodies) is left in IRigidBody::GetMoveContacts()
   * (m_ground also when standing on another body).
   *
   * Call Step() in Scene::UpdateFixed(), after the systems that set velocities, and
   * Clear() in Scene::Destroy() (with the pool).
   *
   * @code
   * // GameScene.hpp
   * ENG::PhysicsWorld m_physics;
   * // UpdateFixed
   * m_physics.Step(m_pool, m_map.GetCollision(), dt);
   * @endcode
   */
  class PhysicsWorld
  {
    public:
      /// @brief Body vs body passes per step (more = stacks settle faster).
      static constexpr int   SOLVER_ITERATIONS = 4;
      /// @brief Two solid boxes this close (world units) still count as touching, so a
      ///        body resting against another does not flicker Enter / Exit.
      static constexpr float CONTACT_SLOP      = 0.01f;

      /**
       * @brief One fixed step of physics for every object of @p pool.
       *
       * @param[in,out] pool Objects to move; its EventQueue gets the contact events.
       * @param[in]     grid Collision of the map (an empty grid means no map collision).
       * @param[in]     dt   Fixed delta time.
       */
      void Step(ObjectPool& pool, const CollisionGrid& grid, float dt);

      /// @brief Forgets the contacts without publishing Exit events (Scene::Destroy).
      void Clear(void);

      /// @brief Whether @p a and @p b touched in the last Step() (solid or trigger).
      bool IsTouching(ObjectID a, ObjectID b) const;

      /// @brief Contacts (solid + trigger pairs) of the last Step().
      std::size_t GetContactCount(void) const { return m_contacts.size(); }

    private:
      /// @brief An object taking part in the body / trigger tests during a step.
      struct Proxy
      {
        ObjectID      m_id;
        Object*       m_obj;
        IBoundingBox* m_box;
        IRigidBody*   m_rb;     ///< nullptr for a trigger without body.
        float         m_minX;   ///< Sort key of the sweep (refreshed every pass).
        float         m_maxX;
      };

      /// @brief Two boxes that touched in a step. m_lo < m_hi.
      struct Contact
      {
        ObjectID m_lo;
        ObjectID m_hi;
        bool     m_trigger;     ///< Trigger pair (no pushing).
        ObjectID m_triggerId;   ///< The trigger side (trigger pairs).
        Vector2  m_normal;      ///< From m_lo towards m_hi (solid pairs).
      };

      /// @brief Collects the objects with a box that take part (World, alive, body or trigger).
      void BuildProxies(ObjectPool& pool);

      /// @brief One sweep: separates solid pairs; with @p record, also stores the contacts.
      void SolvePass(const CollisionGrid& grid, bool record);

      /// @brief Separates two overlapping solid bodies along @p axis (0 = X, 1 = Y).
      void ResolvePair(Proxy& a, Proxy& b, int axis, float penetration, const CollisionGrid& grid);

      /// @brief Publishes Enter / Exit by comparing this step's contacts with the last ones.
      void PublishChanges(ObjectPool& pool);

      std::vector<Proxy>   m_proxies;        ///< Scratch, kept between steps (no allocation).
      std::vector<Contact> m_contacts;       ///< This step, sorted.
      std::vector<Contact> m_prevContacts;   ///< Last step, sorted.
  };
}
