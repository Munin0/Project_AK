// | ------------------------------------ |
#pragma once
// | ------------------------------------ |
#include "Engine/Object/Object.hpp"
#include "Engine/Object/ObjectID.hpp"
#include "Engine/Render/Batching/RenderEntry.hpp"
// | ------------------------------------ |
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>
// | ------------------------------------ |

namespace ENG
{
  class EventQueue;

  /**
   * @brief Owns the objects of the world and gives access to them by ID.
   *
   * ObjectPool stores its objects contiguously (a "dense" list) and keeps a
   * map from each ObjectID to the position of its object (a "sparse" map).
   * This makes looking up objects fast and keeps iteration over all the
   * objects cache-friendly.
   *
   * Adds and removes are deferred: Add() and Remove() only write down the
   * change, and PushObjects() applies them. The Engine calls PushObjects() on
   * the current scene's pool at fixed points of the frame, where nobody is
   * iterating over the pool (see ScenesManager::PushCurrentObjects), so any
   * loop over GetAllIDs() or Sort() can call Add() / Remove() safely: the list
   * it walks never changes under it.
   *
   * Object lifecycle:
   * - Add(): the object gets its ID (Object::GetID()) and Get() already finds
   *   it, so it can be set up right away; it is not updated, drawn nor given
   *   the pointer yet.
   * - PushObjects(): it enters the pool and Object::OnStart() is called, before
   *   its first Update / UpdateFixed / Draw.
   * - Remove(): from that moment Get() returns nullptr for it and the pool
   *   systems skip it (Object::IsAlive() is false), but it stays in memory.
   * - PushObjects(): Object::OnDestroy() is called and it is destroyed.
   * - Clear(): OnDestroy() on every started object, then everything is destroyed.
   *
   * The objects live on the heap (std::unique_ptr), so they never move in
   * memory: a pointer from Get() stays valid until the object is destroyed by
   * PushObjects() / Clear(). Between frames keep the ObjectID, not the pointer.
   *
   * It also builds a render queue (see Sort()) with the objects ordered by
   * layer, render space and shader, so they can be drawn in the right order
   * with few camera / material changes.
   *
   * Usage:
   * @code
   * ENG::ObjectID id = m_pool.Add(std::make_unique<ENG::Object>("player"));
   * m_pool.Get(id)->SetPosition(10.0f, 20.0f);   // set up before it starts
   * // ... the Engine calls PushObjects(): OnStart(), then Update() every frame
   * m_pool.Remove(id);                           // destroyed by the next PushObjects()
   * @endcode
   */
  class ObjectPool
  {
    public:
      /// @brief Default constructor.
      ObjectPool() = default;

      /// @brief Objects know their pool (Object::GetPool()), so the pool can not be copied or moved.
      ObjectPool(const ObjectPool&) = delete;
      ObjectPool& operator=(const ObjectPool&) = delete;

      /**
       * @brief Destroys the objects without calling their OnDestroy().
       *
       * Call Clear() first (usually in Scene::Destroy()) for OnDestroy() to run.
       */
      ~ObjectPool() = default;

      /**
       * @brief Returns the render queue, sorted for drawing.
       *
       * The entries are ordered by layer (ascending) and, within the same
       * layer, by render space and then by shader, so objects that use the
       * same camera and shader are drawn together. Entries with the same
       * layer, space and shader are ordered by ObjectID (creation order), so
       * the objects added later are drawn on top, and removing an object does
       * not change the order of the others.
       *
       * The queue is cached: it is rebuilt after PushObjects() / Clear()
       * changed the pool, or when an object's layer, render space or shader no
       * longer matches its entry (checked on every call). It holds the objects
       * of the pool only (not the pending ones), removed ones included until
       * PushObjects(): check Get() for nullptr.
       *
       * @return Constant reference to the sorted render queue. It is
       *         invalidated by the next call to Sort() that rebuilds it.
       */
      const std::vector<RenderEntry>& Sort();

      /**
       * @brief Adds an object to the pool (deferred).
       *
       * The pool takes ownership of the object and gives it its ID and pool
       * (Object::GetID() / GetPool()). Get() finds it at once, but it enters
       * the pool, and gets OnStart(), at the next PushObjects(). Safe to call
       * from anywhere, also from an Update or a loop over the pool.
       *
       * @param[in] obj Object to add. It must not be nullptr.
       * @return The ID given to the object, or NULL_ID if obj is nullptr (logged).
       */
      ObjectID Add(std::unique_ptr<Object> obj);

      /**
       * @brief Returns an object by ID.
       *
       * Finds the objects of the pool and the ones added but not pushed yet.
       *
       * @param[in] id ID of the object.
       * @return Pointer to the object, or nullptr if there is no object with
       *         that ID or it was removed (Remove()). The object is owned by
       *         the pool and the pointer becomes invalid when it is destroyed.
       */
      Object* Get(ObjectID id);

      /**
       * @brief Returns the IDs of the objects in the pool.
       *
       * The IDs are in the internal storage order, which is not necessarily
       * the order in which the objects were added. Objects added but not
       * pushed yet are not in the list; removed ones still are until
       * PushObjects(), and Get() returns nullptr for them.
       *
       * @return Constant reference to the list of IDs. Only PushObjects() and
       *         Clear() change it, so it can be iterated while calling Add()
       *         and Remove().
       */
      const std::vector<ObjectID>& GetAllIDs() const
      {
        return m_denseID;
      }

      /**
       * @brief Removes an object (deferred).
       *
       * From now on Get() returns nullptr for it and the pool systems skip it;
       * it gets OnDestroy() (if it had started) and is destroyed at the next
       * PushObjects(). An object removed before it was pushed is dropped
       * without OnStart() / OnDestroy(). Does nothing if there is no object
       * with that ID or it was already removed. Safe to call from anywhere,
       * also from the object's own Update.
       *
       * @param[in] id ID of the object to remove.
       */
      void Remove(ObjectID id);

      /**
       * @brief Applies the pending adds and removes.
       *
       * First the removes (OnDestroy(), then the object is destroyed), then
       * the adds (all of them enter the pool, then each one gets OnStart(),
       * so an OnStart() can Get() an object added in the same frame). If an
       * OnStart() / OnDestroy() adds or removes more objects, they are applied
       * in further passes (at most MAX_PUSH_PASSES; what is left waits for the
       * next call, with an error logged).
       *
       * Called by the Engine on the current scene's pool; a pool that is not
       * a scene's m_pool needs its owner to call it. It must not be called
       * from inside a loop over the pool.
       */
      void PushObjects(void);

      /// @brief Whether there are adds or removes waiting for PushObjects().
      bool HasPending(void) const
      {
        return !m_toAdd.empty() || !m_toRemove.empty();
      }

      /**
       * @brief Removes and destroys every object of the pool, at once.
       *
       * OnDestroy() is called on every started object first (they can still
       * Get() each other), then all the objects, the pending ones included,
       * are destroyed. Objects added from an OnDestroy() are dropped too.
       *
       * The ID counter is kept, so an old ObjectID never points to a new
       * object. The cached render queue is emptied too. It must not be called
       * from inside a loop over the pool.
       */
      void Clear();

      /**
       * @brief Forces the render queue to be rebuilt on the next Sort().
       *
       * Optional: Sort() already notices layer, render space and shader
       * changes, and PushObjects() / Clear() invalidate it on their own.
       */
      void InvalidateQueue()
      {
        m_sortedQueue = false;
      }

      /**
       * @brief How the objects of draw layer @p layer are ordered (see LayerSort).
       *
       * With LayerSort::Y, Sort() orders the World objects of that layer by
       * Object::GetSortY() on every call (they move), lowest first; ties keep the
       * ObjectID order. The pointer (DispatchPointer) follows the same order.
       *
       * @code
       * m_pool.SetLayerSort(LAYER_WORLD, ENG::LayerSort::Y);   // top-down: feet decide
       * @endcode
       */
      void SetLayerSort(uint8_t layer, LayerSort sort)
      {
        m_layerSort[layer] = sort;
        m_sortedQueue      = false;
      }

      /// @brief The LayerSort of draw layer @p layer (Default unless set).
      LayerSort GetLayerSort(uint8_t layer) const { return m_layerSort[layer]; }

      /**
       * @brief Returns the number of objects in the pool.
       * @return The number of objects, removed ones included until
       *         PushObjects() and pending adds not included.
       */
      int Size() const
      {
        return static_cast<int>(m_dense.size());
      }

      /**
       * @brief Links the pool to an event queue, so its objects can publish
       *        (Object::GetEvents()).
       *
       * Scene links its m_pool to its m_events in its constructor; a pool
       * that is not a scene's has none unless its owner links one.
       *
       * @param[in] events Queue (not owned; must outlive the pool's use of it), or nullptr.
       */
      void SetEventQueue(EventQueue* events) { m_events = events; }

      /// @brief The linked event queue, or nullptr if there is none (see SetEventQueue()).
      EventQueue* GetEventQueue(void) const { return m_events; }

      /// @brief Most passes of one PushObjects() (an OnStart / OnDestroy may add or remove more).
      static constexpr int MAX_PUSH_PASSES = 8;

    private:
      /// @brief Object added with Add() that waits for PushObjects().
      struct PendingAdd
      {
        ObjectID m_id;                   ///< ID already given to it.
        std::unique_ptr<Object> m_obj;   ///< The object (never nullptr).
      };

      /// @brief Object of the pool (removed ones included), or nullptr.
      Object* Find(ObjectID id) const;

      /// @brief Puts a pending object into the dense list and the sparse map.
      void InsertNow(ObjectID id, std::unique_ptr<Object> obj);

      /// @brief Swap-and-pop removal from the dense list and the sparse map.
      void EraseNow(ObjectID id);

      /// @brief Drops a pending add with this ID. @return true if there was one.
      bool DropPending(ObjectID id);

      /// @brief Objects owned by the pool, stored contiguously.
      std::vector<std::unique_ptr<ENG::Object>> m_dense;

      /// @brief ID of each object of `dense`, in the same order.
      std::vector<ObjectID>                     m_denseID;

      /// @brief Position in `dense` of the object with each ID.
      std::unordered_map<ObjectID, size_t>      m_sparse;

      /// @brief Objects added and not pushed yet, in add order.
      std::vector<PendingAdd>                   m_toAdd;

      /// @brief IDs removed and not pushed yet.
      std::vector<ObjectID>                     m_toRemove;

      /// @brief Cached render queue built by Sort().
      std::vector<ENG::RenderEntry> m_renderQueue;

      /// @brief ID that will be given to the next added object.
      ObjectID m_nextID = 1;

      /// @brief Whether `renderQueue` is up to date with the objects of the pool.
      bool m_sortedQueue = false;

      /// @brief Order of each draw layer (SetLayerSort()).
      std::array<LayerSort, 256> m_layerSort{};

      /// @brief Whether some layer uses LayerSort::Y (Sort() re-sorts those every call).
      bool HasYSortLayers() const;

      /// @brief Event queue of the scene that owns the pool. Not owned. nullptr if none.
      EventQueue* m_events = nullptr;

      /// @brief Whether PushObjects() is running (it must not be re-entered from an OnStart / OnDestroy).
      bool m_pushing = false;
  };

}
