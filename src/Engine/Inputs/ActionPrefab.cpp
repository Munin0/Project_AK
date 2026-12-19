// | -------------------------------
#include "ActionPrefab.hpp"
// | -------------------------------
#include "SDL3/SDL_scancode.h"
// | -------------------------------

namespace ENG
{
  void ApplyActionPrefab(InputActions& a)
  {
    using B = InputBinding;
    namespace N = ActionName;
    //       name           default keys                                           label         rebindable
    a.Define(N::LEFT,       {B::Key(SDL_SCANCODE_A), B::Key(SDL_SCANCODE_LEFT)},  "Left",       true);
    a.Define(N::RIGHT,      {B::Key(SDL_SCANCODE_D), B::Key(SDL_SCANCODE_RIGHT)}, "Right",      true);
    a.Define(N::UP,         {B::Key(SDL_SCANCODE_W), B::Key(SDL_SCANCODE_UP)},    "Up",         true);
    a.Define(N::DOWN,       {B::Key(SDL_SCANCODE_S), B::Key(SDL_SCANCODE_DOWN)},  "Down",       true);
    a.Define(N::JUMP,       {B::Key(SDL_SCANCODE_SPACE)},                         "Jump",       true);
    a.Define(N::INTERACT,   {B::Key(SDL_SCANCODE_E)},                             "Interact",   true);
    a.Define(N::PAUSE,      {B::Key(SDL_SCANCODE_P)},                             "Pause",      true);
    a.Define(N::CONFIRM,    {B::Key(SDL_SCANCODE_RETURN)},                        "Confirm",    false);
    a.Define(N::CANCEL,     {B::Key(SDL_SCANCODE_ESCAPE)},                        "Cancel",     false);
    a.Define(N::FULLSCREEN, {B::Key(SDL_SCANCODE_F11)},                           "Fullscreen", false);
  }
}
