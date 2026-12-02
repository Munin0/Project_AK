// | -------------------------------
#pragma once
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
   * Usage:
   * @code
   * clock.Init();
   * while (running)
   * {
   *   clock.Tick();
   *   float dt = clock.GetDT();
   *   while (clock.StepFixed())
   *     // fixed update with ClockManager::FIXED_DT...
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

      /**
       * @brief Initializes the clock.
       *
       * Must be called once before the first Tick().
       */
      void Init();
      /**
       * @brief Resets the clock.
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
       * @brief Returns the delta time.
       *
       * @return Time elapsed between the last two calls to Tick(), in seconds.
       */
      float GetDT() const;
      /**
       * @brief Returns the total elapsed time.
       *
       * @return Time elapsed since the clock was initialized, in seconds.
       */
      float GetTime() const;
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
  };
}
