// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Services/TimeMode.hpp"
#include "Engine/Utils/Easing.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>
// | -------------------------------

namespace ENG
{
  /// Handle of a timer or tween; never reused while the engine runs.
  using TimerID = uint32_t;
  /// "No timer": returned when a timer cannot be created; Cancel(NULL_TIMER) does nothing.
  constexpr TimerID NULL_TIMER = 0;

  /**
   * @brief Options of After() / Every().
   *
   * Designated initializers keep the call short:
   * `timers.After(2.0f, cb, {.m_owner = this, .m_time = ENG::TimeMode::Unscaled});`
   */
  struct TimerOptions
  {
    /// Who the timer belongs to, for CancelOwner(). A scene passes `this`: ScenesManager
    /// cancels the timers of the scene it leaves. nullptr = global (only Cancel / Clear).
    const void* m_owner = nullptr;
    TimeMode    m_time  = TimeMode::Scaled;   ///< Game time (pause / scale) or real time.
  };

  /**
   * @brief Options of the tweens (Tween(), TweenFloat(), TweenVec2()).
   */
  struct TweenOptions
  {
    Ease        m_ease  = Ease::Linear;      ///< Curve applied to the progress.
    float       m_delay = 0.0f;              ///< Seconds before it starts (nothing is applied meanwhile).
    int         m_loops = 1;                 ///< Times it runs; 0 = forever (until Cancel).
    bool        m_yoyo  = false;             ///< Every other loop runs backwards (1 -> 0).
    TimeMode    m_time  = TimeMode::Scaled;  ///< Game time (pause / scale) or real time.
    const void* m_owner = nullptr;           ///< See TimerOptions::m_owner.
    /// Called once after the last loop (not after Cancel, never for m_loops = 0).
    std::function<void()> m_onComplete = {};
  };

  /**
   * @brief Timers and tweens of the engine, owned by ClockManager.
   *
   * Reached with `Services::Clock().Timers()`. ClockManager::UpdateTimers()
   * advances them once per frame (Engine::OnRun, after the fixed steps and
   * before Game::OnUpdate), each with its clock: Scaled ones stop with the
   * game pause and follow the time scale, Unscaled ones keep real time.
   *
   * - After(): calls a function once after some seconds.
   * - Every(): calls it every N seconds (N times or forever).
   * - Tween(): calls a function every frame with the eased progress 0..1
   *   during some seconds; TweenFloat() / TweenVec2() interpolate a value.
   *
   * @code
   * auto& timers = ENG::Services::Clock().Timers();
   * timers.After(1.5f, [this] { SpawnEnemy(); }, {.m_owner = this});
   * // Move a pool object: keep its ObjectID, never a raw pointer.
   * timers.TweenVec2(from, to, 0.4f, [this, id](const ENG::Vector2& p) {
   *   if (auto* obj = m_pool.Get(id)) obj->SetPosition(p);
   * }, {.m_ease = ENG::Ease::OutQuad, .m_owner = this});
   * @endcode
   *
   * Callbacks run outside any pool loop, so they may add / remove pool
   * objects, change scene, and create or cancel timers (a timer created
   * inside a callback starts on the next frame).
   *
   * @warning A callback must not outlive what it captures. Capture ObjectIDs
   *          (checked with Get()) rather than pointers, pass the scene as
   *          m_owner, and Cancel() timers whose captures go away.
   */
  class TimerManager
  {
    public:
      using Callback = std::function<void()>;
      /// Tween step: gets the eased progress (0 at the start, 1 at the end of a forward loop).
      using StepFn   = std::function<void(float)>;
      using Vec2Fn   = std::function<void(const Vector2&)>;

      /// @brief Info of a running timer, for the debug UI (see GetInfo()).
      struct Info
      {
        TimerID     m_id;
        bool        m_tween;       ///< Tween or plain timer.
        TimeMode    m_time;
        bool        m_paused;
        float       m_remaining;   ///< Seconds to the next call (timer) / to the end of the loop (tween).
        int         m_loopsLeft;   ///< Calls / loops left; 0 = forever.
        const void* m_owner;
      };

      /**
       * @brief Calls @p callback once, @p delay seconds from now.
       *
       * @param[in] delay    Seconds; <= 0 calls it on the next update.
       * @param[in] callback Function to call.
       * @param[in] options  Owner and clock.
       * @return Its handle, or NULL_TIMER without a callback.
       */
      TimerID After(float delay, Callback callback, const TimerOptions& options = {});

      /**
       * @brief Calls @p callback every @p interval seconds.
       *
       * If a frame is longer than the interval it is called several times in
       * that frame (at most MAX_CALLS_PER_UPDATE).
       *
       * @param[in] interval Seconds between calls; must be > 0.
       * @param[in] callback Function to call.
       * @param[in] count    How many times; 0 = forever (until Cancel).
       * @param[in] options  Owner and clock.
       * @return Its handle, or NULL_TIMER (logged) with interval <= 0 or no callback.
       */
      TimerID Every(float interval, Callback callback, int count = 0, const TimerOptions& options = {});

      /**
       * @brief Calls @p onStep every frame with the eased progress, for @p duration seconds.
       *
       * The start value (progress 0) is applied at once unless there is a
       * delay; the last call of each loop gets exactly 1 (0 when a yoyo loop
       * runs backwards), so the tween always ends on its target.
       *
       * @param[in] duration Seconds of one loop; <= 0 ends on the next update.
       * @param[in] onStep   Gets the eased progress.
       * @param[in] options  Curve, delay, loops, yoyo, clock, owner, on-complete.
       * @return Its handle, or NULL_TIMER without a step function.
       */
      TimerID Tween(float duration, StepFn onStep, const TweenOptions& options = {});

      /**
       * @brief Tweens a float from @p from to @p to (see Tween()).
       *
       * @param[in] from     Start value.
       * @param[in] to       End value.
       * @param[in] duration Seconds of one loop.
       * @param[in] onValue  Gets the current value.
       * @param[in] options  Curve, delay, loops, yoyo, clock, owner, on-complete.
       * @return Its handle, or NULL_TIMER without a function.
       */
      TimerID TweenFloat(float from, float to, float duration, StepFn onValue, const TweenOptions& options = {});

      /**
       * @brief Tweens a Vector2 from @p from to @p to (see Tween()).
       *
       * @param[in] from     Start value.
       * @param[in] to       End value.
       * @param[in] duration Seconds of one loop.
       * @param[in] onValue  Gets the current value.
       * @param[in] options  Curve, delay, loops, yoyo, clock, owner, on-complete.
       * @return Its handle, or NULL_TIMER without a function.
       */
      TimerID TweenVec2(const Vector2& from, const Vector2& to, float duration, Vec2Fn onValue, const TweenOptions& options = {});

      /**
       * @brief Stops a timer or tween without calling it again (no on-complete).
       *
       * Safe from inside any callback, its own included.
       *
       * @param[in] id Handle; NULL_TIMER or a finished one does nothing.
       * @return true if it was running.
       */
      bool Cancel(TimerID id);

      /**
       * @brief Cancels every timer and tween created with this owner.
       *
       * @param[in] owner Value given as m_owner; nullptr cancels nothing.
       * @return How many were cancelled.
       */
      int CancelOwner(const void* owner);

      /**
       * @brief Pauses or resumes one timer or tween (its own pause, besides the clock's).
       *
       * @param[in] id     Handle.
       * @param[in] paused true to pause.
       * @return false if it is not running.
       */
      bool SetPaused(TimerID id, bool paused);

      /**
       * @brief Returns whether a timer or tween is still running (paused ones count).
       *
       * @param[in] id Handle.
       * @return false once it ended or was cancelled.
       */
      bool IsActive(TimerID id) const;

      /**
       * @brief Returns the seconds until a timer's next call, or until a tween's loop ends.
       *
       * Includes the remaining delay of a tween.
       *
       * @param[in] id Handle.
       * @return Seconds in its own clock, or 0 if it is not running.
       */
      float GetRemaining(TimerID id) const;

      /// @brief Number of running timers and tweens.
      size_t GetCount() const;

      /**
       * @brief Fills @p out with the running timers and tweens (debug UI).
       *
       * @param[out] out Cleared and filled, in creation order.
       */
      void GetInfo(std::vector<Info>& out) const;

      /**
       * @brief Advances every timer and tween; called by ClockManager::UpdateTimers().
       *
       * @param[in] scaledDt   Game delta time (0 while paused).
       * @param[in] unscaledDt Real delta time (0 while the debug UI freezes the game).
       */
      void Update(float scaledDt, float unscaledDt);

      /// @brief Removes every timer and tween without calling them.
      void Clear();

      /// Max calls of one timer / loops of one tween per update, so a tiny interval cannot hang a frame.
      static constexpr int MAX_CALLS_PER_UPDATE = 16;

    private:
      struct Entry
      {
        TimerID     m_id     = NULL_TIMER;
        bool        m_tween  = false;
        TimeMode    m_time   = TimeMode::Scaled;
        const void* m_owner  = nullptr;
        bool        m_paused = false;
        bool        m_dead   = false;
        float       m_delay    = 0.0f;   ///< Tween: seconds left before it starts.
        float       m_elapsed  = 0.0f;   ///< Seconds into the current interval / loop.
        float       m_duration = 0.0f;   ///< Timer interval / tween loop length.
        int         m_left     = 1;      ///< Calls / loops left; 0 = forever.
        int         m_loop     = 0;      ///< Tween: loops done (yoyo direction).
        bool        m_yoyo     = false;
        Ease        m_ease     = Ease::Linear;
        Callback    m_callback;          ///< Timer call / tween on-complete.
        StepFn      m_step;              ///< Tween step.
      };

      TimerID Add(Entry&& entry);
      /// @brief Calls the tween's step with the progress @p p (0..1) of its current loop.
      static void ApplyTween(const Entry& e, float p);
      /// @brief Advances one entry by @p dt; marks it dead when it ends.
      static void Advance(Entry& e, float dt);
      Entry*       Find(TimerID id);
      const Entry* Find(TimerID id) const;

      std::vector<Entry> m_entries;
      /// Created while Update() runs: added after it, so m_entries never reallocates mid-loop.
      std::vector<Entry> m_pending;
      TimerID            m_nextId   = 1;
      bool               m_updating = false;
  };
}
