// | ------------------------------------ |
#pragma once
// | ------------------------------------ |
#include "Engine/Layer/Scene.hpp"
#include "Engine/Map/SceneMap.hpp"
#include "Engine/Object/ObjectID.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Utils/Vector2.hpp"
// | ------------------------------------ |
#include <string>
// | ------------------------------------ |

namespace APP
{
  /**
   * @brief Top-down test scene: depth order by Y (LayerSort::Y).
   *
   * The map is built in code (MapData, no editor): a ground layer and a "Props"
   * layer of bushes and rocks on LAYER_WORLD, which is Y-sorted, so its tiles are
   * interleaved with the objects of that layer (ENG::RenderLayers). Big crates
   * (sprite scale 2) and the player are objects on the same layer: walking above
   * one hides the player behind it, walking below draws the player in front.
   *
   * Controls: WASD / arrows move, Backspace back to the main menu.
   * Reached from the F1 Scene panel ("TopDownScene").
   */
  class TopDownScene : public ENG::Scene
  {
    public:
      TopDownScene(const std::string& id);

      // | Scene interface
      void Init(void)               override;
      void Destroy(void)            override;
      void Inputs(float dt)         override;
      void Update(float dt)         override;
      void UpdateFixed(float dt)    override;
      void Render(ENG::Batch& b)    override;

    private:
      // | Own methods of the scene
      /// @brief Builds the test map in code and loads it into m_map.
      bool BuildMap();

      /// @brief Creates a crate drawn twice as big (its feet = bottom of the sprite).
      void SpawnBigCrate(const ENG::Vector2& pos);

    private:
      ENG::SceneMap  m_map;
      ENG::ObjectID  m_playerId = ENG::NULL_ID;
      ENG::Vector2   m_move{0.0f, 0.0f};   ///< Held direction, read in Inputs().
  };
}
