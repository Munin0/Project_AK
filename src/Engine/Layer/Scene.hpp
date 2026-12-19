// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Events/EventQueue.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Camera/Camera2D.hpp"
// | -------------------------------
#include <memory>
#include <string>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Base class of every scene of the game.
   *
   * A scene is a self-contained part of the game (a menu, a level, a demo)
   * with its own lifecycle: it is initialized, receives inputs and updates
   * every frame, is rendered, and is destroyed when it is no longer needed.
   * A game derives from Scene and overrides the hooks it needs. Only
   * Render() is mandatory.
   *
   * Scene is only the interface plus the data every scene has: its objects
   * (m_pool), its event queue (m_events, dispatched by the Engine once per
   * frame; its objects reach it with Object::GetEvents()), its main camera
   * (m_camera) and its ID. Everything else is composed by the scene that
   * needs it:
   * - Run the objects: ENG::UpdateObjects / DispatchPointer / RenderObjects
   *   on m_pool (Engine/Object/PoolSystems.hpp).
   * - A map: an ENG::SceneMap member (Engine/Map/SceneMap.hpp).
   *
   * Scenes are stored and switched by the ScenesManager, using the ID
   * returned by GetSceneID(). The batcher camera is cleared on every scene
   * change; Init() activates m_camera (or another) if the scene uses one.
   *
   * Usage:
   * @code
   * class MenuScene : public ENG::Scene
   * {
   *   public:
   *     void Inputs(float dt) override        { ENG::DispatchPointer(m_pool); }
   *     void Update(float dt) override        { ENG::UpdateObjects(m_pool, dt); }
   *     void Render(ENG::Batch& b) override { ENG::RenderObjects(m_pool, b); }
   * };
   * @endcode
   */
  class Scene
  {
    public:
      /// @brief Links m_pool to m_events, so the objects of the scene can publish.
      Scene() { m_pool.SetEventQueue(&m_events); }

      /// @brief Virtual destructor, so derived scenes are destroyed correctly.
      virtual ~Scene() = default;

      // m_pool points to m_events: a scene never moves (ScenesManager owns it by unique_ptr).
      Scene(const Scene&)            = delete;
      Scene& operator=(const Scene&) = delete;

      /**
       * @brief Called when the scene is initialized.
       *
       * Override it to create the objects and load the resources of the scene.
       */
      virtual void Init(void){};

      /**
       * @brief Called when the scene is destroyed.
       *
       * Override it to release what the scene created (usually m_pool.Clear()),
       * and Reset() the Subscriptions made in Init(): the Scene object is kept
       * when it is left, so they would pile up on the next Init(). It may be
       * called twice (see ScenesManager::DestroyScene()).
       */
      virtual void Destroy(void){};

      /**
       * @brief Called to process the inputs of the scene.
       *
       * @param[in] dt Time elapsed since the previous frame, in seconds.
       */
      virtual void Inputs(float dt){(void)dt;};

      /**
       * @brief Called once per frame to update the scene.
       *
       * @param[in] dt Time elapsed since the previous frame, in seconds.
       */
      virtual void Update(float dt){(void)dt;};

      /**
       * @brief Called at a fixed time step to update the scene.
       *
       * Meant for logic that needs a constant time step, such as physics.
       * The engine calls it after the inputs and before the variable update,
       * 0..N times per frame (ClockManager::FIXED_DT of accumulated time each), so
       * a frame can have no fixed step at all: input read in Inputs must be
       * kept until a fixed step consumes it.
       *
       * @param[in] dt Duration of the fixed time step (ClockManager::FIXED_DT), in seconds.
       */
      virtual void UpdateFixed(float dt){(void)dt;};

      /**
       * @brief Draws the scene.
       *
       * Every scene must implement it.
       *
       * @param[in,out] b Batch that collects the draw data of this frame.
       */
      virtual void Render(ENG::Batch& b) = 0;

      /**
       * @brief Returns the ID of the scene.
       * @return The identifier of the scene.
       */
      std::string GetSceneID(void) const
      {
        return this->m_sceneId;
      }

    protected:
      // The debug UI reads and edits the pool (scene panel). Only it: game code
      // reaches a scene's objects from inside the scene.
      friend class DebugUI;
      // Applies the pending adds / removes of m_pool (PushCurrentObjects) and
      // dispatches m_events (DispatchCurrentEvents), called by the Engine.
      friend class ScenesManager;

      /// @brief Events of the scene. Declared before m_pool, so it is destroyed
      ///        after the objects (and their Subscriptions).
      EventQueue m_events;

      /// @brief Objects of the scene. Owned by the scene.
      ObjectPool m_pool;

      /// @brief Main camera of the scene. Owned by the scene. nullptr if it has none.
      std::unique_ptr<Camera2D> m_camera;

      /// @brief Identifier of the scene. Returned by GetSceneID().
      std::string m_sceneId;

      /// @brief Whether the scene has been initialized. Defaults to false.
      bool m_isInit = false;
  };
}
