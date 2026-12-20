// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Utils/Easing.hpp"
#include "Engine/Utils/RawGeometry.hpp"
// | -------------------------------
#include <cstdint>
#include <string>
// | -------------------------------

namespace ENG
{
  class Batch;

  /// Name of the transition that changes scene at once, with nothing drawn (always available).
  inline constexpr const char* TRANSITION_NONE = "none";
  /// Name of the engine's fade (FadeTransition), registered by ScenesManager and the default one.
  inline constexpr const char* TRANSITION_FADE = "fade";

  /// Part of a scene transition that is running.
  enum class TransitionPhase : uint8_t
  {
    Out,   ///< Covering the scene that is left (progress 0 -> 1). The change happens at 1.
    In,    ///< Uncovering the new scene (progress 0 -> 1).
  };

  /**
   * @brief How a scene change looks: what is drawn over the screen while the
   *        old scene is covered and the new one is uncovered.
   *
   * ScenesManager runs it (ScenesManager::SetPendingScene()): the Out phase
   * over the old scene for m_outTime seconds, then the change (the old
   * scene's Destroy(), the new one's Init(), its assets released), one frame
   * fully covered so the load does not show, and the In phase over the new
   * scene for m_inTime seconds. Times are real time (a game pause does not
   * stop it). The game input is blocked while it runs (PollEvent::SetInputBlocked()).
   *
   * The engine registers FadeTransition as TRANSITION_FADE, the default. A
   * game adds its own by deriving from this class and registering it with
   * ScenesManager::AddTransition(); it may also make it the default.
   *
   * @code
   * class Curtain : public ENG::SceneTransition
   * {
   *   public:
   *     Curtain() : SceneTransition(0.4f, 0.4f) {}
   *     void Draw(ENG::Batch& b, const ENG::Rectangle& view, ENG::TransitionPhase phase,
   *               float t) override
   *     {
   *       const float h = view.h * 0.5f * Coverage(phase, t);
   *       b.DrawQuad({view.x, view.y}, {view.w, h}, ENG::Color::Black);
   *       b.DrawQuad({view.x, view.y + view.h - h}, {view.w, h}, ENG::Color::Black);
   *     }
   * };
   * scenes.AddTransition("curtain", std::make_unique<Curtain>());
   * scenes.SetPendingScene("MainMenu", {.m_transition = "curtain"});
   * @endcode
   */
  class SceneTransition
  {
    public:
      /**
       * @brief Sets the default times of the transition.
       *
       * @param[in] outTime Seconds of the Out phase (0 or less: covered at once).
       * @param[in] inTime  Seconds of the In phase (0 or less: uncovered at once).
       */
      SceneTransition(float outTime, float inTime);
      /// @brief Virtual destructor.
      virtual ~SceneTransition() = default;

      /**
       * @brief Called when a change starts with this transition, before the first Draw().
       *
       * One instance is reused by every change that uses its name: reset any
       * state here. Does nothing by default.
       *
       * @param[in] from ID of the scene that is left.
       * @param[in] to   ID of the scene that comes.
       */
      virtual void OnBegin(const std::string& from, const std::string& to);

      /**
       * @brief Draws the transition over the frame.
       *
       * Called by the Engine after the game's render, every frame while the
       * transition runs, in Screen space (no camera, canvas units) with the
       * default material. Draw with @p b.
       *
       * @param[in] b     Batcher of the frame.
       * @param[in] view  The whole window, in canvas units (Render::GetCanvasView()).
       * @param[in] phase Out (covering) or In (uncovering).
       * @param[in] t     Linear progress of the phase, 0..1.
       */
      virtual void Draw(Batch& b, const Rectangle& view, TransitionPhase phase, float t) = 0;

      /**
       * @brief How much of the screen is covered: t in Out, 1 - t in In.
       *
       * @param[in] phase Phase of the transition.
       * @param[in] t     Linear progress of the phase, 0..1.
       * @return 0 (nothing covered) .. 1 (fully covered).
       */
      static float Coverage(TransitionPhase phase, float t);

      float m_outTime;   ///< Default seconds of the Out phase (TransitionOptions can override it).
      float m_inTime;    ///< Default seconds of the In phase (TransitionOptions can override it).
  };

  /**
   * @brief The engine's default transition: the screen fades to a color and back.
   */
  class FadeTransition : public SceneTransition
  {
    public:
      /**
       * @param[in] color   Color it fades to (its alpha is the maximum opacity).
       * @param[in] outTime Seconds of the fade out.
       * @param[in] inTime  Seconds of the fade in.
       * @param[in] ease    Curve applied to the coverage.
       */
      explicit FadeTransition(const Color& color = Color::Black, float outTime = 0.3f,
                              float inTime = 0.3f, Ease ease = Ease::InOutSine);

      /// @brief A full-screen quad of m_color with the eased coverage as alpha.
      void Draw(Batch& b, const Rectangle& view, TransitionPhase phase, float t) override;

      Color m_color;   ///< Color it fades to.
      Ease  m_ease;    ///< Curve applied to the coverage.
  };

  /**
   * @brief How one scene change runs (ScenesManager::SetPendingScene()).
   *
   * Designated initializers: `{.m_transition = "curtain", .m_outTime = 0.8f}`.
   */
  struct TransitionOptions
  {
    /// Registered name (ScenesManager::AddTransition()); empty = the default
    /// one (ScenesManager::SetDefaultTransition()); TRANSITION_NONE = at once.
    std::string m_transition;
    float       m_outTime = -1.0f;   ///< Seconds of the Out phase; negative = the transition's m_outTime.
    float       m_inTime  = -1.0f;   ///< Seconds of the In phase; negative = the transition's m_inTime.
  };
}
