// | ------------------------------------ |
#pragma once
// | ------------------------------------ |
#include "Engine/Object/Object.hpp"
// | ------------------------------------ |
#include "Game/Components/Platformer.hpp"
// | ------------------------------------ |

namespace APP
{
  /**
   * @brief One fixed step of a platformer character: run and jump.
   *
   * Only sets the velocity of the ENG::IRigidBody (Dynamic): ENG::PhysicsWorld::Step() then adds
   * gravity and moves it against the map, so call this one first. Needs an IPlatformer;
   * whether it stands on the ground comes from IRigidBody::GetMoveContacts().
   *
   * @param[in,out] o     Object to move.
   * @param[in]     input What the player asked for since the last fixed step.
   * @param[in]     dt    Fixed delta time.
   */
  void System_Platformer(ENG::Object& o, const PlatformerInput& input, float dt);
}
