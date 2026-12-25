// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Component/Component.hpp"
// | -------------------------------

namespace APP
{
  /**
   * @brief Input of a platformer character for the next fixed step.
   *
   * The scene fills it in Inputs() and System_Platformer() reads it in UpdateFixed().
   * A frame can have no fixed step, so the one-shot press (m_jumpPressed) must stay
   * set until a fixed step uses it: the scene clears it after the step.
   */
  struct PlatformerInput
  {
    float m_moveX       = 0.0f;    ///< -1 left, 0 none, 1 right.
    bool  m_jumpPressed = false;   ///< Jump pressed since the last fixed step.
    bool  m_jumpHeld    = false;   ///< Jump held down (releasing it early = lower jump).
  };

  /**
   * @brief Platformer controller: tuning and state of a character that runs and jumps.
   *
   * Needs a Dynamic ENG::IRigidBody (System_Platformer sets its velocity) and an
   * ENG::IBoundingBox (the collision box ENG::PhysicsWorld moves). Runtime only: it is not saved
   * (ComponentSerializers::Ignore in Game::OnInit).
   */
  class IPlatformer : public ENG::IComponent
  {
    public:
      // | Tuning (world units per second)
      float m_runSpeed     = 140.0f;   ///< Top horizontal speed.
      float m_groundAccel  = 1400.0f;  ///< Acceleration / braking on the ground.
      float m_airAccel     = 900.0f;   ///< Acceleration / braking in the air.
      float m_jumpSpeed    = 330.0f;   ///< Upward speed of a jump.
      float m_jumpCutSpeed = 120.0f;   ///< Upward speed kept when jump is released early.
      float m_maxFall      = 420.0f;   ///< Highest falling speed.
      float m_coyoteTime   = 0.10f;    ///< Seconds after leaving a ledge when a jump still works.
      float m_jumpBuffer   = 0.12f;    ///< Seconds a jump press is remembered before landing.

      // | State (written by System_Platformer; on the ground = IRigidBody::GetMoveContacts())
      float m_coyoteTimer  = 0.0f;     ///< Time left of coyote time.
      float m_bufferTimer  = 0.0f;     ///< Time left of the buffered jump.
  };
}
