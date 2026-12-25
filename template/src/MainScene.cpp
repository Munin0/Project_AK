// | -------------------------------
#include "MainScene.hpp"
// | -------------------------------
#include "Engine/Inputs/ActionPrefab.hpp"
#include "Engine/Inputs/InputActions.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Batching/Drawer.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------

namespace
{
  constexpr float SIZE  = 100.0f;   // side of the square
  constexpr float SPEED = 600.0f;   // canvas units per second
}

namespace APP
{
  MainScene::MainScene()
  {
    m_sceneId = "MainScene";   // ScenesManager::SetPendingScene("MainScene") comes back here
  }

  void MainScene::Init(void)
  {
    const ENG::Vector2 canvas = ENG::Render::Get().GetCanvasSize();
    m_position = {(canvas.x - SIZE) * 0.5f, (canvas.y - SIZE) * 0.5f};
  }

  void MainScene::Inputs(float dt)
  {
    (void)dt;
    const auto& actions = ENG::Services::Actions();
    m_direction = {actions.GetAxis(ENG::ActionName::LEFT, ENG::ActionName::RIGHT),
                   actions.GetAxis(ENG::ActionName::UP, ENG::ActionName::DOWN)};
  }

  void MainScene::Update(float dt)
  {
    m_position.x += m_direction.x * SPEED * dt;
    m_position.y += m_direction.y * SPEED * dt;
  }

  void MainScene::Render(ENG::Batch& b)
  {
    b.SetMaterial(nullptr);   // the engine's default shader
    ENG::Drawer::DrawRectangle(m_position, {SIZE, SIZE}, ENG::Color::White);
  }
}
