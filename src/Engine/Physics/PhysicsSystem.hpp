// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Map/CollisionGrid.hpp"
#include "Engine/Object/ObjectPool.hpp"
// | -------------------------------

namespace ENG
{
  /**
   * @brief One fixed step of physics for every object of the pool with an IRigidBody.
   *
   * Each body moves by its BodyType:
   * - Static:    never moves.
   * - Kinematic: position += velocity * dt; no gravity, no collision (code sets the velocity).
   * - Dynamic:   force / mass, gravity and drag change the velocity, then its IBoundingBox
   *              moves against the map one axis at a time (it slides along walls and lands
   *              exactly on the floor). The axis that hits stops, or bounces with
   *              IRigidBody::GetRebound(). The force is cleared after the step. Without an
   *              IBoundingBox it moves without colliding.
   *
   * What a body touched is left in IRigidBody::GetMoveContacts() (e.g. m_ground for jumping).
   * The movement is split in steps of at most half a cell, so a fast body does not pass
   * through a wall. Orthogonal grids only; an empty grid means no collision. Bodies do not
   * collide with each other yet.
   *
   * Call it in Scene::UpdateFixed(), after the game systems that set velocities
   * (e.g. APP::System_Platformer).
   *
   * @param[in,out] pool Objects to move.
   * @param[in]     grid Collision of the map.
   * @param[in]     dt   Fixed delta time.
   */
  void StepPhysics(ObjectPool& pool, const CollisionGrid& grid, float dt);
}
