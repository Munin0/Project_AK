// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Layer/Scene.hpp"
#include "Engine/Layer/SceneTransition.hpp"
#include "Engine/Services/KeyHash.hpp"
// | -------------------------------
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Stores the scenes of the game and controls which one is active.
   *
   * ScenesManager owns every Scene it receives, keeps them indexed by their
   * scene ID (Scene::GetSceneID()) and tracks the current scene.
   *
   * Scene changes are deferred, so a scene never destroys itself in the
   * middle of its own Update():
   * 1. Any code requests a change with SetPendingScene("<id>").
   * 2. The Engine runs it with UpdateTransition() every frame, before the
   *    GameLayer's OnUpdate: the transition covers the screen (Out), the
   *    change is applied with ApplyPendingScene() (ChangeScene(), the old
   *    scene's Destroy(), the new one's Init(), the old one's assets released
   *    with AssetsManager::ReleaseOwner()), one frame stays covered and the
   *    transition uncovers the new scene (In). The Engine draws it over the
   *    game's render with RenderTransition().
   *
   * Transitions (SceneTransition) are registered by name. The engine adds
   * TRANSITION_FADE (FadeTransition, black, the default); TRANSITION_NONE
   * changes at once. A game adds its own with AddTransition() and picks one
   * per change or as the default:
   * @code
   * scenes.SetPendingScene("GameScene");                               // default (fade)
   * scenes.SetPendingScene("MainMenu", {.m_transition = "curtain"});   // the game's own
   * scenes.SetPendingScene("GameScene", {.m_transition = ENG::TRANSITION_NONE});   // at once
   * @endcode
   *
   * Changing scene never deletes a Scene object: it stays in the manager
   * until Clear(), so pointers to scenes stay valid across changes.
   */
  class ScenesManager
  {
    public:
      /// @brief Registers the engine's transitions (TRANSITION_FADE, the default).
      ScenesManager();

      /// @brief Default destructor. Destroys every scene it owns.
      ~ScenesManager() = default;

      /**
       * @brief Adds a scene to the manager.
       *
       * The manager takes ownership of the scene and stores it under its ID.
       * The first scene added becomes the current scene (the starting scene).
       * If a scene with the same ID already exists, an error is logged and
       * @p scene is discarded.
       *
       * @param[in] scene Scene to store. Ownership is transferred to the manager.
       */
      void AddScene(std::unique_ptr<Scene> scene);

      /**
       * @brief Returns the current scene.
       *
       * @return Pointer to the active scene, owned by the manager. If no scene
       *         was added it asserts in Debug and returns nullptr in Release.
       */
      Scene* GetCurrent();

      /**
       * @brief Returns the ID of the requested scene.
       *
       * @return The ID passed to SetPendingScene(), or an empty string if there
       *         is no pending change (ChangeScene() clears it).
       */
      const std::string& GetPendingScene(void);

      /**
       * @brief Applies the pending scene change.
       *
       * If the pending ID exists, it becomes the current scene and the
       * batcher camera is reset (SetCamera2D(nullptr)). This is the only place
       * that clears the batcher camera: the new scene's Init() activates its
       * own camera or leaves it null (screen pixels). It only switches the
       * pointer: it does not call Destroy() on the old scene nor Init() on the
       * new one, that is the caller's job (see the class example).
       *
       * Time: the timers and tweens created with the old scene as owner
       * (TimerOptions::m_owner = the scene) are cancelled, and the game pause
       * and time scale are reset (each scene starts with normal time; the
       * debug UI freeze is kept).
       *
       * The pending request is always cleared, also when it fails, so an
       * invalid ID is reported once and never retried.
       *
       * @return true if the scene changed; false if there was no pending
       *         change or the ID is not in the manager (an error is logged).
       *         On false the current scene is untouched.
       */
      bool ChangeScene(void);
      /**
       * @brief Applies the pending scene change from start to end.
       *
       * ChangeScene(); if it succeeds, Destroy() on the old scene, Init() on
       * the new one, then AssetsManager::ReleaseOwner(old): what the old scene
       * loaded with itself as owner is unloaded, unless the new scene's Init()
       * loaded it too (then it is kept, not read again). When a scene restarts
       * (its own ID), its assets are released before Init(), which loads them
       * again.
       *
       * The old scene's pool must be empty after its Destroy() (m_pool.Clear()):
       * objects left there would keep the layers of unloaded atlases. If assets
       * were unloaded and the pool is not empty, an error is logged.
       *
       * @return true if the scene changed; false if there was no pending
       *         change or the ID is unknown (see ChangeScene()).
       */
      bool ApplyPendingScene(void);
      /**
       * @brief Runs the scene transition; the Engine calls it once per frame,
       *        before GameLayer::OnUpdate.
       *
       * With a pending request and no transition running, it starts the
       * requested one (TransitionOptions of SetPendingScene()); with
       * TRANSITION_NONE, a duration of 0 for both phases, an unknown ID or an
       * unknown transition (logged) the change is applied at once. When the
       * Out phase ends it calls ApplyPendingScene(); if the request was
       * cancelled meanwhile (DestroyScene()), it just uncovers the same scene.
       * A request made during the In phase starts when it ends. The game's
       * input is blocked (PollEvent::SetInputBlocked()) while it runs.
       *
       * @param[in] dt Real (unscaled) seconds of the frame.
       * @return true if the scene changed in this call.
       */
      bool UpdateTransition(float dt);
      /**
       * @brief Draws the running transition over the frame (no-op if none).
       *
       * The Engine calls it right after GameLayer::OnRender. Draws in Screen
       * space with the default material and restores the batcher camera.
       *
       * @param[in] b Batcher of the frame.
       */
      void RenderTransition(Batch& b);
      /// @brief Whether a transition is running (from the start of Out to the end of In).
      bool IsTransitioning(void) const { return m_transitionState != TransitionState::Idle; }
      /**
       * @brief Registers a transition under a name, for SetPendingScene() and SetDefaultTransition().
       *
       * @param[in] name       Name to use it with; not empty and not TRANSITION_NONE.
       * @param[in] transition The transition; the manager owns it.
       * @return false if the name is invalid, already registered or the
       *         transition is null (logged; @p transition is discarded).
       */
      bool AddTransition(const std::string& name, std::unique_ptr<SceneTransition> transition);
      /**
       * @brief Returns a registered transition, to change its times or look.
       *
       * @param[in] name Name it was registered with (TRANSITION_FADE for the engine's fade).
       * @return nullptr if no transition has that name.
       */
      SceneTransition* GetTransition(const std::string& name);
      /**
       * @brief Sets the transition used when SetPendingScene() names none.
       *
       * @param[in] name A registered name or TRANSITION_NONE (every change at once).
       * @return false if the name is not registered (logged; the default stays).
       */
      bool SetDefaultTransition(const std::string& name);
      /// @brief Name of the default transition (TRANSITION_FADE unless changed).
      const std::string& GetDefaultTransition(void) const { return m_defaultTransition; }

      /**
       * @brief Applies the pending adds / removes of the current scene's pool.
       *
       * Calls ObjectPool::PushObjects() on its m_pool (OnStart() / OnDestroy()
       * run there). The Engine calls it at fixed points of the frame, outside
       * any pool loop: after m_game->OnInit(), after OnInputs, after each
       * fixed step and after OnUpdate (so a new scene's Init() is pushed
       * before it is drawn). Costs a check when nothing is pending.
       */
      void PushCurrentObjects(void);

      /**
       * @brief Delivers the pending events of the current scene (Scene::m_events).
       *
       * The Engine calls it once per frame, after OnUpdate and before the last
       * PushCurrentObjects(), so what a callback adds is started and drawn in
       * the same frame. Events published by the scene that is left are dropped
       * by ChangeScene().
       */
      void DispatchCurrentEvents(void);

      /**
       * @brief Requests a change to another scene.
       *
       * The change is not applied immediately: UpdateTransition() starts it on
       * the next frame with the transition of @p options, and the scene
       * changes when its Out phase ends. The ID is not checked here;
       * ChangeScene() validates it. Requesting the same ID that is already
       * pending is ignored. A new ID while the Out phase runs replaces the
       * target (the running transition goes on). Requesting the current
       * scene's ID restarts it (Destroy() + Init()).
       *
       * @param[in] id      ID of the scene to change to.
       * @param[in] options Transition to use and its times; {} = the default
       *                    transition with its own times.
       */
      void SetPendingScene(const std::string& id, const TransitionOptions& options = {});

      /**
       * @brief Whether a scene change is waiting to be applied.
       *
       * @return true from SetPendingScene() until the next ChangeScene().
       */
      bool HasPendingScene(void) const;

      /**
       * @brief Returns the IDs of every scene in the manager, sorted.
       *
       * @return A copy of the IDs (for tools like the debug UI scene list).
       */
      std::vector<std::string> GetSceneIDs(void) const;
      /**
       * @brief Returns the ID of the scene at an address (tools: name an owner
       *        of timers or assets, which is a `const void*`).
       *
       * @param[in] scene Address to look for.
       * @return The scene's ID, or an empty string if no scene in the manager is there.
       */
      std::string FindSceneID(const void* scene) const;

      /**
       * @brief Removes a scene from the manager for good.
       *
       * Calls Destroy() on the scene and deletes it. Use it for scenes you will
       * not go back to (splash, credits, a finished level) or to rebuild one
       * from its constructor (DestroyScene() + AddScene() + SetPendingScene()).
       * If the pending change points to this scene, the request is cancelled.
       * Its timers and tweens (owner = the scene) are cancelled too, and the
       * assets it owns are released (AssetsManager::ReleaseOwner()).
       *
       * Destroy() is called even if the scene was already destroyed (the scene
       * left behind by a change already went through it), so Destroy() must
       * be safe to call twice.
       *
       * @param[in] id ID of the scene to destroy.
       * @return false if the ID is not in the manager or is the current scene
       *         (an error is logged and nothing changes); true otherwise.
       *
       * @warning The current scene can't be destroyed, so a scene can't
       *          destroy itself: change to another scene first and destroy it
       *          from there.
       */
      bool DestroyScene(const std::string& id);

      /**
       * @brief Destroys every scene stored in the manager.
       *
       * Does not call Scene::Destroy(), and leaves the current scene pointer
       * dangling: use it only at shutdown.
       */
      void Clear(){m_scenesMap.clear();}

      /**
       * @brief Checks whether a scene with this ID is in the manager.
       *
       * @param[in] id Scene ID to look for.
       * @return true if the scene exists.
       */
      bool GetCheckScene(const std::string& id);

    private:
      /// @brief AssetsManager::ReleaseOwner(scene); logs if its pool still has objects.
      void ReleaseSceneAssets(Scene* scene);
      /// @brief Current scene. nullptr if there is none. Owned by m_scenesMap.
      Scene* m_sceneCurrent = nullptr;
      /// @brief ID of the scene requested by SetPendingScene(). Empty if none.
      std::string m_pending = "";
      /// @brief Whether a scene change is waiting to be applied by ChangeScene().
      bool m_hasPending = false;
      /// @brief Scenes owned by the manager, indexed by ID.
      std::unordered_map<std::string, std::unique_ptr<Scene>, StringHash, std::equal_to<>> m_scenesMap;

      /// @brief Where the running transition is.
      enum class TransitionState : uint8_t
      {
        Idle,   ///< No transition.
        Out,    ///< Covering the old scene.
        Hold,   ///< Changed; one frame fully covered (the load does not show).
        In,     ///< Uncovering the new scene.
      };
      /// @brief Starts the transition of the pending request, or applies it at once.
      /// @return true if the scene changed at once.
      bool StartTransition(void);
      /// @brief Ends the running transition and gives the input back.
      void EndTransition(void);

      /// @brief Options of the pending request (SetPendingScene()).
      TransitionOptions m_pendingOptions;
      /// @brief Registered transitions, indexed by name.
      std::unordered_map<std::string, std::unique_ptr<SceneTransition>, StringHash, std::equal_to<>> m_transitions;
      /// @brief Name used when a request names none.
      std::string m_defaultTransition = TRANSITION_FADE;
      /// @brief Transition running; nullptr when Idle.
      SceneTransition* m_transition = nullptr;
      /// @brief Phase of the running transition.
      TransitionState m_transitionState = TransitionState::Idle;
      float m_transitionElapsed = 0.0f;   ///< Seconds into the current phase.
      float m_transitionOut     = 0.0f;   ///< Seconds of the Out phase of the running transition.
      float m_transitionIn      = 0.0f;   ///< Seconds of the In phase of the running transition.
  };
}
