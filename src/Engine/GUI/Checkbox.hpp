// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/GUI/Widget.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Text/Font/Font.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <functional>
#include <string>
// | -------------------------------

namespace ENG
{
  /**
   * @brief UI check box: a Widget with an on/off value and an optional text.
   *
   * The box is a square as tall as the widget, on its left side; the text goes
   * to its right. Clicking anywhere on the widget toggles the value (the click
   * is consumed) and calls the change callback. The background, outline,
   * hover and disabled look of the box come from Widget (SetStyle(),
   * SetBackgroundColor(), SetTexture()); the check mark uses SetCheckColor().
   *
   * Usage:
   * @code
   * auto box = std::make_unique<ENG::Checkbox>("Fullscreen", ENG::Vector2{300.0f, 32.0f});
   * box->SetFont(*font);
   * box->SetText("Pantalla completa");
   * box->SetChecked(ENG::Render::Get().GetFullscreen());
   * box->SetOnChange([](bool on) { ENG::Render::Get().SetFullscreen(on); });
   * m_pool.Add(std::move(box));
   * @endcode
   */
  class Checkbox : public Widget
  {
    public:
      /// @brief Function called when the value changes by a click or Toggle(); receives the new value.
      using ChangeCallback = std::function<void(bool)>;

      /**
       * @brief Creates an unchecked check box.
       *
       * @param[in] name Name of the check box.
       * @param[in] size Size of the whole widget (box + text): { width, height }.
       *                 The box is height x height.
       */
      Checkbox(const std::string& name, const Vector2& size);

      /// @brief Default destructor.
      ~Checkbox() override = default;

      /// @name Value
      /// @{

      /**
       * @brief Sets the value without calling the callback (initial value, loading options).
       *
       * @param[in] checked New value.
       */
      void SetChecked(bool checked) { m_checked = checked; }

      /// @brief Current value.
      bool IsChecked(void) const { return m_checked; }

      /// @brief Flips the value and calls the callback, like a click (e.g. from a key).
      void Toggle(void);

      /**
       * @brief Sets the function called when the value changes by a click or Toggle().
       *
       * @param[in] callback Receives the new value.
       */
      void SetOnChange(ChangeCallback callback);
      /// @}

      /// @name Text and look
      /// @{

      /**
       * @brief Sets the text shown to the right of the box.
       *
       * @param[in] text New text (UTF-8). Empty = only the box.
       */
      void SetText(const std::string& text);

      /**
       * @brief Sets the font of the text.
       *
       * @param[in] font Font to use.
       */
      void SetFont(Font& font);

      /**
       * @brief Sets the font size of the text.
       *
       * @param[in] size New font size.
       */
      void SetTextSize(float size);

      /**
       * @brief Sets the color of the text.
       *
       * @param[in] color New text color.
       */
      void SetTextColor(const Color& color);

      /**
       * @brief Sets the color of the check mark.
       *
       * @param[in] color New color. Black by default.
       */
      void SetCheckColor(const Color& color);
      /// @}

    protected:
      /// @brief Toggles the value when clicked.
      void OnPointerWidget(const Vector2& mouse) override;

      /// @brief Draws the check mark and the text.
      void DrawContent(Batch& b) const override;

      /// @brief The background and outline are those of the box, not of the whole widget.
      Rectangle GetBackgroundRect(void) const override;

    private:
      ChangeCallback m_onChange = nullptr;  ///< Called when the value changes. nullptr if none.
      IText          m_text;                ///< Text, font and size.
      IColor         m_textColor;           ///< Color of the text.
      IColor         m_checkColor;          ///< Color of the check mark.
      bool           m_checked  = false;    ///< Current value.
  };
}
