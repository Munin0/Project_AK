// | ------------------------------------ |
#include "Game.hpp"
// | ------------------------------------ |
#include "Engine/Component/ComponentSerializers.hpp"
#include "Engine/Inputs/InputActions.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Render/Batching/Drawer.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Text/Font/Font.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Services/CSVManager.hpp"
#include "Engine/Services/ScenesManager.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Services/FontManager.hpp"
#include "Engine/Services/ShaderManager.hpp"
#include "Engine/Render/Render.hpp"
// | ------------------------------------ |
#include "Game/Components/Platformer.hpp"
#include "Game/Components/Stats.hpp"
#include "Game/Input/GameActions.hpp"
#include "Game/Scenes/GameScene.hpp"
#include "Game/Scenes/TopDownScene.hpp"
#include "Game/Scenes/MainMenu.hpp"
// | ------------------------------------ |
// | ------------------------------------ |
#include <memory>
#include <string>
// | ------------------------------------ |

namespace APP
{
  Game::Game()
  {
    m_gameRunning = true;
  }

  void Game::OnInit(void)
  {
    LOG_INFO("Game application Init Successfully");

    // Game components saved / loaded by the engine
    ENG::ComponentSerializers::Register<IStats>("stats");
    // Runtime only: never saved
    ENG::ComponentSerializers::Ignore<IPlatformer>();
    
    // Load All Fonts
    ENG::Services::Fonts().LoadFont(std::make_unique<ENG::Font>("PottaOne"));
    ENG::Services::Fonts().LoadFont(std::make_unique<ENG::Font>("Cabin"));
    ENG::Services::Fonts().LoadFont(std::make_unique<ENG::Font>("CabinItalic"));
    // Load All Atlas

    // Controls: the engine prefab is already there; add this game's own actions in code,
    // then the game's keys (config/actions.json; if it fails the code ones stay), then
    // the player's (config/input.json, if they rebound something).
    auto& actions = ENG::Services::Actions();
    DefineGameActions(actions);
    actions.LoadDefinitions();
    actions.Load();

    // Texts (dialogs), by language column: "esp", "eng"
    ENG::Services::CSV().Load("Dialogs/dialog.csv", "Dialogs");

    // Adding Shaders
    ENG::Services::Shaders().Load("mono.fs","mono.vs","Mono");
    // Adding Scenes (the first one added is the starting scene)
    ENG::Services::Scenes().AddScene(std::make_unique<MainMenu>("MainMenu"));
    ENG::Services::Scenes().AddScene(std::make_unique<GameScene>("GameScene"));
    ENG::Services::Scenes().AddScene(std::make_unique<TopDownScene>("TopDownScene"));
    // Start first scene
    ENG::Services::Scenes().GetCurrent()->Init();
  }

  void Game::OnDestroy(void)
  {
    LOG_INFO("Destroying Game, waiting...");
    m_gameRunning = false;
  }

  bool Game::IsRunning(void)
  {
    // s_statusApp: the window was closed (or SIGTERM), or the "Salir" button was pressed.
    return m_gameRunning && !ENG::PollEvent::s_statusApp;
  }

  void Game::OnInputs(float dt)
  {
    // Through actions: false while a control is being rebound (Escape cancels it).
    auto& actions = ENG::Services::Actions();
    if (actions.IsPress(Action::QUIT))
      m_gameRunning = !m_gameRunning;
    if (actions.IsPress(Action::FULLSCREEN))
      ENG::Render::Get().ToggleFullscreen();
    // Aqui consume escena
    ENG::Services::Scenes().GetCurrent()->Inputs(dt);
  }

  void Game::OnUpdate(float dt)
  {
    auto s_current = ENG::Services::Scenes().GetCurrent();
    auto& sceneManeger = ENG::Services::Scenes();
    // while running the current scene
    if(sceneManeger.HasPendingScene())
    {
      auto* old = s_current;
      if(sceneManeger.ChangeScene())
      {
        old->Destroy();
        sceneManeger.GetCurrent()->Init();
        return;
      }
    }
    // Update current scene
    s_current->Update(dt);
  }

  void Game::OnUpdateFixed(float dt)
  {
    auto s_current = ENG::Services::Scenes().GetCurrent();
    // Fixed Update for physics
    s_current->UpdateFixed(dt);
  }

  void Game::OnRender(float dt)
  {
    (void)dt;
    auto& b = ENG::Render::Get().GetBatcher();
    ENG::Services::Scenes().GetCurrent()->Render(b);
  }
}
