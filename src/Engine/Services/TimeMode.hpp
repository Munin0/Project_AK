// | -------------------------------
#pragma once
// | -------------------------------
#include <cstdint>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Which clock something follows (see ClockManager).
   *
   * - Scaled: game time. Multiplied by ClockManager::GetTimeScale() and stopped
   *   by the game pause (ClockManager::SetPaused). The world, physics, animations.
   * - Unscaled: real time. Ignores the time scale and the game pause, so a pause
   *   menu keeps running. Default for Widgets.
   *
   * Both stop while the debug UI freezes the game (ClockManager::SetDebugPaused).
   */
  enum class TimeMode : uint8_t
  {
    Scaled,
    Unscaled
  };
}
