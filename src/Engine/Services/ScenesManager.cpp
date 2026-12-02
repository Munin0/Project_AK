// | -------------------------------
#include "ScenesManager.hpp"
// | -------------------------------
#include "Engine/Layer/Scene.hpp"
#include "Engine/Render/Render.hpp"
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
  void ScenesManager::AddScene(std::unique_ptr<Scene> scene)
  {
    auto id =scene->GetSceneID();
    if(m_scenesMap.contains(id))
    {
      LOG_ERROR(" | << Scene already in the Manager");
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
      LOG_ERROR(" | << Can't find the scene to destroy > DestroyScene: [ " + id + " ]");
      return false;
    }

    if (it->second.get() == m_sceneCurrent)
    {
      LOG_ERROR(" | << DestroyScene: can't destroy the current scene [ " + id + " ]");
      return false;
    }

    if (m_hasPending && m_pending == id)
    {
      m_pending.clear();
      m_hasPending = false;
    }

    it->second->Destroy();
    m_scenesMap.erase(it);
    return true;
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
        LOG_ERROR(" | << ChangeScene called with no pending scene");
        return false;
    }

    auto it = m_scenesMap.find(m_pending);
    if(it == m_scenesMap.end())
    {
      LOG_ERROR(" | << Scene is not in the Manager: ID[" + m_pending +"]");
      m_pending.clear();
      m_hasPending = false;
      return false;
    }

    Render::Get().GetBatcher().SetCamera2D(nullptr);
    m_sceneCurrent = it->second.get();
    m_pending.clear();
    m_hasPending = false;
    return true;
  }

  const std::string& ScenesManager::GetPendingScene(void)
  {
    return this->m_pending;
  }

  void ScenesManager::SetPendingScene(const std::string& id)
  {
    if(id == m_pending)
    {
      LOG_INFO(" | << SetPendingScene: [ "+id+" ] equal to [ " + m_pending + " ].");
      return;
    }
    m_pending.clear();
    m_pending = id;
    m_hasPending = true;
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
}
