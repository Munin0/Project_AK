// | -------------------------------
#include "MyGame.hpp"
// | -------------------------------
#include "Engine/Engine.hpp"
#include "Engine/Utils/Config.hpp"
#include "Engine/Utils/Path.hpp"
// | -------------------------------
#include <memory>
// | -------------------------------

int main(void)
{
  ENG::EngineConfig config;
  config.m_title       = "My Game";
  config.m_viewWidth   = 1280;
  config.m_viewHeight  = 720;
  config.m_eFullscreen = false;

  // Folder of the player's files (saves, rebound keys): <user data>/MyStudio/MyGame/.
  ENG::Path::Get().InitUserPath("MyStudio", "MyGame");

  ENG::Engine engine(config, std::make_unique<APP::MyGame>());
  if (!engine.OnInit())
    return 1;
  engine.OnRun();       // until MyGame::IsRunning() returns false
  engine.OnSave();
  engine.OnDestroy();
  return 0;
}
