// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Layer/GameLayer.hpp"
// | -------------------------------

namespace APP
{
  /// @brief The game: loads what every scene shares, adds the scenes and passes the frame to the current one.
  class MyGame : public ENG::GameLayer
  {
    public:
      /// @brief Fonts, shaders, actions and scenes go here.
      void OnInit(void) override;

      /// @brief false closes the game.
      bool IsRunning(void) override;

      void OnInputs(float dt) override;
      void OnUpdateFixed(float dt) override;
      void OnUpdate(float dt) override;
      void OnRender(float dt) override;
  };
}
