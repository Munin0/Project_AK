// | -------------------------------
#include "Coin.hpp"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Events/EventQueue.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Physics/PhysicsEvents.hpp"
#include "Engine/Render/Batching/Drawer.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Layers.hpp"
// | -------------------------------
#include "Game/Events/GameEvents.hpp"
// | -------------------------------

namespace
{
  const ENG::Color COIN_COLOR   = ENG::Color(1.0f, 0.82f, 0.1f, 1.0f);
  const ENG::Color COIN_OUTLINE = ENG::Color(0.6f, 0.4f, 0.0f, 1.0f);
}

namespace APP
{
  Coin::Coin(ENG::ObjectID playerId, int value)
    : ENG::Object{"Coin"}, m_playerId{playerId}, m_value{value}
  {
    // Trigger: detected by the physics, never pushes. No IRigidBody needed.
    AddComponent<ENG::IBoundingBox>(ENG::Vector2{SIZE, SIZE}, true);
    SetLayer(LAYER_WORLD);
    // It shines by night (GameScene turns the lights on).
    AddComponent<ENG::ILight>(ENG::Light{.m_position = {SIZE * 0.5f, SIZE * 0.5f}, .m_radius = 45.0f, .m_color = COIN_COLOR, .m_glow = 0.35f});
  }

  void Coin::OnStart(void)
  {
    ENG::Object::OnStart();
    ENG::EventQueue* events = GetEvents();
    if (!events)
      return;

    // Every coin gets every TriggerEnter: it keeps only its own, with the player.
    m_onTrigger = events->Subscribe<ENG::TriggerEnter>([this](const ENG::TriggerEnter& e)
    {
      if (e.m_trigger != GetID() || e.m_other != m_playerId || !IsAlive())
        return;
      // Published from a listener: delivered in a later pass of this same Dispatch.
      if (ENG::EventQueue* q = GetEvents())
        q->Publish(CoinPicked{m_playerId, m_value});
      GetPool()->Remove(GetID());   // deferred: the coin (and m_onTrigger) go at the push
    });
  }

  void Coin::Draw(ENG::Batch& b) const
  {
    b.SetMaterial(nullptr);
    const float        radius = SIZE * 0.5f;
    const ENG::Vector2 center = GetRenderPosition() + ENG::Vector2{radius, radius};
    ENG::Drawer::DrawCircle(center, radius, COIN_COLOR, 16);
    ENG::Drawer::DrawCircleOutline(center, radius, COIN_OUTLINE, 1.0f, 16);
  }
}
