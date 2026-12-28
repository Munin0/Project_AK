// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Inputs/ActionPrefab.hpp"
#include "Engine/Inputs/InputActions.hpp"
// | -------------------------------
#include "SDL3/SDL_scancode.h"
// | -------------------------------

/**
 * @file GameActions.hpp
 * @brief Actions of this game (ENG::InputActions).
 *
 * The keys live in three layers: the engine prefab (ENG::ApplyActionPrefab, plus
 * DefineGameActions() below for the actions only this game has), then
 * `config/actions.json` (the game's own keys, labels and menu order, edited by the
 * developer), then `input.json` in the user folder (what the player rebinds in Opciones).
 * Scenes use the names below, never raw keys.
 */
namespace APP
{
  /// @brief Action names (constants, so a typo is a compile error, not a silent false).
  namespace Action
  {
    // From the engine prefab
    inline constexpr const char* LEFT       = ENG::ActionName::LEFT;
    inline constexpr const char* RIGHT      = ENG::ActionName::RIGHT;
    inline constexpr const char* UP         = ENG::ActionName::UP;
    inline constexpr const char* DOWN       = ENG::ActionName::DOWN;
    inline constexpr const char* JUMP       = ENG::ActionName::JUMP;
    inline constexpr const char* INTERACT   = ENG::ActionName::INTERACT;
    inline constexpr const char* PAUSE      = ENG::ActionName::PAUSE;
    inline constexpr const char* FULLSCREEN = ENG::ActionName::FULLSCREEN;
    // Only this game
    inline constexpr const char* SLOW_MO    = "slow_motion";
    inline constexpr const char* NIGHT      = "night";
    inline constexpr const char* BACK       = "back";
    inline constexpr const char* QUIT       = "quit";
  }

  /**
   * @brief Code defaults of the actions the engine prefab does not have, so they work
   *        even if config/actions.json fails. Game::OnInit, before LoadDefinitions().
   */
  inline void DefineGameActions(ENG::InputActions& a)
  {
    using B = ENG::InputBinding;
    a.Define(Action::SLOW_MO, {B::Key(SDL_SCANCODE_T)},         "Slow motion", false);
    a.Define(Action::NIGHT, {B::Key(SDL_SCANCODE_L)},           "Day / night", false);
    a.Define(Action::BACK,    {B::Key(SDL_SCANCODE_BACKSPACE)}, "Back",        false);
    a.Define(Action::QUIT,    {B::Key(SDL_SCANCODE_ESCAPE)},    "Quit",        false);
  }
}
