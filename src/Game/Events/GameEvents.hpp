// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Object/ObjectID.hpp"
// | -------------------------------
#include <string>
// | -------------------------------

/**
 * @file GameEvents.hpp
 * @brief Events of this game (published / listened through ENG::EventQueue).
 *
 * The engine never names them: they are plain structs of the game. Carry
 * ObjectIDs, never pool pointers (the object may be gone when delivered).
 */
namespace APP
{
  /// @brief A conversation of DialogRunner reached its end (not when it is stopped).
  struct DialogFinished
  {
    std::string m_id;   ///< First row ID of the CSV range ("DIALOG_1"); empty for lines given directly.
  };

  /// @brief The player picked up a coin (published by APP::Coin, the coin is then removed).
  struct CoinPicked
  {
    ENG::ObjectID m_who;     ///< Who picked it up.
    int           m_value;   ///< What it is worth.
  };

  /// @brief No coins left in the level (published by GameScene while handling CoinPicked).
  struct AllCoinsCollected
  {
    int m_total;   ///< Value of every coin picked up.
  };
}
