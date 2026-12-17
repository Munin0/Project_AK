// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Services/TimerManager.hpp"
// | -------------------------------
#include <chrono>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Frame clock of the engine.
   *
   * ClockManager measures the time between frames (delta time) and the
   * total time elapsed since it was initialized, using a monotonic clock
   * (std::chrono::steady_clock). It also runs the fixed time step: Tick()
   * adds the frame time to an accumulator and StepFixed() hands it out in
   * steps of FIXED_DT; GetFixedAlpha() says how far the clock is towards
   * the next step, to interpolate what is drawn.
   *
   * Game time vs real time:
   * - GetDT() / GetTime() are game time: real time (clamped to MAX_DT) times
   *   the time scale (SetTimeScale), and 0 while the game is paused
   *   (SetPaused). The fixed steps are fed with game time, so a pause stops
   *   physics and a scale of 0.5 runs half as many steps (FIXED_DT itself
   *   never changes, physics stays deterministic).
   * - GetUnscaledDT() / GetUnscaledTime() are real time, for what must keep
   *   running in a pause menu (Widgets update with it, see Object::SetTimeMode).
   * - SetDebugPaused() (debug UI) freezes both, and StepFrame() lets one
   *   fixed step through while frozen or paused.
   *
   * It also owns the timers and tweens (Timers()), advanced once per frame by
   * UpdateTimers().
   *
   * Usage:
   * @code
   * clock.Init();
   * while (running)
   * {
   *   clock.Tick();
   *   float dt = clock.GetDT();
   *   while (clock.StepFixed())
   *     // fixed update with ClockManager::FIXED_DT...
   *   clock.UpdateTimers();
   *   // update with dt, draw with clock.GetFixedAlpha()...
   * }
   * @endcode
   */
  class ClockManager
  {
    public:
      /// Duration of one fixed step, in seconds: 60 steps per second.
      static constexpr float FIXED_DT = 1.0f / 60.0f;
      /// Max fixed steps per frame; time beyond that is dropped, not carried over.
      static constexpr int MAX_FIXED_STEPS = 5;
      /// Max delta time of a frame, in seconds (avoids a spiral of death after a stall).
      static constexpr float MAX_DT = 0.05f;
      /// Max time scale; above it the fixed steps of a frame hit MAX_FIXED_STEPS and time is lost.
      static constexpr float MAX_TIME_SCALE = 4.0f;

      /**
       * @brief Initializes the clock.
       *
       * Must be called once before the first Tick().
       */
      void Init();
      /**
       * @brief Resets the clock: times, time scale, pauses and every timer / tween.
       */
      void Clear();
      /**
       * @brief Advances the clock by one frame.
       *
       * Must be called once per frame. It updates the delta time and the
       * total time returned by GetDT() and GetTime(), adds the delta time to
       * the fixed-step accumulator and resets the step count of the frame.
       */
      void Tick();
      /**
       * @brief Sets the game time scale.
       *
       * 1 = normal, 0.5 = slow motion, 2 = double speed, 0 = stopped (like a
       * pause, but timers with TimeMode::Unscaled keep running either way).
       *
       * @param[in] scale Clamped to [0, MAX_TIME_SCALE].
       */
      void SetTimeScale(float scale);
      /// @brief Returns the game time scale (see SetTimeScale()).
      float GetTimeScale() const { return m_timeScale; }

      /**
       * @brief Pauses or resumes the game time.
       *
       * While paused GetDT() is 0, no fixed step runs and Scaled timers wait;
       * inputs, Update, Render and Unscaled timers / objects (the UI) go on.
       * Independent of the time scale, which is kept for when it resumes.
       * ScenesManager::ChangeScene() resumes it (each scene starts unpaused).
       *
       * @param[in] paused true to pause.
       */
      void SetPaused(bool paused) { m_paused = paused; }
      /// @brief Returns whether the game time is paused (see SetPaused()).
      bool IsPaused() const { return m_paused; }

      /**
       * @brief Freezes the whole game time, real time included (debug UI).
       *
       * Unlike SetPaused(), the unscaled clock stops too, so menus and
       * Unscaled timers freeze as well; only the debug UI keeps working.
       * Separate from the game pause, so the game cannot undo it.
       *
       * @param[in] paused true to freeze.
       */
      void SetDebugPaused(bool paused) { m_debugPaused = paused; }
      /// @brief Returns whether the debug UI froze the game (see SetDebugPaused()).
      bool IsDebugPaused() const { return m_debugPaused; }

      /**
       * @brief While paused or frozen, lets the next frame advance by one fixed step.
       *
       * The next Tick() gives FIXED_DT of game and real time (whatever the
       * time scale), so exactly one fixed step, one Update and one timer
       * update see it. Does nothing when time is running.
       */
      void StepFrame();

      /**
       * @brief Returns whether game time is stopped this frame.
       *
       * @return true when paused, frozen or with a time scale of 0 (and no StepFrame()).
       */
      bool IsGameTimeStopped() const { return m_deltaTime <= 0.0f; }

      /**
       * @brief Advances the timers and tweens by this frame's time.
       *
       * Called by Engine::OnRun once per frame, after the fixed steps and before
       * Game::OnUpdate, so a tween applied here is seen by Update and Render.
       */
      void UpdateTimers();

      /// @brief The timers and tweens (see TimerManager).
      TimerManager&       Timers() { return m_timers; }
      const TimerManager& Timers() const { return m_timers; }

      /**
       * @brief Takes one fixed step from the accumulator, if there is one.
       *
       * Call it in a loop after Tick(): `while (clock.StepFixed()) ...`.
       * Each true consumes FIXED_DT; it returns false when less than FIXED_DT
       * is left or MAX_FIXED_STEPS were taken this frame (then the time left
       * over is dropped, so a long stall is not caught up later).
       *
       * @return true if a fixed step must run now, false otherwise.
       */
      bool StepFixed();
      /**
       * @brief Returns the game delta time.
       *
       * @return Time between the last two calls to Tick(), clamped to MAX_DT,
       *         times the time scale; 0 while paused or frozen. In seconds.
       */
      float GetDT() const;
      /**
       * @brief Returns the total game time.
       *
       * Sum of GetDT(): it stops in a pause and follows the time scale. The
       * shaders get it as their time (Batch UBO).
       *
       * @return Game time since the clock was initialized, in seconds.
       */
      float GetTime() const;
      /**
       * @brief Returns the real delta time, without time scale or game pause.
       *
       * For what must keep running in a pause menu.
       *
       * @return Time between the last two calls to Tick(), clamped to MAX_DT;
       *         0 while the debug UI freezes the game. In seconds.
       */
      float GetUnscaledDT() const { return m_unscaledDeltaTime; }
      /**
       * @brief Returns the total real time (sum of GetUnscaledDT()).
       *
       * @return Real time since the clock was initialized, in seconds.
       */
      float GetUnscaledTime() const { return m_unscaledTotalTime; }
      /**
       * @brief Returns the local frame per second.
       *
       * @return return the FPS.
       */
      float GetFPS() const;

      /**
       * @brief Returns how far the clock is between the last two fixed steps.
       *
       * Used to interpolate what is drawn between the previous and the current
       * state of the fixed step: Linear(prev, current, GetFixedAlpha()).
       * Meaningful once the StepFixed() loop of the frame is over (from
       * OnUpdate() on).
       *
       * @return Value from 0 (just after a fixed step) to 1 (the next one is due).
       */
      float GetFixedAlpha() const;

      /**
       * @brief Returns the real duration of the last frame, before MAX_DT clamps it.
       *
       * For profiling (the debug UI frame-time graph); logic uses GetDT().
       *
       * @return Time between the last two calls to Tick(), in seconds.
       */
      float GetRawDT() const { return m_rawDeltaTime; }

      /**
       * @brief Returns how many fixed steps StepFixed() handed out this frame.
       *
       * @return From 0 to MAX_FIXED_STEPS. Final once the StepFixed() loop is over.
       */
      int GetFixedSteps() const { return m_fixedSteps; }

      /**
       * @brief Marks the end of the frame's work, right before the buffer swap.
       *
       * Stores the time since Tick(): what the engine spent on the frame
       * (inputs, fixed steps, update, render, debug UI) without the wait of
       * the swap (V-Sync). Called by Engine::OnRun before Render::Present().
       */
      void EndFrameWork();

      /**
       * @brief Returns the CPU time of the last frame's work (see EndFrameWork()).
       *
       * For profiling: compared with GetRawDT() it tells how much of the
       * frame is real work and how much is waiting for V-Sync.
       *
       * @return Time from Tick() to EndFrameWork(), in seconds.
       */
      float GetWorkTime() const { return m_workTime; }
    private:
      /// @brief Raw delta time of the last frame, before any adjustment.
      float m_rawDeltaTime;
      /// @brief CPU time of the last frame's work, Tick() to EndFrameWork() (see GetWorkTime()).
      float m_workTime = 0.0f;
      /// @brief Time point of the previous frame.
      std::chrono::steady_clock::time_point m_lastFrame;
      /// @brief Time point of the current frame.
      std::chrono::steady_clock::time_point m_actualFrame;
      /// @brief Delta time returned by GetDT(), in seconds.
      float m_deltaTime;
      /// @brief Total elapsed time returned by GetTime(), in seconds.
      float m_totalTime;

      /// @brief frame per seconds controller. 
      float m_fps;
      /// @brief Acumulator for fps.
      float m_fpsAccum;
      /// @brief Total frames.
      int   m_fpsFrames;
      /// @brief Time not yet consumed by fixed steps, in seconds.
      float m_fixedAccumulator = 0.0f;
      /// @brief Fixed steps taken in the current frame (reset by Tick()).
      int   m_fixedSteps = 0;

      /// @brief Real delta time (clamped), returned by GetUnscaledDT().
      float m_unscaledDeltaTime = 0.0f;
      /// @brief Total real time, returned by GetUnscaledTime().
      float m_unscaledTotalTime = 0.0f;
      /// @brief Game time scale (see SetTimeScale()).
      float m_timeScale = 1.0f;
      /// @brief Game pause (see SetPaused()).
      bool  m_paused = false;
      /// @brief Debug freeze (see SetDebugPaused()).
      bool  m_debugPaused = false;
      /// @brief StepFrame() requested: the next Tick() advances one fixed step.
      bool  m_stepRequested = false;
      /// @brief Timers and tweens (see Timers()).
      TimerManager m_timers;
  };
}
