// | -------------------------------
#include "MyGame.hpp"
// | -------------------------------
#include "MainScene.hpp"
// | -------------------------------
#include "Engine/Inputs/ActionPrefab.hpp"
#include "Engine/Inputs/InputActions.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Services/ScenesManager.hpp"
#include "Engine/Services/Services.hpp"
// | -------------------------------
#include <memory>
// | -------------------------------

namespace APP
{
  void MyGame::OnInit(void)
  {
    // The first scene added is the starting one.
    auto& scenes = ENG::Services::Scenes();
    scenes.AddScene(std::make_unique<MainScene>());
    scenes.GetCurrent()->Init();
  }

  bool MyGame::IsRunning(void)
  {
    return !ENG::PollEvent::s_statusApp;   // set when the window is closed
  }

  void MyGame::OnInputs(float dt)
  {
    auto& actions = ENG::Services::Actions();
    if (actions.IsPress(ENG::ActionName::CANCEL))   // Escape
      ENG::PollEvent::s_statusApp = true;
    if (actions.IsPress(ENG::ActionName::FULLSCREEN))
      ENG::Render::Get().ToggleFullscreen();

    ENG::Services::Scenes().GetCurrent()->Inputs(dt);
  }

  void MyGame::OnUpdateFixed(float dt)
  {
    ENG::Services::Scenes().GetCurrent()->UpdateFixed(dt);
  }

  void MyGame::OnUpdate(float dt)
  {
    ENG::Services::Scenes().GetCurrent()->Update(dt);
  }

  void MyGame::OnRender(float dt)
  {
    (void)dt;
    ENG::Services::Scenes().GetCurrent()->Render(ENG::Render::Get().GetBatcher());
  }
}
