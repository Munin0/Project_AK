// | -------------------------------
#include "PoolSystems.hpp"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Debug/DebugView.hpp"
#include "Engine/Inputs/Mouse.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Object/ObjectID.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Batching/RenderEntry.hpp"
#include "Engine/Render/Camera/Camera2D.hpp"
#include "Engine/Render/Light/Lighting.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Render/RenderSpace.hpp"
#include "Engine/Services/ClockManager.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Services/TimeMode.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <cstdint>
#include <vector>
// | -------------------------------

namespace ENG
{
  namespace // Private Methods for the PoolSystems archive.
  {
    /// @brief Shared body of both RenderObjects(); @p includeMax draws maxLayer too.
    void DrawRange(ObjectPool& pool, Batch& b, uint8_t minLayer, uint8_t maxLayer, bool includeMax)
    {
      // World objects use the active camera, Screen objects none (fixed on screen).
      // SetCamera2D() only flushes when the camera really changes, and the queue
      // is grouped by space inside each layer, so this costs a few flushes per frame.
      Camera2D* worldCamera = b.GetCamera2D();
      for (const RenderEntry& entry : pool.Sort())
      {
        if (entry.m_layer < minLayer)
          continue;
        if (entry.m_layer > maxLayer || (entry.m_layer == maxLayer && !includeMax))
          break;   // the queue is sorted by layer

        Object* obj = pool.Get(entry.m_id);   // nullptr if removed
        if (!obj || !obj->IsVisible() || DebugView::IsLayerHidden(entry.m_layer))
          continue;

        b.SetCamera2D(entry.m_space == RenderSpace::World ? worldCamera : nullptr);
        b.SetMaterial(entry.m_shader);
        obj->Draw(b);
      }
      b.SetCamera2D(worldCamera);   // what comes next (tile maps...) is in the world again
      b.SetMaterial(nullptr);
    }
  }

  void UpdateObjects(ObjectPool& pool, float dt)
  {
    // The ID list does not change while we walk it: Add() / Remove() from an
    // Update are deferred to PushObjects(). Get() is nullptr for a removed one.
    const float unscaledDt = Services::Clock().GetUnscaledDT();
    for (ObjectID id : pool.GetAllIDs())
      if (Object* obj = pool.Get(id))
        obj->Update(obj->GetTimeMode() == TimeMode::Unscaled ? unscaledDt : dt);
  }

  void UpdateObjectsFixed(ObjectPool& pool, float dt)
  {
    // Every previous position first, so an UpdateFixed that moves another
    // object does not lose that object's interpolation start.
    for (ObjectID id : pool.GetAllIDs())
      if (Object* obj = pool.Get(id))
        obj->UpdateRenderPosition();
    for (ObjectID id : pool.GetAllIDs())
      if (Object* obj = pool.Get(id))
        obj->UpdateFixed(dt);
  }

  void DispatchPointer(ObjectPool& pool)
  {
    // Screen objects live in canvas units; the camera works with window pixels.
    const Vector2   windowMouse = GetMousePosition();
    const Vector2   screenMouse = Render::Get().WindowToCanvas(windowMouse);
    const Camera2D* camera      = Render::Get().GetBatcher().GetCamera2D();
    const Vector2   worldMouse  = camera ? camera->ScreenToWorld(windowMouse) : screenMouse;

    // Copy of the order: Sort() returns a cached queue that is rebuilt when a
    // callback changes an object's layer / space / shader (or calls Sort()).
    const std::vector<RenderEntry> queue = pool.Sort();
    // An object above already covers the pointer; the debug UI covers everything.
    bool covered = PollEvent::Get().IsMouseCaptured();
    for (auto it = queue.rbegin(); it != queue.rend(); ++it)   // top layer first
    {
      Object* obj = pool.Get(it->m_id);   // nullptr if removed (also by a callback above)
      if (!obj || !obj->IsVisible())
        continue;
      const Vector2& mouse = it->m_space == RenderSpace::World ? worldMouse : screenMouse;
      obj->OnPointer(mouse, covered);
      if (!covered && obj->IsAlive() && obj->CoversPointer(mouse))
        covered = true;
    }
  }

  void RenderObjects(ObjectPool& pool, Batch& b)
  {
    DrawRange(pool, b, 0, 255, true);
  }

  void RenderObjects(ObjectPool& pool, Batch& b, uint8_t minLayer, uint8_t maxLayer)
  {
    DrawRange(pool, b, minLayer, maxLayer, false);
  }

  void CollectLights(ObjectPool& pool, Lighting& lighting)
  {
    for (ObjectID id : pool.GetAllIDs())
    {
      const Object* obj = pool.Get(id);
      if (!obj || !obj->IsVisible() || obj->GetRenderSpace() != RenderSpace::World)
        continue;
      const auto* component = obj->GetComponent<ILight>();
      if (!component || !component->m_on)
        continue;
      Light light = component->m_light;
      light.m_position += obj->GetRenderPosition();
      light.m_angle    += obj->GetRenderAngle();
      lighting.Add(light);
    }
  }
}
