// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Inputs/InputActions.hpp"
// | -------------------------------

namespace ENG
{
  /// @brief Names of the prefab actions (ApplyActionPrefab()), for code that uses them.
  namespace ActionName
  {
    inline constexpr const char* LEFT       = "left";
    inline constexpr const char* RIGHT      = "right";
    inline constexpr const char* UP         = "up";
    inline constexpr const char* DOWN       = "down";
    inline constexpr const char* JUMP       = "jump";
    inline constexpr const char* INTERACT   = "interact";
    inline constexpr const char* PAUSE      = "pause";
    inline constexpr const char* CONFIRM    = "confirm";
    inline constexpr const char* CANCEL     = "cancel";
    inline constexpr const char* FULLSCREEN = "fullscreen";
  }

  /**
   * @brief The engine's default actions (layer 1 of InputActions): what almost any 2D
   *        game needs, so a game has working controls even with no file at all.
   *
   * | Action     | Keys          | Rebindable |
   * | ---------- | ------------- | ---------- |
   * | left       | A, Left       | yes        |
   * | right      | D, Right      | yes        |
   * | up         | W, Up         | yes        |
   * | down       | S, Down       | yes        |
   * | jump       | Space         | yes        |
   * | interact   | E             | yes        |
   * | pause      | P             | yes        |
   * | confirm    | Return        | no         |
   * | cancel     | Escape        | no         |
   * | fullscreen | F11           | no         |
   *
   * The Engine applies it before GameLayer::OnInit. The game's `config/actions.json`
   * (InputActions::LoadDefinitions()) changes any of them; if that file fails, these stay.
   *
   * @param[in,out] actions Action map to fill.
   */
  void ApplyActionPrefab(InputActions& actions);
}
