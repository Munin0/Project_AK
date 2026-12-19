// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Object/ObjectID.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------

/**
 * @file PhysicsEvents.hpp
 * @brief Events published by ENG::PhysicsWorld::Step() in the pool's EventQueue.
 *
 * Each one is published once: Enter on the first step two boxes touch, Exit on the
 * first step they no longer do (also when one of them is removed or stops matching
 * the other's mask). They are delivered in the frame's Dispatch(), after OnUpdate:
 * by then the bodies may have moved on, and an object may be gone (only IDs here).
 *
 * @code
 * m_onTrigger = m_events.Subscribe<ENG::TriggerEnter>([this](const ENG::TriggerEnter& e)
 * {
 *   if (e.m_other == m_playerId) ...   // the player entered the zone e.m_trigger
 * });
 * @endcode
 */
namespace ENG
{
  /// @brief A body entered a trigger box (IBoundingBox::SetTrigger(true)).
  struct TriggerEnter
  {
    ObjectID m_trigger;   ///< Object of the trigger box.
    ObjectID m_other;     ///< Body (with IRigidBody) that entered it.
  };

  /// @brief A body left a trigger box (or one of them was removed).
  struct TriggerExit
  {
    ObjectID m_trigger;   ///< Object of the trigger box.
    ObjectID m_other;     ///< Body that left it.
  };

  /// @brief Two solid bodies started touching (the physics already separated them).
  struct CollisionEnter
  {
    ObjectID m_a;        ///< One body (the lower ID).
    ObjectID m_b;        ///< The other body.
    Vector2  m_normal;   ///< Axis from m_a towards m_b: (±1, 0) or (0, ±1).

    /// @brief Whether @p id is one of the two bodies.
    bool Involves(ObjectID id) const { return id == m_a || id == m_b; }
    /// @brief The body that is not @p self.
    ObjectID Other(ObjectID self) const { return self == m_a ? m_b : m_a; }
    /// @brief The normal seen from @p self (pointing towards the other body).
    Vector2 NormalFrom(ObjectID self) const { return self == m_a ? m_normal : m_normal * -1.0f; }
  };

  /// @brief Two solid bodies stopped touching (or one of them was removed).
  struct CollisionExit
  {
    ObjectID m_a;   ///< One body (the lower ID).
    ObjectID m_b;   ///< The other body.

    /// @brief Whether @p id is one of the two bodies.
    bool Involves(ObjectID id) const { return id == m_a || id == m_b; }
    /// @brief The body that is not @p self.
    ObjectID Other(ObjectID self) const { return self == m_a ? m_b : m_a; }
  };
}
