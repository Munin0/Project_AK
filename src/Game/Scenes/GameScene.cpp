// | ------------------------------------ |
#include "GameScene.hpp"
// | ------------------------------------ |
#include "Engine/Component/Component.hpp"
#include "Engine/GUI/Label.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Layer/Scene.hpp"
#include "Engine/Map/CollisionGrid.hpp"
#include "Engine/Map/CollisionGridDebug.hpp"
#include "Engine/Map/MapData.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Object/ObjectID.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Object/PoolSystems.hpp"
#include "Engine/Physics/PhysicsEvents.hpp"
#include "Engine/Physics/PhysicsSystem.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Batching/Drawer.hpp"
#include "Engine/Render/Camera/Camera2D.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Layers.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Render/RenderSpace.hpp"
#include "Engine/Services/AssetsManager.hpp"
#include "Engine/Services/ClockManager.hpp"
#include "Engine/Services/FontManager.hpp"
#include "Engine/Services/ScenesManager.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Services/TimeMode.hpp"
#include "Engine/Services/TimerManager.hpp"
#include "Engine/Text/Font/Font.hpp"
#include "Engine/Utils/Easing.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | ------------------------------------ |
#include "Game/Components/Platformer.hpp"
#include "Game/Events/GameEvents.hpp"
#include "Game/Map/LayerRules.hpp"
#include "Game/Map/Spawn.hpp"
#include "Game/Objects/Coin.hpp"
#include "Game/Systems/Systems.hpp"
// | ------------------------------------ |
#include "Importers/Tiled/TiledLoader.hpp"
// | ------------------------------------ |
#include "SDL3/SDL_scancode.h"
// | ------------------------------------ |
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>
// | ------------------------------------ |

namespace
{
  // Level
  constexpr const char* MAP_PATH   = "Map/Scenes/platformer.json";
  constexpr const char* ATLAS_PATH = "Atlas/Platformer/atlasInfo.json";
  constexpr const char* ATLAS_KEY  = "Platformer";
  constexpr float       MAP_SCALE  = 1.0f;

  // Player (the run / jump tuning lives in IPlatformer)
  const ENG::Vector2    PLAYER_SIZE  = {12.0f, 14.0f};
  constexpr float       GRAVITY      = 900.0f;   // world units / s^2, downwards
  const ENG::Color      PLAYER_COLOR = ENG::Color(0.2f, 0.6f, 1.0f, 1.0f);

  // Camera
  constexpr float       CAMERA_ZOOM  = 3.0f;
  const ENG::Color      SKY_COLOR    = ENG::Color(0.45f, 0.72f, 0.95f, 1.0f);

  // Dialog
  constexpr const char* DIALOG_CSV      = "Dialogs";   // key used in Game::OnInit
  constexpr const char* DIALOG_LANGUAGE = "esp";
  constexpr float       DIALOG_HEIGHT   = 140.0f;
  constexpr float       DIALOG_MARGIN   = 40.0f;
  constexpr float       DIALOG_FONT     = 32.0f;

  // Time demo
  constexpr float       PAUSE_FONT        = 96.0f;
  constexpr float       BULLET_SCALE      = 0.3f;    // time scale during bullet time
  constexpr float       BULLET_SECONDS    = 2.0f;    // real seconds
  constexpr float       SCALE_TWEEN_TIME  = 0.25f;   // real seconds to change the scale

  // Coins demo
  constexpr int         COIN_VALUE       = 10;
  constexpr float       COIN_LABEL_FONT  = 40.0f;
  constexpr float       COIN_FLASH_TIME  = 0.4f;            // real seconds
  const ENG::Color      COIN_FLASH_COLOR = ENG::Color(1.0f, 0.82f, 0.1f, 1.0f);

  // Pushable crates (feet = bottom center, from the player spawn)
  const ENG::Vector2    CRATE_SIZE        = {16.0f, 16.0f};
  constexpr float       CRATE_FRICTION    = 900.0f;   // braking on the ground
  const ENG::Vector2    LIGHT_CRATE_FEET  = {64.0f, 0.0f};
  const ENG::Vector2    HEAVY_CRATE_FEET  = {144.0f, 0.0f};
  constexpr float       HEAVY_CRATE_MASS  = 4.0f;

  // Sprite transform demo
  const ENG::Vector2    SPIN_OFFSET = {28.0f, -36.0f};   // from the player spawn
  constexpr float       SPIN_SPEED  = 90.0f;             // degrees / s, clockwise
}

namespace APP
{
  GameScene::GameScene(const std::string& id) : ENG::Scene{}
  {
    m_sceneId = id;
  }

  void GameScene::Init(void)
  {
    if (m_isInit)
      return;

    // ###############################
    // Player: a plain box that runs and jumps (System_Platformer).
    // ###############################
    m_playerId = m_pool.Add(std::make_unique<ENG::Object>("Player"));
    ENG::Object* player = m_pool.Get(m_playerId);
    player->AddComponent<ENG::IBoundingBox>(PLAYER_SIZE);   // collision box = the drawn box
    auto& rb = player->AddComponent<ENG::IRigidBody>();
    rb.SetBodyType(ENG::BodyType::Dynamic);
    rb.SetGravity(GRAVITY);
    player->AddComponent<IPlatformer>();
    player->SetLayer(LAYER_PLAYER);
    player->SetEffectMode(2);

    // ###############################
    // Camera: follows the player (GameScene::Update)
    // ###############################
    const ENG::Vector2 screen = ENG::Render::Get().GetScreenSize();
    m_camera = std::make_unique<ENG::Camera2D>(screen.x, screen.y);
    m_camera->SetZoom(CAMERA_ZOOM);
    ENG::Render::Get().GetBatcher().SetCamera2D(m_camera.get());

    // ###############################
    // Map
    // ###############################
    if (LoadLevel())
    {
      SpawnPlayer();
      SpawnCoins();   // after the player: they need its ID
      if (const ENG::Object* player = m_pool.Get(m_playerId))
      {
        const ENG::Vector2 feet = player->GetPosition() + ENG::Vector2{PLAYER_SIZE.x * 0.5f, PLAYER_SIZE.y};
        SpawnPushCrate("LightCrate", feet + LIGHT_CRATE_FEET, 1.0f, ENG::Color::White);
        SpawnPushCrate("HeavyCrate", feet + HEAVY_CRATE_FEET, HEAVY_CRATE_MASS, ENG::Color(0.55f, 0.55f, 0.6f, 1.0f));
      }
    }

    // ###############################
    // Sprite transform demo: spins around its center, drawn twice as big
    // ###############################
    m_spinCrateId = m_pool.Add(std::make_unique<ENG::Object>("SpinCrate"));
    if (ENG::Object* crate = m_pool.Get(m_spinCrateId))
    {
      auto& sprite = crate->AddComponent<ENG::ISprite>(ATLAS_KEY, std::string("Crate"));
      sprite.SetPivot({0.5f, 0.5f});
      crate->SetScale({2.0f, 2.0f});
      crate->SetLayer(LAYER_WORLD);
      if (const ENG::Object* player = m_pool.Get(m_playerId))
        crate->SetPosition(player->GetPosition() + SPIN_OFFSET);
      crate->UpdateRenderPosition();
    }

    // ###############################
    // Dialog
    // ###############################
    if (const ENG::ObjectID boxId = CreateDialogBox(); boxId != ENG::NULL_ID)
      m_dialog.SetBox(m_pool, boxId);
    m_pauseLabelId = CreatePauseLabel();
    m_coinLabelId  = CreateCoinLabel();
    RefreshCoinLabel();

    // ###############################
    // Events
    // ###############################
    // DialogRunner publishes it at the end of a conversation; delivered after Update.
    m_onDialogFinished = m_events.Subscribe<DialogFinished>([](const DialogFinished& e)
    {
      LOG_INFO(" | << GameScene: dialog finished [ " + e.m_id + " ]");
    });

    // Coins. Two independent listeners of the same event, called in subscribe order;
    // either can be removed without touching the other or the Coin.
    m_onCoinScore = m_events.Subscribe<CoinPicked>([this](const CoinPicked& e)
    {
      ++m_coinsPicked;
      m_score += e.m_value;
      RefreshCoinLabel();
      // An event published by a listener is delivered in this same Dispatch.
      if (m_coinsPicked == m_coinsTotal)
        m_events.Publish(AllCoinsCollected{m_score});
    });

    m_onCoinFlash = m_events.Subscribe<CoinPicked>([this](const CoinPicked&)
    {
      // Yellow -> white in real time; the label is looked up by ID every step.
      auto& timers = ENG::Services::Clock().Timers();
      timers.Cancel(m_coinFlash);
      m_coinFlash = timers.TweenFloat(
        0.0f, 1.0f, COIN_FLASH_TIME,
        [this](float t)
        {
          if (auto* l = static_cast<ENG::Label*>(m_pool.Get(m_coinLabelId)))
            l->SetColorText(ENG::Color::Black);
        },
        {.m_time       = ENG::TimeMode::Unscaled,
         .m_owner      = this,
         .m_onComplete = [this] { m_coinFlash = ENG::NULL_TIMER; }});
    });

    m_onAllCoins = m_events.Subscribe<AllCoinsCollected>([this](const AllCoinsCollected& e)
    {
      LOG_INFO(" | << GameScene: all coins collected, score " + std::to_string(e.m_total));
      if (auto* l = static_cast<ENG::Label*>(m_pool.Get(m_coinLabelId)))
        l->SetText("¡Todas las monedas! Puntos: " + std::to_string(e.m_total));
    });

    // Physics: a solid contact starts (once; standing on the crate does not repeat it).
    m_onCollision = m_events.Subscribe<ENG::CollisionEnter>([this](const ENG::CollisionEnter& e)
    {
      if (!e.Involves(m_playerId))
        return;
      if (const ENG::Object* other = m_pool.Get(e.Other(m_playerId)))
        LOG_INFO(" | << GameScene: player touches " + other->GetName());
    });

    // LOG_INFO(" | << GameScene: A/D run | Space/W jump | G collision | Backspace menu");
    m_isInit = true;
  }

  void GameScene::Destroy(void)
  {
    // The scene object is kept: without this, the next Init() would subscribe twice.
    m_onDialogFinished.Reset();
    m_onCoinScore.Reset();
    m_onCoinFlash.Reset();
    m_onAllCoins.Reset();
    m_onCollision.Reset();

    m_dialog.Stop();
    m_dialog.ClearBox();   // its Label goes away with m_pool.Clear()

    // ScenesManager also cancels them on a scene change; this covers any other Destroy().
    ENG::Services::Clock().Timers().CancelOwner(this);
    m_pausePulse   = ENG::NULL_TIMER;
    m_scaleTween   = ENG::NULL_TIMER;
    m_bulletEnd    = ENG::NULL_TIMER;
    m_coinFlash    = ENG::NULL_TIMER;
    m_pauseLabelId = ENG::NULL_ID;
    m_coinLabelId  = ENG::NULL_ID;
    m_coinsTotal   = 0;
    m_coinsPicked  = 0;
    m_score        = 0;

    m_pool.Clear();
    m_physics.Clear();
    m_map.Clear();
    m_objects.clear();
    m_playerId    = ENG::NULL_ID;
    m_spinCrateId = ENG::NULL_ID;
    m_input       = {};
    m_isInit   = false;
  }

  void GameScene::Inputs(float dt)
  {
    (void)dt;
    ENG::DispatchPointer(m_pool);   // UI first: a click it takes is not seen below
    auto& in = ENG::PollEvent::Get();
    // Held input is read again every frame; the jump press stays latched until a
    // fixed step uses it (UpdateFixed clears it).
    m_input.m_moveX    = 0.0f;
    m_input.m_jumpHeld = false;

    if (in.IsKeyPress(SDL_SCANCODE_BACKSPACE))
      ENG::Services::Scenes().SetPendingScene("MainMenu");

    // Time: P pauses, T starts the bullet time.
    auto& clock = ENG::Services::Clock();
    if (in.IsKeyPress(SDL_SCANCODE_P))
      SetGamePaused(!clock.IsPaused());
    if (clock.IsPaused())
      return;   // no dialog or jump latched while paused (it would fire on resume)
    if (in.IsKeyPress(SDL_SCANCODE_T))
      StartBulletTime();

    // Dialog: E starts the test conversation, or advances the open one.
    if (in.IsKeyPress(SDL_SCANCODE_E))
    {
      if (m_dialog.IsActive())
        m_dialog.Advance();
      else
        m_dialog.Start(DIALOG_CSV, DIALOG_LANGUAGE, "DIALOG_1", "DIALOG_4");
    }

    if (m_dialog.IsActive())
      return;   // no movement while talking (the input above stays cleared)

    if (in.IsKeyDown(SDL_SCANCODE_A) || in.IsKeyDown(SDL_SCANCODE_LEFT))  m_input.m_moveX -= 1.0f;
    if (in.IsKeyDown(SDL_SCANCODE_D) || in.IsKeyDown(SDL_SCANCODE_RIGHT)) m_input.m_moveX += 1.0f;

    const bool jumpDown  = in.IsKeyDown(SDL_SCANCODE_SPACE);
    const bool jumpPress = in.IsKeyPress(SDL_SCANCODE_SPACE);

    m_input.m_jumpHeld = jumpDown;
    if (jumpPress)
      m_input.m_jumpPressed = true;
  }

  void GameScene::UpdateFixed(float dt)
  {
    // Previous positions (interpolation) + each object's UpdateFixed.
    ENG::UpdateObjectsFixed(m_pool, dt);

    // Player
    if (ENG::Object* player = m_pool.Get(m_playerId))
      System_Platformer(*player, m_input, dt);   // sets its velocity
    m_physics.Step(m_pool, m_map.GetCollision(), dt);   // movement, map + body collision, triggers
    // Turned in the fixed step: drawn with GetRenderAngle() (interpolated)
    if (ENG::Object* crate = m_pool.Get(m_spinCrateId))
      crate->SetAngle(std::fmod(crate->GetAngle() + SPIN_SPEED * dt, 360.0f));
    // used by this step
    m_input.m_jumpPressed = false;
  }

  void GameScene::Update(float dt)
  {
    // If the player was removed, Get() returns nullptr: the camera stays where it was.
    if (ENG::Object* player = m_pool.Get(m_playerId))
    {
      if (m_camera)
        m_camera->Follow(ClampCamera(player->GetRenderPosition() + PLAYER_SIZE * 0.5f), dt);
    }

    ENG::UpdateObjects(m_pool, dt);   // includes the dialog box (letter-by-letter effect)
  }

  void GameScene::Render(ENG::Batch& b)
  {
    // Sky: the visible area of the world (the clear color shows outside the map).
    if (m_camera)
      ENG::Drawer::DrawRectangle(m_camera->GetRectCamera(), SKY_COLOR);

    m_map.Render(b, LAYER_GROUND, LAYER_PLAYER);   // behind the player

    ENG::RenderObjects(m_pool, b, LAYER_GROUND, LAYER_UI_BG);     // world objects
    if (const ENG::Object* player = m_pool.Get(m_playerId))
      ENG::Drawer::DrawRectangle(player->GetRenderPosition(), PLAYER_SIZE, PLAYER_COLOR);

    m_map.Render(b, LAYER_PLAYER, LAYER_MAX);      // in front of the player

    if (m_showCollision)
    {
      ENG::Drawer::DrawRectangleOutline(m_camera->GetRectCamera(), ENG::Color::Blue);
      ENG::DrawCollisionGrid(m_map.GetCollision());
    }

    // UI last, so foreground tiles never cover it. Screen-space objects ignore
    // the camera; hidden ones (the dialog box when closed) are skipped.
    ENG::RenderObjects(m_pool, b, LAYER_UI_BG, LAYER_MAX);
  }

  /// Own methods of the scene
  bool GameScene::LoadLevel()
  {
    if (!ENG::Services::Assets().LoadAtlas(ATLAS_PATH, ATLAS_KEY))
    {
      LOG_ERROR(std::string(" | << GameScene: cannot load atlas ") + ATLAS_PATH);
      return false;
    }

    auto map = IMP::TiledLoader::Load(MAP_PATH);
    if (!map)
    {
      LOG_ERROR(std::string(" | << GameScene: cannot load map ") + MAP_PATH);
      return false;
    }

    // Drawable layers + collision grid, resolved with the game's layer table
    if (!m_map.Load(*map, {ATLAS_KEY}, GameLayerRules(), MAP_SCALE))
      return false;
    m_objects = std::move(map->m_objects);
    return true;
  }

  void GameScene::SpawnPlayer()
  {
    ENG::Object* player = m_pool.Get(m_playerId);
    if (!player)
      return;

    const auto feet = FindSpawnPoint(m_map.GetCollision(), m_objects);
    if (!feet)
    {
      LOG_ERROR(" | << GameScene: no free cell to spawn the player");
      return;
    }
    
    // Feet on the spawn point: the bottom center of the box.
    const ENG::Vector2 pos = {feet->x - PLAYER_SIZE.x * 0.5f, feet->y - PLAYER_SIZE.y};
    player->SetPosition(pos.x, pos.y);
    // twice: previous position = spawn too
    player->SetPosition(pos.x, pos.y);
    // render position too
    player->UpdateRenderPosition();
    if (auto* rb = player->GetComponent<ENG::IRigidBody>())
      rb->SetVelocity({0.0f, 0.0f});
    m_camera->SetPosition(ClampCamera(pos + PLAYER_SIZE * 0.5f));
  }

  ENG::Vector2 GameScene::ClampCamera(const ENG::Vector2& target) const
  {
    const ENG::CollisionGrid& grid = m_map.GetCollision();
    const ENG::Vector2 mapMin = grid.GridToWorld(0.0f, 0.0f);
    const ENG::Vector2 mapMax = grid.GridToWorld(static_cast<float>(grid.GetWidth()), static_cast<float>(grid.GetHeight()));
    const ENG::Rectangle view = m_camera->GetRectCamera();
    const float halfW = view.w * 0.5f;
    const float halfH = view.h * 0.5f;

    // Inside the map on each axis; a view larger than the map keeps the map against
    // the bottom (horizontal: centered), so the extra space is sky.
    ENG::Vector2 c = target;
    if (mapMax.x - mapMin.x <= view.w)
      c.x = (mapMin.x + mapMax.x) * 0.5f;
    else
      c.x = std::clamp(c.x, mapMin.x + halfW, mapMax.x - halfW);
    if (mapMax.y - mapMin.y <= view.h)
      c.y = mapMax.y - halfH;
    else
      c.y = std::clamp(c.y, mapMin.y + halfH, mapMax.y - halfH);
    return c;
  }

  ENG::ObjectID GameScene::CreateDialogBox()
  {
    ENG::Font* font = ENG::Services::Fonts().GetFont("CabinItalic");
    if (!font)
    {
      LOG_ERROR(" | << GameScene: font 'CabinItalic' not loaded, no dialog box");
      return ENG::NULL_ID;
    }

    const ENG::Vector2 screen = ENG::Render::Get().GetCanvasSize();
    const ENG::Vector2 size{screen.x - 2.0f * DIALOG_MARGIN, DIALOG_HEIGHT};

    const ENG::ObjectID id = m_pool.Add(std::make_unique<ENG::Label>("DialogBox", size));
    auto* box = static_cast<ENG::Label*>(m_pool.Get(id));
    box->SetFont(*font);
    box->SetFontSize(DIALOG_FONT);
    box->SetColorText(ENG::Color::White);
    box->SetBackgroundColor(ENG::Color(0.05f, 0.05f, 0.1f, 0.85f));
    box->SetOffset({24.0f, 24.0f});
    box->SetPosition({DIALOG_MARGIN, screen.y - DIALOG_HEIGHT - DIALOG_MARGIN});
    box->SetTextAlign(ENG::AlignText::TEXT_ALIGN_UPL);   // after SetPosition / SetOffset
    box->SetLayer(LAYER_UI);
    box->SetRenderSpace(ENG::RenderSpace::Screen);       // fixed on screen
    box->SetVisible(false);                              // DialogRunner shows it
    return id;
  }

  ENG::ObjectID GameScene::CreatePauseLabel()
  {
    ENG::Font* font = ENG::Services::Fonts().GetFont("CabinItalic");
    if (!font)
      return ENG::NULL_ID;   // CreateDialogBox() already logged it

    const ENG::ObjectID id = m_pool.Add(std::make_unique<ENG::Label>("PauseLabel", ENG::Vector2{600.0f, 160.0f}));
    auto* label = static_cast<ENG::Label*>(m_pool.Get(id));
    label->SetFont(*font);
    label->SetFontSize(PAUSE_FONT);
    label->SetColorText(ENG::Color::White);
    label->SetText("PAUSA");
    label->SetAnchor(ENG::Anchor::Center);
    label->SetTextAlign(ENG::AlignText::TEXT_ALIGN_CENTER);
    label->SetLayer(LAYER_UI);
    label->SetVisible(false);   // SetGamePaused shows it
    return id;
  }

  void GameScene::SpawnCoins()
  {
    const ENG::CollisionGrid& grid = m_map.GetCollision();
    const float half = Coin::SIZE * 0.5f;
    for (const ENG::MapObjectData& obj : m_objects)
    {
      if (obj.m_type != "Coin")
        continue;
      // The Tiled point is the center of the coin.
      const ENG::Vector2 center = grid.GridToWorld(obj.m_gridPos.x, obj.m_gridPos.y);
      const ENG::ObjectID id = m_pool.Add(std::make_unique<Coin>(m_playerId, COIN_VALUE));
      ENG::Object* coin = m_pool.Get(id);
      coin->SetPosition(center - ENG::Vector2{half, half});
      coin->UpdateRenderPosition();
      ++m_coinsTotal;
    }
  }

  ENG::ObjectID GameScene::SpawnPushCrate(const std::string& name, const ENG::Vector2& feet, float mass, const ENG::Color& tint)
  {
    const ENG::ObjectID id = m_pool.Add(std::make_unique<ENG::Object>(name));
    ENG::Object* crate = m_pool.Get(id);
    crate->AddComponent<ENG::ISprite>(ATLAS_KEY, std::string("Crate"));
    crate->AddComponent<ENG::IColor>(tint);
    crate->AddComponent<ENG::IBoundingBox>(CRATE_SIZE);   // solid
    auto& rb = crate->AddComponent<ENG::IRigidBody>();
    rb.SetBodyType(ENG::BodyType::Dynamic);
    rb.SetGravity(GRAVITY);
    rb.SetMass(mass);
    rb.SetFriction(CRATE_FRICTION);
    crate->SetLayer(LAYER_WORLD);
    crate->SetPosition(feet - ENG::Vector2{CRATE_SIZE.x * 0.5f, CRATE_SIZE.y});
    crate->UpdateRenderPosition();
    return id;
  }

  ENG::ObjectID GameScene::CreateCoinLabel()
  {
    ENG::Font* font = ENG::Services::Fonts().GetFont("CabinItalic");
    if (!font)
      return ENG::NULL_ID;   // CreateDialogBox() already logged it

    const ENG::ObjectID id = m_pool.Add(std::make_unique<ENG::Label>("CoinLabel", ENG::Vector2{900.0f, 60.0f}));
    auto* label = static_cast<ENG::Label*>(m_pool.Get(id));
    label->SetFont(*font);
    label->SetFontSize(COIN_LABEL_FONT);
    label->SetColorText(ENG::Color::Black);
    label->SetAnchor(ENG::Anchor::TopLeft, {DIALOG_MARGIN, DIALOG_MARGIN * 0.5f});
    label->SetTextAlign(ENG::AlignText::TEXT_ALIGN_UPL);
    label->SetLayer(LAYER_UI);
    return id;
  }

  void GameScene::RefreshCoinLabel()
  {
    if (auto* l = static_cast<ENG::Label*>(m_pool.Get(m_coinLabelId)))
      l->SetText("Monedas: " + std::to_string(m_coinsPicked) + " / " + std::to_string(m_coinsTotal));
  }

  void GameScene::SetGamePaused(bool paused)
  {
    auto& clock  = ENG::Services::Clock();
    auto& timers = clock.Timers();
    clock.SetPaused(paused);

    timers.Cancel(m_pausePulse);
    m_pausePulse = ENG::NULL_TIMER;
    auto* label  = static_cast<ENG::Label*>(m_pool.Get(m_pauseLabelId));
    if (!label)
      return;
    label->SetVisible(paused);
    if (!paused)
      return;

    // Real-time tween: it keeps pulsing while the game time is stopped.
    // The label is looked up by ID every step, never kept as a pointer.
    m_pausePulse = timers.TweenFloat(
      1.0f, 0.25f, 0.6f,
      [this](float alpha)
      {
        if (auto* l = static_cast<ENG::Label*>(m_pool.Get(m_pauseLabelId)))
          l->SetColorText(ENG::Color(1.0f, 1.0f, 1.0f, alpha));
      },
      {.m_ease  = ENG::Ease::InOutSine,
       .m_loops = 0,
       .m_yoyo  = true,
       .m_time  = ENG::TimeMode::Unscaled,
       .m_owner = this});
  }

  void GameScene::StartBulletTime()
  {
    TweenTimeScale(BULLET_SCALE, SCALE_TWEEN_TIME);

    // Real time, so the slow motion lasts BULLET_SECONDS whatever the scale.
    // Pressing T again restarts the countdown.
    auto& timers = ENG::Services::Clock().Timers();
    timers.Cancel(m_bulletEnd);
    m_bulletEnd = timers.After(
      BULLET_SECONDS,
      [this]
      {
        m_bulletEnd = ENG::NULL_TIMER;
        TweenTimeScale(1.0f, SCALE_TWEEN_TIME);
      },
      {.m_owner = this, .m_time = ENG::TimeMode::Unscaled});
  }

  void GameScene::TweenTimeScale(float target, float duration)
  {
    auto& clock = ENG::Services::Clock();
    clock.Timers().Cancel(m_scaleTween);
    m_scaleTween = clock.Timers().TweenFloat(
      clock.GetTimeScale(), target, duration,
      [](float scale) { ENG::Services::Clock().SetTimeScale(scale); },
      {.m_ease       = ENG::Ease::OutQuad,
       .m_time       = ENG::TimeMode::Unscaled,
       .m_owner      = this,
       .m_onComplete = [this] { m_scaleTween = ENG::NULL_TIMER; }});
  }
}
