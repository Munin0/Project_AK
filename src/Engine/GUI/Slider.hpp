// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/GUI/Widget.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <functional>
#include <string>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Horizontal UI slider: a Widget that picks a value between a minimum and a maximum.
   *
   * A thin track crosses the widget from left to right, with the part up to the
   * value filled (SetFillColor()) and a handle (the thumb) at the value. Pressing
   * anywhere on the widget takes the click, jumps to that point and drags the
   * thumb while the button is held, even if the mouse leaves the widget. The
   * value can snap to steps (SetStep()). Every change by the user calls the
   * change callback.
   *
   * The background and outline of the track come from Widget (SetStyle(),
   * SetBackgroundColor(): normal, hover, pressed while dragging, disabled);
   * the thumb uses SetThumbColor() and the style's outline.
   *
   * Usage:
   * @code
   * auto volume = std::make_unique<ENG::Slider>("Music", ENG::Vector2{300.0f, 30.0f}, 0.0f, 100.0f);
   * volume->SetStep(5.0f);
   * volume->SetValue(80.0f);
   * volume->SetOnChange([](float v) { SetMusicVolume(v / 100.0f); });
   * m_pool.Add(std::move(volume));
   * @endcode
   */
  class Slider : public Widget
  {
    public:
      /// @brief Function called when the user changes the value; receives the new value.
      using ChangeCallback = std::function<void(float)>;

      /**
       * @brief Creates a slider with its value at the minimum.
       *
       * @param[in] name Name of the slider.
       * @param[in] size Size of the widget: { width, height }. The thumb is as tall as the widget.
       * @param[in] min  Value at the left end. Defaults to 0.
       * @param[in] max  Value at the right end. Defaults to 1.
       */
      Slider(const std::string& name, const Vector2& size, float min = 0.0f, float max = 1.0f);

      /// @brief Default destructor.
      ~Slider() override = default;

      /// @name Value
      /// @{

      /**
       * @brief Sets the value without calling the callback (initial value, loading options).
       *
       * @param[in] value New value; clamped to the range and snapped to the step.
       */
      void SetValue(float value);

      /// @brief Current value.
      float GetValue(void) const { return m_value; }

      /**
       * @brief Changes the range; the value is clamped to it.
       *
       * @param[in] min Value at the left end.
       * @param[in] max Value at the right end (swapped with @p min if smaller).
       */
      void SetRange(float min, float max);

      /// @brief Value at the left end.
      float GetMin(void) const { return m_min; }

      /// @brief Value at the right end.
      float GetMax(void) const { return m_max; }

      /**
       * @brief Makes the value snap to multiples of @p step from the minimum.
       *
       * @param[in] step Size of a step. 0 (default) = continuous.
       */
      void SetStep(float step);

      /**
       * @brief Sets the function called when the user changes the value.
       *
       * @param[in] callback Receives the new value. Not called by SetValue().
       */
      void SetOnChange(ChangeCallback callback);

      /// @brief Whether the user is dragging the thumb.
      bool IsDragging(void) const { return m_dragging; }
      /// @}

      /// @name Look
      /// @{

      /**
       * @brief Sets the height of the track.
       *
       * @param[in] height New height. Defaults to 6.
       */
      void SetTrackHeight(float height);

      /**
       * @brief Sets the width of the thumb (its height is the widget's).
       *
       * @param[in] width New width. Defaults to 16.
       */
      void SetThumbWidth(float width);

      /**
       * @brief Sets the color of the track from the left end to the value.
       *
       * @param[in] color New color.
       */
      void SetFillColor(const Color& color);

      /**
       * @brief Sets the color of the thumb.
       *
       * @param[in] color New color.
       */
      void SetThumbColor(const Color& color);
      /// @}

    protected:
      /// @brief Ends the drag when the mouse button goes up.
      void UpdateWidget(float dt) override;

      /// @brief Starts the drag when pressed, and follows the mouse while dragging.
      void OnPointerWidget(const Vector2& mouse) override;

      /// @brief Draws the filled part of the track and the thumb.
      void DrawContent(Batch& b) const override;

      /// @brief The background and outline are those of the track.
      Rectangle GetBackgroundRect(void) const override;

      /// @brief Disabled: drops the drag.
      void OnEnabledChanged(bool enabled) override;

    private:
      /// @brief @p value clamped to the range and snapped to the step.
      float Snap(float value) const;

      /// @brief Sets the value under the mouse X and calls the callback if it changed.
      void SetFromMouse(float mouseX);

      /// @brief Rectangle of the thumb at the current value.
      Rectangle GetThumbRect(void) const;

      ChangeCallback m_onChange = nullptr;   ///< Called when the user changes the value. nullptr if none.
      IColor         m_fillColor;            ///< Track from the left end to the value.
      IColor         m_thumbColor;           ///< Thumb.
      float          m_min         = 0.0f;   ///< Value at the left end.
      float          m_max         = 1.0f;   ///< Value at the right end.
      float          m_value       = 0.0f;   ///< Current value.
      float          m_step        = 0.0f;   ///< Snap step. 0 = continuous.
      float          m_trackHeight = 6.0f;   ///< Height of the track.
      float          m_thumbWidth  = 16.0f;  ///< Width of the thumb.
      bool           m_dragging    = false;  ///< The user is dragging the thumb.
  };
}
