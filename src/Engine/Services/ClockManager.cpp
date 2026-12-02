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
  }

  void ClockManager::Tick()
  {
    // Update DeltaTime && Time
    m_actualFrame = std::chrono::steady_clock::now();
    m_deltaTime = std::chrono::duration_cast<std::chrono::duration<float>>(m_actualFrame - m_lastFrame).count();
    m_rawDeltaTime = std::chrono::duration<float>(m_actualFrame - m_lastFrame).count();
    m_lastFrame = m_actualFrame;
    m_deltaTime = std::min(m_deltaTime, MAX_DT);
    m_totalTime += m_deltaTime;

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
