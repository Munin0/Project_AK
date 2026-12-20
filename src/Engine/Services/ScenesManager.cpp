// | -------------------------------
#include "ScenesManager.hpp"
// | -------------------------------
#include "Engine/Layer/Scene.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Services/AssetsManager.hpp"
#include "Engine/Services/ClockManager.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Utils/Log.hpp"
// | -------------------------------
#include <algorithm>
#include <cassert>
#include <memory>
#include <string>
#include <utility>
// | -------------------------------

namespace ENG
{
  ScenesManager::ScenesManager()
  {
    m_transitions.emplace(TRANSITION_FADE, std::make_unique<FadeTransition>());
  }

  void ScenesManager::AddScene(std::unique_ptr<Scene> scene)
  {
    auto id =scene->GetSceneID();
    if(m_scenesMap.contains(id))
    {
      LOG_ERROR("Scene already in the Manager");
      return;
    }
    m_scenesMap.emplace(id,std::move(scene));
    if(m_scenesMap.size() == 1)
      m_sceneCurrent = m_scenesMap[id].get();
  }

  bool ScenesManager::DestroyScene(const std::string& id)
  {
    auto it = m_scenesMap.find(id);
    if(it == m_scenesMap.end())
    {
      LOG_ERROR("Can't find the scene to destroy > DestroyScene: [ " + id + " ]");
      return false;
    }

    if (it->second.get() == m_sceneCurrent)
    {
      LOG_ERROR("DestroyScene: can't destroy the current scene [ " + id + " ]");
      return false;
    }

    if (m_hasPending && m_pending == id)
    {
      m_pending.clear();
      m_hasPending = false;
    }

    it->second->Destroy();
    Services::Clock().Timers().CancelOwner(it->second.get());
    it->second->m_events.Clear();
    ReleaseSceneAssets(it->second.get());
    m_scenesMap.erase(it);
    return true;
  }

  void ScenesManager::PushCurrentObjects(void)
  {
    if (m_sceneCurrent && m_sceneCurrent->m_pool.HasPending())
      m_sceneCurrent->m_pool.PushObjects();
  }

  void ScenesManager::DispatchCurrentEvents(void)
  {
    if (m_sceneCurrent)
      m_sceneCurrent->m_events.Dispatch();
  }

  Scene* ScenesManager::GetCurrent()
  {    
    assert(m_sceneCurrent != nullptr && "ScenesManager: No active scene");
    return m_sceneCurrent;
  }

  bool ScenesManager::ChangeScene(void)
  { 
    if(!m_hasPending)
    {
        LOG_ERROR("ChangeScene called with no pending scene");
        return false;
    }

    auto it = m_scenesMap.find(m_pending);
    if(it == m_scenesMap.end())
    {
      LOG_ERROR("Scene is not in the Manager: ID[" + m_pending +"]");
      m_pending.clear();
      m_hasPending = false;
      return false;
    }

    Render::Get().GetBatcher().SetCamera2D(nullptr);
    // Timers of the scene that is left would call into it after its Destroy(),
    // and a pause / slow motion of that scene must not carry over.
    auto& clock = Services::Clock();
    clock.Timers().CancelOwner(m_sceneCurrent);
    // Its pending events would be delivered after its Destroy().
    if (m_sceneCurrent)
      m_sceneCurrent->m_events.Clear();
    clock.SetPaused(false);
    clock.SetTimeScale(1.0f);
    m_sceneCurrent = it->second.get();
    m_pending.clear();
    m_hasPending = false;
    return true;
  }

  bool ScenesManager::ApplyPendingScene(void)
  {
    if (!m_hasPending)
      return false;

    Scene* old = m_sceneCurrent;
    if (!ChangeScene())
      return false;

    if (old)
      old->Destroy();

    // A restart releases first, so its Init() loads them again (it is the same owner).
    if (old == m_sceneCurrent)
    {
      ReleaseSceneAssets(old);
      m_sceneCurrent->Init();
      return true;
    }
    // Otherwise after the new Init(): an asset both scenes load is kept, not read again.
    m_sceneCurrent->Init();
    ReleaseSceneAssets(old);
    return true;
  }

  void ScenesManager::ReleaseSceneAssets(Scene* scene)
  {
    if (!scene)
      return;
    const int released = Services::Assets().ReleaseOwner(scene);
    if (released > 0 && scene->m_pool.Size() > 0)
    {
      LOG_ERROR("ScenesManager: scene [ " + scene->GetSceneID() + " ] still has " +
                std::to_string(scene->m_pool.Size()) +
                " objects after Destroy(); its unloaded atlases may still be drawn by them "
                "(call m_pool.Clear() in Destroy())");
    }
  }

  const std::string& ScenesManager::GetPendingScene(void)
  {
    return this->m_pending;
  }

  void ScenesManager::SetPendingScene(const std::string& id, const TransitionOptions& options)
  {
    if(m_hasPending && id == m_pending)
    {
      LOG_INFO("SetPendingScene: [ " + id + " ] is already pending.");
      return;
    }
    m_pending        = id;
    m_pendingOptions = options;
    m_hasPending     = true;
  }

  // | --------------------- Transitions
  bool ScenesManager::UpdateTransition(float dt)
  {
    switch (m_transitionState)
    {
      case TransitionState::Idle:
        return m_hasPending && StartTransition();

      case TransitionState::Out:
      {
        m_transitionElapsed += dt;
        if (m_transitionElapsed < m_transitionOut)
          return false;
        // Fully covered: change now. If DestroyScene() cancelled the request,
        // there is nothing to apply and the same scene is uncovered.
        const bool changed = m_hasPending && ApplyPendingScene();
        m_transitionState   = TransitionState::Hold;
        m_transitionElapsed = 0.0f;
        return changed;
      }

      case TransitionState::Hold:
        // The frame of the change (its Init() may have loaded files) is not counted.
        m_transitionState   = TransitionState::In;
        m_transitionElapsed = 0.0f;
        return false;

      case TransitionState::In:
        m_transitionElapsed += dt;
        if (m_transitionElapsed >= m_transitionIn)
          EndTransition();
        return false;
    }
    return false;
  }

  bool ScenesManager::StartTransition(void)
  {
    const std::string& name =
      m_pendingOptions.m_transition.empty() ? m_defaultTransition : m_pendingOptions.m_transition;

    SceneTransition* transition = nullptr;
    if (name != TRANSITION_NONE)
    {
      if (auto it = m_transitions.find(name); it != m_transitions.end())
        transition = it->second.get();
      else
        LOG_ERROR("ScenesManager: unknown transition '" + name + "', changing at once");
    }

    // An unknown ID is not faded to: ApplyPendingScene() reports it and clears the request.
    if (!transition || !m_scenesMap.contains(m_pending))
      return ApplyPendingScene();

    const float outTime = m_pendingOptions.m_outTime >= 0.0f ? m_pendingOptions.m_outTime : transition->m_outTime;
    const float inTime  = m_pendingOptions.m_inTime >= 0.0f ? m_pendingOptions.m_inTime : transition->m_inTime;
    if (outTime <= 0.0f && inTime <= 0.0f)
      return ApplyPendingScene();

    m_transition        = transition;
    m_transitionOut     = std::max(0.0f, outTime);
    m_transitionIn      = std::max(0.0f, inTime);
    m_transitionElapsed = 0.0f;
    m_transitionState   = TransitionState::Out;
    m_transition->OnBegin(m_sceneCurrent ? m_sceneCurrent->GetSceneID() : std::string{}, m_pending);
    PollEvent::Get().SetInputBlocked(true);
    return false;
  }

  void ScenesManager::EndTransition(void)
  {
    m_transition        = nullptr;
    m_transitionState   = TransitionState::Idle;
    m_transitionElapsed = 0.0f;
    PollEvent::Get().SetInputBlocked(false);
  }

  void ScenesManager::RenderTransition(Batch& b)
  {
    if (!m_transition)
      return;

    TransitionPhase phase = TransitionPhase::Out;
    float           t     = 1.0f;
    switch (m_transitionState)
    {
      case TransitionState::Out:
        t = m_transitionOut > 0.0f ? m_transitionElapsed / m_transitionOut : 1.0f;
        break;
      case TransitionState::Hold:
        break;
      case TransitionState::In:
        phase = TransitionPhase::In;
        t     = m_transitionIn > 0.0f ? m_transitionElapsed / m_transitionIn : 1.0f;
        break;
      case TransitionState::Idle:
        return;
    }

    Camera2D* camera = b.GetCamera2D();
    b.SetCamera2D(nullptr);
    b.SetMaterial(nullptr);
    m_transition->Draw(b, Render::Get().GetCanvasView(), phase, std::clamp(t, 0.0f, 1.0f));
    b.SetCamera2D(camera);
  }

  bool ScenesManager::AddTransition(const std::string& name, std::unique_ptr<SceneTransition> transition)
  {
    if (name.empty() || name == TRANSITION_NONE || !transition)
    {
      LOG_ERROR("ScenesManager::AddTransition: invalid name '" + name + "' or null transition");
      return false;
    }
    if (m_transitions.contains(name))
    {
      LOG_ERROR("ScenesManager::AddTransition: '" + name + "' is already registered");
      return false;
    }
    m_transitions.emplace(name, std::move(transition));
    return true;
  }

  SceneTransition* ScenesManager::GetTransition(const std::string& name)
  {
    auto it = m_transitions.find(name);
    return it == m_transitions.end() ? nullptr : it->second.get();
  }

  bool ScenesManager::SetDefaultTransition(const std::string& name)
  {
    if (name != TRANSITION_NONE && !m_transitions.contains(name))
    {
      LOG_ERROR("ScenesManager::SetDefaultTransition: '" + name + "' is not registered");
      return false;
    }
    m_defaultTransition = name;
    return true;
  }

  bool ScenesManager::GetCheckScene(const std::string& id)
  {
    return m_scenesMap.contains(id);
  }

  bool ScenesManager::HasPendingScene(void) const
  {
    return m_hasPending; 
  }

  std::vector<std::string> ScenesManager::GetSceneIDs(void) const
  {
    std::vector<std::string> ids;
    ids.reserve(m_scenesMap.size());
    for (const auto& [id, scene] : m_scenesMap)
      ids.push_back(id);
    std::sort(ids.begin(), ids.end());
    return ids;
  }

  std::string ScenesManager::FindSceneID(const void* scene) const
  {
    for (const auto& [id, owned] : m_scenesMap)
    {
      if (owned.get() == scene)
        return id;
    }
    return {};
  }
}
