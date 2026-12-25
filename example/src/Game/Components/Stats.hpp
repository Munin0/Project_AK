// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Component/Component.hpp"
// | -------------------------------
#include "nlohmann/json.hpp"
#include "nlohmann/detail/macro_scope.hpp"
// | -------------------------------

namespace APP
{
  /**
   * @brief Gameplay stats of an object (RPG-style). Optional component.
   *
   * It is saved and loaded by the engine through ENG::ComponentSerializers under
   * the key "stats" (registered in Game::OnInit()).
   */
  class IStats : public ENG::IComponent
  {
    public:
      /// @brief Current health points.
      int m_hp    = 0;
      /// @brief Maximum health points.
      int m_hpMax = 0;
      /// @brief Strength.
      int m_str   = 0;
      /// @brief Defense.
      int m_def   = 0;
      /// @brief Agility.
      int m_agi   = 0;

      /// @brief JSON conversion; missing keys keep their default value.
      NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(IStats, m_hp, m_hpMax, m_str, m_def, m_agi)
  };
}
