// | -------------------------------
#include "Mouse.hpp"
// | -------------------------------
#include "SDL3/SDL_mouse.h"
// | -------------------------------
#include "Engine/Render/Render.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------

namespace ENG
{
  const Vector2 GetMousePosition(void)
  {
    float x,y;
    SDL_GetMouseState(&x, &y);
    // Relative to the game view when the game is drawn offscreen (debug UI editor mode).
    return Render::Get().WindowToScreen(Vector2{x, y});
  }
}
