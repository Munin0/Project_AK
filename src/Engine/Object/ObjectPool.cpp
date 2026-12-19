// | -------------------------------
#include "ObjectPool.hpp"
// | -------------------------------
#include "Engine/Object/Object.hpp"
#include "Engine/Object/ObjectID.hpp"
#include "Engine/Render/Batching/RenderEntry.hpp"
#include "Engine/Utils/Log.hpp"
// | -------------------------------
#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>
// | -------------------------------

namespace ENG
{
  const std::vector<RenderEntry>& ObjectPool::Sort()
  {
    if (m_sortedQueue)
    {
      for (const RenderEntry& e : m_renderQueue)
      {
        const Object* obj = Find(e.m_id);
        if (!obj || obj->GetLayer() != e.m_layer || obj->GetRenderSpace() != e.m_space || obj->GetShader() != e.m_shader)
        {
          m_sortedQueue = false;
          break;
        }
      }
    }

    if (!m_sortedQueue)
    {
      m_renderQueue.clear();
      for (size_t i = 0; i < m_dense.size(); ++i)
      {
        const Object* obj = m_dense[i].get();
        m_renderQueue.push_back({ m_denseID[i], obj->GetLayer(), obj->GetRenderSpace(), obj->GetShader()});
      }

      std::stable_sort(m_renderQueue.begin(), m_renderQueue.end(),
        [](const ENG::RenderEntry& a, const ENG::RenderEntry& b)
      {
        // layer -> space -> shader: inside a layer, World and Screen objects are
        // grouped, so the camera only changes (and flushes) once per group.
        // The ObjectID breaks ties, so the order does not depend on the
        // storage order, which EraseNow() changes with swap-and-pop.
        if (a.m_layer != b.m_layer)
          return a.m_layer < b.m_layer;
        if (a.m_space != b.m_space)
          return a.m_space < b.m_space;
        if (a.m_shader != b.m_shader)
          return a.m_shader < b.m_shader;
        return a.m_id < b.m_id;
      });
      m_sortedQueue = true;
    }

    // | LayerSort::Y: the World objects of those layers move, so their range of the
    // queue is re-sorted by feet every call. The queue is already almost in order
    // from the last call, so the insertion sort is close to linear.
    if (HasYSortLayers())
    {
      const std::size_t count = m_renderQueue.size();
      std::size_t i = 0;
      while (i < count)
      {
        const RenderEntry& first = m_renderQueue[i];
        std::size_t end = i + 1;
        while (end < count && m_renderQueue[end].m_layer == first.m_layer && m_renderQueue[end].m_space == first.m_space)
          ++end;

        if (first.m_space == RenderSpace::World && m_layerSort[first.m_layer] == LayerSort::Y)
        {
          for (std::size_t k = i; k < end; ++k)
          {
            const Object* obj = Find(m_renderQueue[k].m_id);
            m_renderQueue[k].m_sortY = obj ? obj->GetSortY() : 0.0f;
          }
          auto before = [](const RenderEntry& a, const RenderEntry& b)
          {
            return a.m_sortY != b.m_sortY ? a.m_sortY < b.m_sortY : a.m_id < b.m_id;
          };
          for (std::size_t k = i + 1; k < end; ++k)
          {
            RenderEntry moving = m_renderQueue[k];
            std::size_t j = k;
            while (j > i && before(moving, m_renderQueue[j - 1]))
            {
              m_renderQueue[j] = m_renderQueue[j - 1];
              --j;
            }
            m_renderQueue[j] = moving;
          }
        }
        i = end;
      }
    }
    return m_renderQueue;
  }

  bool ObjectPool::HasYSortLayers() const
  {
    for (LayerSort s : m_layerSort)
      if (s == LayerSort::Y)
        return true;
    return false;
  }

  ObjectID ObjectPool::Add(std::unique_ptr<Object> obj)
  {
    if (!obj)
    {
      LOG_ERROR(" | << ObjectPool::Add with a null object");
      return NULL_ID;
    }

    const ObjectID id = m_nextID++;
    obj->m_pool = this;
    obj->m_id   = id;
    m_toAdd.push_back({id, std::move(obj)});
    return id;
  }

  Object* ObjectPool::Get(ObjectID id)
  {
    if (Object* obj = Find(id))
      return obj->IsAlive() ? obj : nullptr;
    // Added but not pushed yet: found too, so it can be set up right after Add().
    for (PendingAdd& p : m_toAdd)
      if (p.m_id == id)
        return p.m_obj->IsAlive() ? p.m_obj.get() : nullptr;
    return nullptr;
  }

  void ObjectPool::Remove(ObjectID id)
  {
    Object* obj = Get(id);
    if (!obj)
      return;   // no such object, or already removed
    // Skipped from now on (Get() returns nullptr, the pool systems check
    // IsAlive()); OnDestroy() and the real removal wait for PushObjects().
    obj->m_alive = false;
    m_toRemove.push_back(id);
  }

  void ObjectPool::PushObjects(void)
  {
    if (m_pushing)
    {
      LOG_ERROR(" | << ObjectPool::PushObjects called from an OnStart / OnDestroy; ignored");
      return;
    }
    m_pushing = true;

    for (int pass = 0; pass < MAX_PUSH_PASSES && HasPending(); ++pass)
    {
      // 1. Removes. An OnDestroy() may add / remove more: they go to the
      //    (new) pending lists and are applied in the next pass.
      const std::vector<ObjectID> removed = std::exchange(m_toRemove, {});
      for (ObjectID id : removed)
      {
        if (DropPending(id))
          continue;   // added and removed before being pushed: it never started
        if (Object* obj = Find(id))
        {
          obj->RunDestroy();
          EraseNow(id);
        }
      }

      // 2. Adds: all of them enter the pool first, then each one starts, so an
      //    OnStart() can Get() another object added in the same frame.
      std::vector<PendingAdd> added = std::exchange(m_toAdd, {});
      for (PendingAdd& p : added)
        InsertNow(p.m_id, std::move(p.m_obj));
      for (const PendingAdd& p : added)
      {
        Object* obj = Find(p.m_id);
        if (obj && obj->IsAlive())   // removed by an earlier OnStart(): never starts
          obj->RunStart();
      }
    }

    if (HasPending())
      LOG_ERROR(" | << ObjectPool::PushObjects: OnStart / OnDestroy keep adding or removing objects after "
                + std::to_string(MAX_PUSH_PASSES) + " passes; the rest waits for the next push");
    m_pushing = false;
  }

  void ObjectPool::Clear()
  {
    // OnDestroy() first, while every object can still Get() the others. The
    // dense list does not change meanwhile: Add() / Remove() only write to the
    // pending lists, which are dropped below.
    for (size_t i = 0; i < m_dense.size(); ++i)
      m_dense[i]->RunDestroy();

    m_dense.clear();
    m_denseID.clear();
    m_sparse.clear();
    m_toAdd.clear();
    m_toRemove.clear();
    m_renderQueue.clear();
    m_sortedQueue = false;
  }

  // | ====================================================== |
  // | Private                                                |
  // | ====================================================== |
  Object* ObjectPool::Find(ObjectID id) const
  {
    auto it = m_sparse.find(id);
    if (it == m_sparse.end())
      return nullptr;
    return m_dense[it->second].get();
  }

  void ObjectPool::InsertNow(ObjectID id, std::unique_ptr<Object> obj)
  {
    m_sparse[id] = m_dense.size();
    m_dense.push_back(std::move(obj));
    m_denseID.push_back(id);
    m_sortedQueue = false;
  }

  void ObjectPool::EraseNow(ObjectID id)
  {
    auto it = m_sparse.find(id);
    if (it == m_sparse.end())
      return;

    const size_t index     = it->second;
    const size_t lastIndex = m_dense.size() - 1;

    std::swap(m_dense[index],   m_dense[lastIndex]);
    std::swap(m_denseID[index], m_denseID[lastIndex]);

    if (index != lastIndex)
      m_sparse[m_denseID[index]] = index;

    m_dense.pop_back();
    m_denseID.pop_back();
    m_sparse.erase(id);
    m_sortedQueue = false;
  }

  bool ObjectPool::DropPending(ObjectID id)
  {
    auto it = std::find_if(m_toAdd.begin(), m_toAdd.end(),
                           [id](const PendingAdd& p) { return p.m_id == id; });
    if (it == m_toAdd.end())
      return false;
    m_toAdd.erase(it);
    return true;
  }
}
