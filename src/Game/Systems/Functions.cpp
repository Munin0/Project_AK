// | ------------------------------------ |
#include "Functions.hpp"
// | ------------------------------------ |
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Services/ScenesManager.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Utils/Log.hpp"
// | ------------------------------------ |
#include <any>
#include <string>
// | ------------------------------------ |


namespace APP
{
  void ChangeSceneButton(std::any data)
  {
    auto* idScene = std::any_cast<std::string>(&data);
    if(!idScene)
    {
      LOG_ERROR(" | << Button: expected std::string, got " + std::string(data.type().name()));
      return;
    }
    ENG::Services::Scenes().SetPendingScene(*idScene);
  }

  void QuitGameButton(std::any data)
  {
    (void)data;
    ENG::PollEvent::s_statusApp = true;
  }
}
