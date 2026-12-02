// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/GUI/Widget.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Text/Font/Font.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <any>
#include <functional>
#include <string>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Clickable UI button: a Widget with a centered text and a callback.
   *
   * The button detects its own click: when the left button is pressed over it,
   * it consumes the click (nobody below gets it), shows the Pressed state while
   * the mouse is held, and runs the callback. Any value can be attached with
   * SetData() and is given to the callback. Background, outline, hover and the
   * disabled look come from Widget (SetStyle(), SetBackgroundColor()...).
   *
   * Usage:
   * @code
   * auto play = std::make_unique<ENG::Button>("play", ENG::Vector2{200.0f, 50.0f});
   * play->SetFont(*font);
   * play->SetText("Play");
   * play->SetFunction([](std::any) { StartGame(); });
   * m_pool.Add(std::move(play));
   * // Inputs(): ENG::DispatchPointer(m_pool);
   * @endcode
   */
  class Button : public Widget
  {
    public:
      /// @brief Type of the function called when the button is activated. It
      ///        receives a value of any type (see SetData()).
      using ButtonCallback = std::function<void(std::any)>;

      /**
       * @brief Creates a button without a callback.
       *
       * @param[in] name      Name of the button.
       * @param[in] size  Size of the button: { width, height }.
       */
      Button(const std::string& name, const Vector2& size);

      /**
       * @brief Creates a button with a callback.
       *
       * @param[in] name      Name of the button.
       * @param[in] size  Size of the button: { width, height }.
       * @param[in] func      Function called when the button is activated.
       *                       It receives a value of any type and returns an int.
       */
      Button(const std::string& name, const Vector2& size, ButtonCallback func);

      /// @brief Default destructor.
      ~Button() override = default;

      /**
       * @brief Runs the callback of the button.
       *
       * The callback receives the value set with SetData(). It can be called
       * directly (e.g. from a keyboard shortcut).
       */
      void Action(void);

      /**
       * @brief Sets the function called when the button is activated.
       *
       * @param[in] func New callback.
       */
      void SetFunction(ButtonCallback func);

      /**
       * @brief Attaches a value of any type to the button.
       *
       * @param[in] data Value to store.
       */
      void SetData(std::any data);

      /**
       * @brief Returns the value attached to the button.
       * @return Reference to the stored value.
       */
      std::any& GetData(void);

      /**
       * @brief Returns the value attached to the button.
       * @return Constant reference to the stored value.
       */
      const std::any& GetData(void) const;

      /**
       * @brief Sets the text of the label.
       *
       * @param[in] text New text.
       */
      void SetText(const std::string& text);

      /**
       * @brief Sets the font size of the label.
       *
       * @param[in] size New font size.
       */
      void SetTextSize(float size);

      /**
       * @brief Sets the color of the label.
       *
       * @param[in] color New text color.
       */
      void SetTextColor(const Color& color);

      /**
       * @brief Sets the font of the label.
       *
       * @param[in] font Font to use.
       */
      void SetFont(Font& font);

    protected:
      /// @brief Releases the Pressed state when the mouse button goes up.
      void UpdateWidget(float dt) override;

      /// @brief Consumes the left click if the mouse is over it, and runs the callback.
      void OnPointerWidget(const Vector2& mouse) override;

      /// @brief Draws the text centered in the button.
      void DrawContent(Batch& b) const override;

    private:
      /// @brief Function called when the button is activated. nullptr if none.
      ButtonCallback m_callback = nullptr;

      /// @brief Value attached to the button.
      std::any m_data;

      /// @brief Text of the label (font, size, text).
      IText m_text;

      /// @brief Color of the label.
      IColor m_fontColor;
  };
}
