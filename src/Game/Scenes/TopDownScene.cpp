// | ------------------------------------ |
#include "TopDownScene.hpp"
// | ------------------------------------ |
#include "Engine/Component/Component.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Map/MapData.hpp"
#include "Engine/Map/MapLayerRules.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Object/PoolSystems.hpp"
#include "Engine/Render/Batching/Drawer.hpp"
#include "Engine/Render/Batching/RenderEntry.hpp"
#include "Engine/Render/Camera/Camera2D.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Layers.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Render/RenderLayers.hpp"
#include "Engine/Services/AssetsManager.hpp"
#include "Engine/Services/ScenesManager.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Utils/Log.hpp"
// | ------------------------------------ |
#include "SDL3/SDL_scancode.h"
// | ------------------------------------ |
#include <cmath>
#include <memory>
#include <string>
#include <vector>
// | ------------------------------------ |

namespace
{
  constexpr const char* ATLAS_PATH = "Atlas/Platformer/atlasInfo.json";
  constexpr const char* ATLAS_KEY  = "Platformer";

  // Map built in code (ids of the Platformer atlas)
  constexpr int MAP_W     = 30;
  constexpr int MAP_H     = 20;
  constexpr int TILE      = 16;
  constexpr int TILE_DIRT = 1;
  constexpr int TILE_BUSH = 6;
  constexpr int TILE_ROCK = 7;

  constexpr float PLAYER_SPEED = 80.0f;   // world units / s
  constexpr float CAMERA_ZOOM  = 3.0f;
  const ENG::Color PLAYER_TINT = ENG::Color(0.3f, 0.6f, 1.0f, 1.0f);
}

namespace APP
{
  TopDownScene::TopDownScene(const std::string& id) : ENG::Scene{}
  {
    m_sceneId = id;
  }

  void TopDownScene::Init(void)
  {
    if (m_isInit)
      return;

    // Depth order: on LAYER_WORLD what is lower on screen is drawn in front.
    m_pool.SetLayerSort(LAYER_WORLD, ENG::LayerSort::Y);

    const ENG::Vector2 screen = ENG::Render::Get().GetScreenSize();
    m_camera = std::make_unique<ENG::Camera2D>(screen.x, screen.y);
    m_camera->SetZoom(CAMERA_ZOOM);
    ENG::Render::Get().GetBatcher().SetCamera2D(m_camera.get());

    if (!BuildMap())
      LOG_ERROR(" | << TopDownScene: cannot build the test map");

    for (const ENG::Vector2& pos : {ENG::Vector2{96.0f, 80.0f}, ENG::Vector2{200.0f, 120.0f}, ENG::Vector2{300.0f, 200.0f}})
      SpawnBigCrate(pos);

    // Player: a tinted crate sprite, also on the Y-sorted layer.
    m_playerId = m_pool.Add(std::make_unique<ENG::Object>("Player"));
    ENG::Object* player = m_pool.Get(m_playerId);
    player->AddComponent<ENG::ISprite>(ATLAS_KEY, std::string("Crate"));
    player->AddComponent<ENG::IColor>(PLAYER_TINT);
    player->SetLayer(LAYER_WORLD);
    player->SetPosition({150.0f, 150.0f});
    player->UpdateRenderPosition();
    m_camera->SetPosition(player->GetPosition());

    m_isInit = true;
  }

  void TopDownScene::Destroy(void)
  {
    m_pool.Clear();
    m_map.Clear();
    m_playerId = ENG::NULL_ID;
    m_move     = {0.0f, 0.0f};
    m_isInit   = false;
  }

  void TopDownScene::Inputs(float dt)
  {
    (void)dt;
    ENG::DispatchPointer(m_pool);
    auto& in = ENG::PollEvent::Get();
    if (in.IsKeyPress(SDL_SCANCODE_BACKSPACE))
      ENG::Services::Scenes().SetPendingScene("MainMenu");

    m_move = {0.0f, 0.0f};
    if (in.IsKeyDown(SDL_SCANCODE_A) || in.IsKeyDown(SDL_SCANCODE_LEFT))  m_move.x -= 1.0f;
    if (in.IsKeyDown(SDL_SCANCODE_D) || in.IsKeyDown(SDL_SCANCODE_RIGHT)) m_move.x += 1.0f;
    if (in.IsKeyDown(SDL_SCANCODE_W) || in.IsKeyDown(SDL_SCANCODE_UP))    m_move.y -= 1.0f;
    if (in.IsKeyDown(SDL_SCANCODE_S) || in.IsKeyDown(SDL_SCANCODE_DOWN))  m_move.y += 1.0f;
  }

  void TopDownScene::UpdateFixed(float dt)
  {
    ENG::UpdateObjectsFixed(m_pool, dt);
    if (ENG::Object* player = m_pool.Get(m_playerId))
    {
      ENG::Vector2 dir = m_move;
      const float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
      if (len > 0.0f)
        player->SetPosition(player->GetPosition() + dir * (PLAYER_SPEED * dt / len));
    }
  }

  void TopDownScene::Update(float dt)
  {
    if (const ENG::Object* player = m_pool.Get(m_playerId))
      if (m_camera)
        m_camera->Follow(player->GetRenderPosition(), dt);
    ENG::UpdateObjects(m_pool, dt);
  }

  void TopDownScene::Render(ENG::Batch& b)
  {
    // Ground, then the Y-sorted world (props tiles + crates + player), then the UI.
    ENG::RenderLayers(m_pool, m_map, b, LAYER_GROUND, LAYER_UI_BG);
    ENG::RenderObjects(m_pool, b, LAYER_UI_BG, LAYER_MAX);
  }

  /// Own methods of the scene
  bool TopDownScene::BuildMap()
  {
    if (!ENG::Services::Assets().LoadAtlas(ATLAS_PATH, ATLAS_KEY))
      return false;

    ENG::MapData map;
    map.m_tileSize = {static_cast<float>(TILE), static_cast<float>(TILE)};
    map.m_width    = MAP_W;
    map.m_height   = MAP_H;
    map.m_tilesets.push_back({ATLAS_KEY});

    ENG::TileLayerData ground;
    ground.m_name   = "Ground";
    ground.m_width  = MAP_W;
    ground.m_height = MAP_H;
    ground.m_tiles.assign(static_cast<size_t>(MAP_W * MAP_H), TILE_DIRT);
    map.m_layers.push_back(ground);

    // Props: a few bushes and rocks, in a pattern.
    ENG::TileLayerData props;
    props.m_name   = "Props";
    props.m_width  = MAP_W;
    props.m_height = MAP_H;
    props.m_tiles.assign(static_cast<size_t>(MAP_W * MAP_H), ENG::EMPTY_TILE);
    for (int row = 2; row < MAP_H - 1; row += 3)
      for (int col = 2 + (row % 2); col < MAP_W - 1; col += 4)
        props.m_tiles[static_cast<size_t>(row * MAP_W + col)] = (col + row) % 3 == 0 ? TILE_ROCK : TILE_BUSH;
    map.m_layers.push_back(props);

    static const ENG::MapLayerRules rules = {
      {"Ground", {.m_drawLayer = LAYER_GROUND}},
      {"Props",  {.m_drawLayer = LAYER_WORLD}},   // Y-sorted with the objects
    };
    return m_map.Load(map, {ATLAS_KEY}, rules);
  }

  void TopDownScene::SpawnBigCrate(const ENG::Vector2& pos)
  {
    const ENG::ObjectID id = m_pool.Add(std::make_unique<ENG::Object>("BigCrate"));
    ENG::Object* crate = m_pool.Get(id);
    crate->AddComponent<ENG::ISprite>(ATLAS_KEY, std::string("Crate"), 2.0f);   // 32 x 32
    crate->SetLayer(LAYER_WORLD);
    crate->SetPosition(pos);
    crate->UpdateRenderPosition();
  }
}
