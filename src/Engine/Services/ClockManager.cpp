// | -------------------------------
#include "ClockManager.hpp"
// | -------------------------------
#include <algorithm>
#include <chrono>
// | -------------------------------

namespace ENG
{
  void ClockManager::Init()
  {
    m_lastFrame = std::chrono::steady_clock::now();
    m_rawDeltaTime = FIXED_DT;
    m_deltaTime     = 0.0f;
    m_totalTime     = 0.0f;

    m_fps = 0.0f;
    m_fpsAccum = 0.0f;
    m_fpsFrames = 0;
    m_fixedAccumulator = 0.0f;
    m_fixedSteps = 0;
    m_unscaledDeltaTime = 0.0f;
    m_unscaledTotalTime = 0.0f;
    m_timeScale     = 1.0f;
    m_paused        = false;
    m_debugPaused   = false;
    m_stepRequested = false;
  }

  void ClockManager::Clear()
  {
    m_rawDeltaTime  = FIXED_DT;
    m_deltaTime     = 0.0f;
    m_totalTime     = 0.0f;

    m_fps = 0.0f;
    m_fpsAccum = 0.0f;
    m_fpsFrames = 0;
    m_fixedAccumulator = 0.0f;
    m_fixedSteps = 0;
    m_unscaledDeltaTime = 0.0f;
    m_unscaledTotalTime = 0.0f;
    m_timeScale     = 1.0f;
    m_paused        = false;
    m_debugPaused   = false;
    m_stepRequested = false;
    m_timers.Clear();
  }

  void ClockManager::Tick()
  {
    // Real time of the frame, clamped against stalls
    m_actualFrame  = std::chrono::steady_clock::now();
    m_rawDeltaTime = std::chrono::duration<float>(m_actualFrame - m_lastFrame).count();
    m_lastFrame    = m_actualFrame;
    const float realDt = std::min(m_rawDeltaTime, MAX_DT);

    // Unscaled (real) and game time. A requested step gives exactly one fixed
    // step to both clocks while time is stopped.
    const bool stopped = m_debugPaused || m_paused || m_timeScale <= 0.0f;
    if (m_stepRequested && stopped)
    {
      m_unscaledDeltaTime = FIXED_DT;
      m_deltaTime         = FIXED_DT;
    }
    else
    {
      m_unscaledDeltaTime = m_debugPaused ? 0.0f : realDt;
      m_deltaTime         = stopped ? 0.0f : realDt * m_timeScale;
    }
    m_stepRequested = false;
    m_unscaledTotalTime += m_unscaledDeltaTime;
    m_totalTime         += m_deltaTime;

    // Fixed step: this frame's time, handed out later by StepFixed()
    m_fixedAccumulator += m_deltaTime;
    m_fixedSteps = 0;

    // Update FPS
    m_fpsAccum += m_rawDeltaTime;
    ++m_fpsFrames;
    if (m_fpsAccum >= 0.5f)
    {
      m_fps       = m_fpsFrames / m_fpsAccum;
      m_fpsAccum  = 0.f;
      m_fpsFrames = 0;
    }
  }

  void ClockManager::SetTimeScale(float scale)
  {
    m_timeScale = std::clamp(scale, 0.0f, MAX_TIME_SCALE);
  }

  void ClockManager::StepFrame()
  {
    if (m_debugPaused || m_paused || m_timeScale <= 0.0f)
      m_stepRequested = true;
  }

  void ClockManager::UpdateTimers()
  {
    m_timers.Update(m_deltaTime, m_unscaledDeltaTime);
  }

  void ClockManager::EndFrameWork()
  {
    m_workTime = std::chrono::duration<float>(std::chrono::steady_clock::now() - m_actualFrame).count();
  }

  float ClockManager::GetFPS() const
  {
    return m_fps;
  }

  float ClockManager::GetDT() const
  {
    return this->m_deltaTime;
  }

  float ClockManager::GetTime() const
  {
    return this->m_totalTime;
  }

  bool ClockManager::StepFixed()
  {
    if (m_fixedAccumulator < FIXED_DT)
      return false;

    if (m_fixedSteps >= MAX_FIXED_STEPS)
    {
      // Too far behind (long stall): drop the rest instead of catching up later.
      m_fixedAccumulator = 0.0f;
      return false;
    }

    m_fixedAccumulator -= FIXED_DT;
    ++m_fixedSteps;
    return true;
  }

  float ClockManager::GetFixedAlpha() const
  {
    return std::clamp(m_fixedAccumulator / FIXED_DT, 0.0f, 1.0f);
  }
}
