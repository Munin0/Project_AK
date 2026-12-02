// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------

namespace ENG
{
  /**
   * @brief Returns the mouse position on the game's screen.
   *
   * Window coordinates, or relative to the game view when the game is drawn
   * offscreen (Render::WindowToScreen()), so cameras and the canvas convert it the same way.
   *
   * @return The position of the mouse, in logical pixels.
   */
  [[maybe_unused]] const Vector2 GetMousePosition(void);
}

