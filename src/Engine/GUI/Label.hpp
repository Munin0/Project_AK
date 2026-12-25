// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/GUI/TextReveal.hpp"
#include "Engine/GUI/Widget.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Text/Font/Font.hpp"
#include "Engine/Text/LineWrap.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <string>
#include <vector>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Position of the text inside a Label.
   */
  enum class AlignText
  {
    TEXT_ALIGN_UPL    = 0,  ///< Upper-left corner of the label.
    TEXT_ALIGN_UPR    = 1,  ///< Upper-right corner of the label.
    TEXT_ALIGN_DOWNL  = 2,  ///< Lower-left corner of the label.
    TEXT_ALIGN_DOWNR  = 3,  ///< Lower-right corner of the label.
    TEXT_ALIGN_CENTER = 4   ///< Center of the label.
  };

  /**
   * @brief UI label: a Widget that shows a text.
   *
   * The background and outline come from Widget (SetBackgroundColor(),
   * SetTexture(), SetStyle()). The text is aligned to a corner or to the
   * center, moved with an offset, and can appear letter by letter
   * (StartReveal()). The alignment is kept and recomputed whenever the
   * position, size, text, font or offset change, so the order of the setters
   * does not matter. A label never takes clicks.
   *
   * A text wider than the label goes out of it, unless SetWrap(true) cuts it in
   * lines between words. The height is not limited: lines that do not fit go out too.
   *
   * Usage:
   * @code
   * auto title = std::make_unique<ENG::Label>("title", ENG::Vector2{300.0f, 40.0f});
   * title->SetFont(*font);
   * title->SetText("Score: 0");
   * title->SetTextAlign(ENG::AlignText::TEXT_ALIGN_CENTER);
   * title->SetPosition({10.0f, 10.0f});   // any order
   * m_pool.Add(std::move(title));
   * @endcode
   */
  class Label : public Widget
  {
    public:
      /**
       * @brief Creates a label.
       *
       * @param[in] name       Name of the label.
       * @param[in] size  Size of the label: { width, height }.
       */
      Label(const std::string& name, const Vector2& size);

      /// @brief Default destructor.
      ~Label() override = default;

      /**
       * @brief Sets the text of the label, shown whole.
       *
       * Cancels a reveal effect in progress.
       *
       * @param[in] text New text.
       */
      void SetText(const std::string& text);

      /**
       * @brief Sets the font of the text.
       *
       * @param[in] font Font to use.
       */
      void SetFont(Font& font);

      /**
       * @brief Sets the color of the text.
       *
       * @param[in] color New text color.
       */
      void SetColorText(const Color& color);

      /**
       * @brief Sets the font size of the text.
       *
       * @param[in] size New font size.
       */
      void SetFontSize(float size);

      /**
       * @brief Sets an offset for the text, from the aligned corner inwards.
       *
       * @param[in] offset Offset: { x, y }.
       */
      void SetOffset(const Vector2& offset);

      /**
       * @brief Sets where the text goes inside the label.
       *
       * Kept and recomputed when the label moves or the text changes.
       * Defaults to TEXT_ALIGN_UPL.
       *
       * @param[in] position Alignment of the text.
       */
      void SetTextAlign(AlignText position);

      /**
       * @brief Cuts the text in lines that fit in the width of the label. Off by default.
       *
       * Recomputed when the size, text, font or offset change. The x of SetOffset()
       * is left free on both sides. While a reveal runs, each word appears on its
       * final line.
       *
       * @param[in] wrap true to wrap; false only breaks the lines at '\n'.
       */
      void SetWrap(bool wrap);

      /// @brief Whether the text is cut to the width of the label.
      bool IsWrap(void) const;

      /**
       * @brief Shows @p text letter by letter (typewriter effect).
       *
       * The effect advances in Update(). Alignment and measures use the whole
       * text, so it does not move while appearing.
       *
       * @param[in] text           Text to reveal (UTF-8).
       * @param[in] charsPerSecond Speed of the effect (<= 0: shows it whole).
       */
      void StartReveal(const std::string& text, float charsPerSecond);

      /// @brief Shows the rest of the text being revealed at once.
      void FinishReveal(void);

      /// @brief Whether the whole text is visible (true when there is no effect running).
      bool IsRevealDone(void) const;

    protected:
      /// @brief Advances the reveal effect.
      void UpdateWidget(float dt) override;

      /// @brief Draws the visible part of the text at its aligned position.
      void DrawContent(Batch& b) const override;

      /// @brief Recomputes the text position from the alignment.
      void OnLayoutChanged(void) override;

    private:
      /// @brief Text of the label (font, size and the whole text).
      IText m_text;

      /// @brief Color of the text.
      IColor m_colorText;

      /// @brief Position where the text is drawn (computed by OnLayoutChanged()).
      Vector2 m_fontPosition;

      /// @brief Whether the text is cut to the width of the label.
      bool m_wrap = false;

      /// @brief Lines of the wrapped text; empty without wrap (OnLayoutChanged()).
      std::vector<TextLine> m_lines;

      /// @brief X offset of each line, right / center alignments with several lines (OnLayoutChanged()).
      std::vector<float> m_lineOffsets;

      /// @brief Offset applied to the position of the text.
      Vector2 m_offset;

      /// @brief Alignment of the text.
      AlignText m_align = AlignText::TEXT_ALIGN_UPL;

      /// @brief Visible part of the text (all of it unless StartReveal() is running).
      TextReveal m_reveal;
  };
}
