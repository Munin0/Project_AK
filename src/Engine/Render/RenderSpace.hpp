// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Utils/Vector2.hpp"
#include <cstdint>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Space an object is drawn in.
   *
   * - World:  world coordinates; the scene camera (Camera2D) moves / zooms it.
   *           Players, enemies, props, text over a character...
   * - Screen: UI canvas units (Render::GetCanvasSize(), 1920x1080 by default);
   *           the camera is ignored, it stays fixed on screen. The canvas is
   *           scaled uniformly and centered in the window, so UI keeps its
   *           layout at any window size. HUD, menus, dialog boxes...
   *
   * The space is independent of the layer: the layer says what is drawn on top,
   * the space says whether it moves with the camera.
   */
  enum class RenderSpace : uint8_t
  {
    World  = 0,
    Screen = 1
  };
}
