// | -------------------------------
#pragma once
// | -------------------------------
#include <unordered_set>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Down / pressed / released state of a set of buttons for one frame.
   *
   * The same logic for any input that goes down and up: keyboard keys
   * (SDL_Scancode), mouse buttons, and later gamepad buttons or actions.
   * The owner calls OnDown() / OnUp() for each event and EndFrame() at the end
   * of the frame.
   *
   * "Pressed" and "released" are stored apart from "down", so a button that
   * goes down and up within the same frame (a touchpad tap, a slow frame) is
   * still seen: IsPress() and IsRelease() are both true in that frame, and
   * IsDown() is false.
   *
   * @tparam T Button identifier; needs std::hash<T>.
   */
  template <typename T>
  class ButtonSet
  {
    public:
      /**
       * @brief A button went down.
       *
       * OS key repeats (a button already down) are ignored: they are not a
       * new press.
       *
       * @param[in] button Button that went down.
       */
      void OnDown(const T& button)
      {
        if (m_down.insert(button).second)
          m_pressed.insert(button);
      }

      /**
       * @brief A button went up.
       *
       * Only counts as a release if it was down: a press that was never
       * stored (e.g. hidden by an input capture) has no release either.
       *
       * @param[in] button Button that went up.
       */
      void OnUp(const T& button)
      {
        if (m_down.erase(button) > 0)
          m_released.insert(button);
      }

      /// @brief Ends the frame: presses and releases only last one frame.
      void EndFrame(void)
      {
        m_pressed.clear();
        m_released.clear();
      }

      /// @brief Forgets everything (nothing down, pressed or released).
      void Clear(void)
      {
        m_down.clear();
        m_pressed.clear();
        m_released.clear();
      }

      /// @brief Whether @p button went down in this frame (even if it is already up).
      bool IsPress(const T& button) const { return m_pressed.contains(button); }

      /// @brief Whether @p button is held down now.
      bool IsDown(const T& button) const { return m_down.contains(button); }

      /// @brief Whether @p button went up in this frame.
      bool IsRelease(const T& button) const { return m_released.contains(button); }
      /// @brief Every button that went down in this frame (e.g. to rebind a control).
      const std::unordered_set<T>& GetPressed(void) const { return m_pressed; }

    private:
      std::unordered_set<T> m_down;       ///< Held down now.
      std::unordered_set<T> m_pressed;    ///< Went down this frame. Cleared by EndFrame().
      std::unordered_set<T> m_released;   ///< Went up this frame. Cleared by EndFrame().
  };
}
