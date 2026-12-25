// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Layer/Scene.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------

namespace APP
{
  /// @brief A square moved with the arrows or WASD. Replace it with your first scene.
  class MainScene : public ENG::Scene
  {
    public:
      MainScene();

      void Init(void) override;
      void Inputs(float dt) override;
      void Update(float dt) override;
      void Render(ENG::Batch& b) override;

    private:
      ENG::Vector2 m_position;    ///< Top-left corner, in canvas units (1920x1080 by default).
      ENG::Vector2 m_direction;   ///< What the player asks for this frame: -1, 0 or 1 per axis.
  };
}
