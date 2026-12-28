// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/GUI/Widget.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Text/Font/Font.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <optional>
#include <string>
// | -------------------------------

namespace ENG
{
  /**
   * @brief The help text under a point: the one of the top widget there that has any.
   *
   * It looks at the Screen widgets of the pool from the top down, inside the panels too, and stops
   * at the first one that covers the pointer: a dialog hides the help of what is below it. Hidden
   * widgets do not count; disabled ones do (it is where the player wonders why).
   *
   * @param[in] pool  Objects to look at.
   * @param[in] point Canvas units.
   */
  std::optional<TooltipTarget> FindTooltip(ObjectPool& pool, const Vector2& point);

  /**
   * @brief Box with the help text of the widget under the mouse, once it has been over it for a while.
   *
   * One in the pool of the scene is enough for all its widgets, the ones inside panels included:
   * each one only has its text (Widget::SetTooltip(), TableColumn::m_tooltip). It closes when the
   * mouse leaves the widget or a button is pressed, and does not open again on that one until the
   * mouse goes to another. It never takes the pointer. SetEnabled(false) turns it off.
   *
   * @code
   * auto tooltip = std::make_unique<ENG::Tooltip>("Tooltip");
   * tooltip->SetFont(*font);
   * m_pool.Add(std::move(tooltip));
   * button->SetTooltip("Saves the game. It is also saved every day.");
   * @endcode
   */
  class Tooltip : public Widget
  {
    public:
      /// @param[in] name Name of the widget.
      explicit Tooltip(const std::string& name);

      void SetFont(Font& font);
      void SetFontSize(float size);
      void SetTextColor(const Color& color) { m_textColor = color; }

      /// @brief Time that the mouse has to be over the widget, moving or not, in real seconds. 1 by default.
      void SetDelay(float seconds) { m_delay = seconds; }

      /// @brief Width of the text before it goes on in another line. 420 by default.
      void SetMaxWidth(float width);

      /// @brief Space between the text and the border. 14 by default.
      void SetPadding(float padding);

      /// @brief The text being shown; empty while it is closed.
      const std::string& GetShownText(void) const { return m_shown; }

      /**
       * @brief One frame of its life. UpdateWidget() calls it with the real mouse.
       *
       * @param[in] target What is under the mouse (FindTooltip()), if there is anything.
       * @param[in] mouse  Canvas units.
       * @param[in] press  A mouse button has just been pressed.
       * @param[in] view   Where the box has to fit.
       * @param[in] dt     Real time since the last frame.
       */
      void Step(const std::optional<TooltipTarget>& target, const Vector2& mouse, bool press, const Rectangle& view, float dt);

      /// @brief Top-left corner of a box next to the mouse: below it, or above if it does not fit.
      static Vector2 Place(const Vector2& mouse, const Vector2& size, const Rectangle& view);

    protected:
      void UpdateWidget(float dt) override;
      void DrawContent(Batch& b) const override;

    private:
      void Open(const std::string& text);
      void Close(void);

      IText         m_text;                          ///< Font and size.
      Color         m_textColor = Color::Black;
      std::string   m_shown;                         ///< The text of the widget.
      std::string   m_lines;                         ///< The same one, cut in lines.
      const Widget* m_over = nullptr;                ///< Only to know if it is another one: it may not exist any more.
      Rectangle     m_area{};                        ///< And its area, for the columns of a table.
      float         m_time      = 0.0f;              ///< That it has been over it.
      float         m_delay     = 1.0f;
      float         m_maxWidth  = 420.0f;
      float         m_padding   = 14.0f;
      bool          m_dismissed = false;             ///< A click closed it: not again on this widget.
  };
}
