// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Layer/SceneTransition.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Utils/RawGeometry.hpp"
// | -------------------------------

namespace APP
{
  /// Name the game registers CurtainTransition with (Game::OnInit).
  inline constexpr const char* TRANSITION_CURTAIN = "curtain";

  /**
   * @brief Example of a transition defined by the game: two bars close from the
   *        top and the bottom, then open on the new scene.
   *
   * Used when leaving a level for the menu (GameScene, TopDownScene).
   */
  class CurtainTransition : public ENG::SceneTransition
  {
    public:
      /**
       * @param[in] color   Color of the bars.
       * @param[in] outTime Seconds to close.
       * @param[in] inTime  Seconds to open.
       */
      explicit CurtainTransition(const ENG::Color& color = ENG::Color::Black, float outTime = 0.45f, float inTime = 0.45f);

      /// @brief Each bar covers half of the view times the eased coverage.
      void Draw(ENG::Batch& b, const ENG::Rectangle& view, ENG::TransitionPhase phase, float t) override;

      ENG::Color m_color;   ///< Color of the bars.
  };
}
