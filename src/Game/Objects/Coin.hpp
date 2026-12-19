// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Events/EventQueue.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Object/ObjectID.hpp"
#include "Engine/Render/Batching/Batch.hpp"
// | -------------------------------

namespace APP
{
  /**
   * @brief A coin the player picks up by touching it (event demo).
   *
   * Its IBoundingBox is a trigger: ENG::PhysicsWorld publishes ENG::TriggerEnter when a
   * body enters it. The coin listens to that event (subscribed in OnStart; the
   * Subscription dies with the coin), and when the body is the player it publishes
   * CoinPicked and removes itself. It knows nothing about who listens (score, HUD...).
   * Drawn as a yellow circle.
   */
  class Coin : public ENG::Object
  {
    public:
      /// @brief Diameter of the coin, in world units.
      static constexpr float SIZE = 10.0f;

      /**
       * @param[in] playerId Who can pick it up.
       * @param[in] value    What it is worth (sent in CoinPicked).
       */
      Coin(ENG::ObjectID playerId, int value);

      void OnStart(void) override;
      void Draw(ENG::Batch& b) const override;

    private:
      ENG::ObjectID     m_playerId;
      int               m_value;
      ENG::Subscription m_onTrigger;   ///< TriggerEnter; reset when the coin is destroyed.
  };
}
