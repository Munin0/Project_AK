// | -------------------------------
#include "Label.hpp"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/GUI/Widget.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Text/Font/Font.hpp"
#include "Engine/Text/TextAPI.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <string>
// | -------------------------------

namespace ENG
{
  Label::Label(const std::string& name, const Vector2& size)
    : Widget(name, size), m_text{""}, m_colorText{Color::Black}
  {
  }

  // | ====================================================== |
  // | Widget hooks                                           |
  // | ====================================================== |
  void Label::UpdateWidget(float dt)
  {
    m_reveal.Update(dt);
  }

  void Label::DrawContent(Batch& b) const
  {
    (void)b;
    if (const Font* font = this->m_text.GetFont())
      TextAPI::Get().DrawTextEx(*font, this->m_fontPosition, std::string(m_reveal.GetVisible()),
                                this->m_text.GetFontSize(), StateTint(this->m_colorText.GetColor()));
  }

  void Label::OnLayoutChanged(void)
  {
    const Rectangle rect = GetRect();
    const Font* font     = m_text.GetFont();
    const float size     = m_text.GetFontSize();
    // The whole text is measured (not the revealed part), so it does not move while appearing.
    const Vector2 textSize = font ? TextAPI::Get().GetMeasureTextEx(font, m_text.GetText(), size)
                                  : Vector2{0.0f, 0.0f};

    switch (m_align)
    {
      case AlignText::TEXT_ALIGN_UPL:
        m_fontPosition = {rect.x + m_offset.x, rect.y + size / 2.0f + m_offset.y};
        break;
      case AlignText::TEXT_ALIGN_UPR:
        m_fontPosition = {(rect.x + rect.w) - textSize.x - m_offset.x, (rect.y + m_offset.y) + textSize.y / 2.0f};
        break;
      case AlignText::TEXT_ALIGN_DOWNL:
        m_fontPosition = {rect.x + m_offset.x, rect.y + rect.h - m_offset.y};
        break;
      case AlignText::TEXT_ALIGN_DOWNR:
        m_fontPosition = {(rect.x + rect.w) - textSize.x - m_offset.x, (rect.y + rect.h) - m_offset.y};
        break;
      case AlignText::TEXT_ALIGN_CENTER:
        m_fontPosition = {(rect.x + rect.w / 2.0f) - (textSize.x / 2.0f), (rect.y + rect.h / 2.0f) + (textSize.y / 4.0f)};
        break;
      default:
        LOG_ERROR(" | << Label: alignment not valid");
        break;
    }
  }

  // | ====================================================== |
  // | Own methods                                            |
  // | ====================================================== |
  void Label::SetText(const std::string& text)
  {
    // SetText keeps the font and size (assigning a string would build a new IText without font).
    this->m_text.SetText(text);
    this->m_reveal.Show(text);
    MarkLayoutDirty();
  }

  void Label::StartReveal(const std::string& text, float charsPerSecond)
  {
    this->m_text.SetText(text);   // full text: alignment / measures use it
    this->m_reveal.Start(text, charsPerSecond);
    MarkLayoutDirty();
  }

  void Label::FinishReveal(void)
  {
    this->m_reveal.Finish();
  }

  bool Label::IsRevealDone(void) const
  {
    return this->m_reveal.IsDone();
  }

  void Label::SetFont(Font& font)
  {
    this->m_text.SetFont(font.GetName());
    MarkLayoutDirty();
  }

  void Label::SetColorText(const Color& color)
  {
    this->m_colorText.ChangeColor(color);
  }

  void Label::SetFontSize(float size)
  {
    this->m_text.SetFontSize(size);
    MarkLayoutDirty();
  }

  void Label::SetOffset(const Vector2& offset)
  {
    this->m_offset = offset;
    MarkLayoutDirty();
  }

  void Label::SetTextAlign(AlignText position)
  {
    this->m_align = position;
    MarkLayoutDirty();
  }
}
