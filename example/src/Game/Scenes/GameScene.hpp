// | ------------------------------------ |
#pragma once
// | ------------------------------------ |
#include "Engine/Events/EventQueue.hpp"
#include "Engine/GUI/Label.hpp"
#include "Engine/Layer/Scene.hpp"
#include "Engine/Map/MapData.hpp"
#include "Engine/Map/SceneMap.hpp"
#include "Engine/Object/ObjectID.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Physics/PhysicsSystem.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Light/Lighting.hpp"
#include "Engine/Services/TimerManager.hpp"
#include "Engine/Utils/Vector2.hpp"
// | ------------------------------------ |
#include "Game/Components/Platformer.hpp"
#include "Game/Dialog/DialogRunner.hpp"
// | ------------------------------------ |
#include <string>
#include <vector>
// | ------------------------------------ |

namespace APP
{
  /**
   * @brief Game scene, where everything is tested: a player on the map.
   *
   * Map pipeline: Tiled -> IMP::TiledLoader -> MapData -> SceneMap::Load(GameLayerRules())
   * -> TileMap (draw) + CollisionGrid (m_map.GetCollision()).
   *
   * Controls:
   * - WASD / arrows: move the player. It collides with the solid cells.
   * - G: show / hide the collision cells.
   * - E: start the test dialog / advance it (the player does not move while it is open).
   * - P: pause / resume (game time stops; the "PAUSA" label keeps pulsing in real time).
   * - T: bullet time: slow motion for 2 real seconds (tweens of the time scale + a timer).
   * - L: day / night. By night the player has a torch and the coins shine (ENG::Lighting).
   * - Coins (map objects of type "Coin"): trigger boxes, touch them to pick them up.
   * - Crates next to the spawn: Dynamic bodies the player pushes (the heavy one, slower).
   * - Backspace: back to the main menu.
   */
  class GameScene : public ENG::Scene
  {
    public:
      GameScene(const std::string& id);

      // | Scene interface
      void Init(void)               override;
      void Destroy(void)            override;
      void Inputs(float dt)         override;
      void Update(float dt)         override;
      void UpdateFixed(float dt)    override;
      void Render(ENG::Batch& b)  override;

    private:
      // | Own methods of the scene
      /// @brief Loads the atlas and the map into the scene.
      bool LoadLevel();

      /// @brief Places the player on the spawn point of the map (see FindSpawnPoint()).
      void SpawnPlayer();

      /// @brief Creates the dialog box: a hidden Label in the pool (Screen space, UI layer).
      /// @return Its ObjectID, or NULL_ID if the font is missing.
      ENG::ObjectID CreateDialogBox();

      /// @brief Creates the "PAUSA" label: hidden, Screen space, centered.
      /// @return Its ObjectID, or NULL_ID if the font is missing.
      ENG::ObjectID CreatePauseLabel();

      /// @brief Creates a Coin on every map object of type "Coin" (placed in Tiled).
      void SpawnCoins();

      /**
       * @brief Creates a pushable crate: Dynamic body, gravity, ground friction.
       *
       * @param[in] name    Object name.
       * @param[in] feet    World position of the bottom center.
       * @param[in] mass    IRigidBody mass (the player has 1).
       * @param[in] tint    Sprite color.
       * @return Its ObjectID.
       */
      ENG::ObjectID SpawnPushCrate(const std::string& name, const ENG::Vector2& feet, float mass, const ENG::Color& tint);

      /// @brief Creates the coin counter: Screen space, top-left corner.
      /// @return Its ObjectID, or NULL_ID if the font is missing.
      ENG::ObjectID CreateCoinLabel();

      /// @brief Writes "Monedas: picked / total" in the coin counter.
      void RefreshCoinLabel();

      /// @brief Pauses / resumes the game time and shows the pulsing "PAUSA" label.
      void SetGamePaused(bool paused);

      /// @brief Slow motion for a while: tweens the time scale down, a timer brings it back.
      void StartBulletTime();

      /// @brief The night falls, or the day comes, little by little.
      void SetNight(bool night);

      /// @brief Tweens the time scale to @p target in real time (replaces the running one).
      void TweenTimeScale(float target, float duration);
      /**
       * @brief Puts the camera's Y so a level shorter than the view stays
       *        against the bottom of the screen.
       *
       * Only what the camera clamp leaves to the game: on an axis where the
       * view does not fit, the clamp does nothing. Call it after Follow() /
       * SetPosition().
       */
      void KeepLevelAtBottom(void);

    private:
      /// @brief The level: tile layers + collision grid.
      ENG::SceneMap                   m_map;
      /// @brief Movement, map / body collision and triggers (Step in UpdateFixed).
      ENG::PhysicsWorld               m_physics;
      std::vector<ENG::MapObjectData> m_objects;
      ENG::ObjectID                   m_playerId      = ENG::NULL_ID;
      /// @brief Player input, filled in Inputs() and used by the next fixed step.
      PlatformerInput                 m_input;

      /// @brief Sprite transform demo: a crate that spins (angle, pivot, scale).
      ENG::ObjectID                   m_spinCrateId   = ENG::NULL_ID;

      /// @brief Runs the conversations; its box is a Label in m_pool.
      DialogRunner                    m_dialog;
      /// @brief Event demo: listens to DialogFinished (subscribed in Init, reset in Destroy).
      ENG::Subscription               m_onDialogFinished;

      // | Coins demo (events): Coin publishes CoinPicked, the scene listens
      ENG::ObjectID                   m_coinLabelId  = ENG::NULL_ID;
      int                             m_coinsTotal   = 0;   ///< Coins created by SpawnCoins().
      int                             m_coinsPicked  = 0;
      int                             m_score        = 0;   ///< Sum of CoinPicked::m_value.
      ENG::TimerID                    m_coinFlash    = ENG::NULL_TIMER;   ///< Counter flash.
      ENG::Subscription               m_onCoinScore;   ///< Counts, updates the HUD, ends the level.
      ENG::Subscription               m_onCoinFlash;   ///< Flashes the counter (independent).
      ENG::Subscription               m_onAllCoins;    ///< Reacts to AllCoinsCollected.
      /// @brief Logs when the player starts touching a crate (CollisionEnter demo).
      ENG::Subscription               m_onCollision;

      // | Lights demo
      ENG::Lighting                   m_lighting;
      bool                            m_night     = false;
      float                           m_darkness  = 0.0f;   ///< 0 = day, 1 = night.
      ENG::TimerID                    m_nightfall = ENG::NULL_TIMER;

      // | Time demo (pause / bullet time)
      ENG::ObjectID                   m_pauseLabelId = ENG::NULL_ID;
      ENG::TimerID                    m_pausePulse   = ENG::NULL_TIMER;   ///< Label alpha, real time.
      ENG::TimerID                    m_scaleTween   = ENG::NULL_TIMER;   ///< Time scale, real time.
      ENG::TimerID                    m_bulletEnd    = ENG::NULL_TIMER;   ///< Ends the bullet time.
  };
}
