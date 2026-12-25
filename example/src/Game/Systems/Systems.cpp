// | ------------------------------------ |
#include "Systems.hpp"
// | ------------------------------------ |
#include "Engine/Component/Component.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Utils/Vector2.hpp"
// | ------------------------------------ |
#include "Game/Components/Platformer.hpp"
// | ------------------------------------ |
#include <algorithm>
// | ------------------------------------ |

namespace
{
  /// Moves @p value towards @p target by at most @p step.
  float Approach(float value, float target, float step)
  {
    if (value < target)
      return std::min(value + step, target);
    return std::max(value - step, target);
  }
}

namespace APP
{
  void System_Platformer(ENG::Object& o, const PlatformerInput& input, float dt)
  {
    auto* pf = o.GetComponent<IPlatformer>();
    auto* rb = o.GetComponent<ENG::IRigidBody>();
    if (!pf || !rb || rb->GetBodyType() != ENG::BodyType::Dynamic)
      return;

    // Contacts of the last ENG::PhysicsWorld::Step().
    const bool onGround = rb->GetMoveContacts().m_ground;
    ENG::Vector2 v      = rb->GetVelocity();

    // | Run: accelerate towards the asked speed (less control in the air).
    const float target = std::clamp(input.m_moveX, -1.0f, 1.0f) * pf->m_runSpeed;
    const float accel  = onGround ? pf->m_groundAccel : pf->m_airAccel;
    v.x = Approach(v.x, target, accel * dt);

    // | Jump: coyote time (just left a ledge) + jump buffer (pressed just before landing).
    pf->m_coyoteTimer = onGround ? pf->m_coyoteTime : std::max(pf->m_coyoteTimer - dt, 0.0f);
    pf->m_bufferTimer = input.m_jumpPressed ? pf->m_jumpBuffer : std::max(pf->m_bufferTimer - dt, 0.0f);
    if (pf->m_bufferTimer > 0.0f && pf->m_coyoteTimer > 0.0f)
    {
      v.y               = -pf->m_jumpSpeed;   // Y grows downwards
      pf->m_bufferTimer = 0.0f;
      pf->m_coyoteTimer = 0.0f;
    }
    // Released early while going up: lower jump.
    if (!input.m_jumpHeld && v.y < -pf->m_jumpCutSpeed)
      v.y = -pf->m_jumpCutSpeed;

    // | Top falling speed: PhysicsWorld::Step still adds this step's gravity.
    v.y = std::min(v.y, pf->m_maxFall - rb->GetGravity() * dt);

    rb->SetVelocity(v);
  }
}
