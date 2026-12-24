// | -------------------------------
#include "Checkbox.hpp"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/GUI/Widget.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Batching/Drawer.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Text/Font/Font.hpp"
#include "Engine/Text/TextAPI.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
#include "SDL3/SDL_mouse.h"
// | -------------------------------
#include <algorithm>
#include <string>
#include <utility>
// | -------------------------------

namespace ENG
{
  Checkbox::Checkbox(const std::string& name, const Vector2& size)
    : Widget(name, size), m_text{""}, m_textColor{Color::Black}, m_checkColor{Color::Black}
  { }

  // | ====================================================== |
  // | Widget hooks                                           |
  // | ====================================================== |
  void Checkbox::OnPointerWidget(const Vector2& mouse)
  {
    (void)mouse;
    // Check the hit first, then take the click (like Button).
    if (IsHover() && PollEvent::Get().ConsumeMouseButtonPress(SDL_BUTTON_LEFT))
      Toggle();
  }

  Rectangle Checkbox::GetBackgroundRect(void) const
  {
    const Rectangle rect = GetRect();
    const float     side = std::min(rect.w, rect.h);
    return {rect.x, rect.y + (rect.h - side) * 0.5f, side, side};
  }

  void Checkbox::DrawContent(Batch& b) const
  {
    (void)b;
    const Rectangle box = GetBackgroundRect();

    // Check mark: two strokes inside the box.
    if (m_checked)
    {
      const float   thickness = std::max(2.0f, box.w * 0.12f);
      const Vector2 start = {box.x + box.w * 0.22f, box.y + box.h * 0.52f};
      const Vector2 knee  = {box.x + box.w * 0.42f, box.y + box.h * 0.72f};
      const Vector2 end   = {box.x + box.w * 0.78f, box.y + box.h * 0.28f};
      const Color   color = StateTint(m_checkColor.GetColor());
      Drawer::DrawLine(start, knee, color, thickness);
      Drawer::DrawLine(knee, end, color, thickness);
    }

    // Text to the right of the box, vertically centered (same rule as Button).
    const Font* font = m_text.GetFont();
    if (m_text.GetText().empty() || !font)
      return;
    const Rectangle rect     = GetRect();
    auto&           api      = TextAPI::Get();
    const Vector2   textSize = api.GetMeasureTextEx(font, m_text.GetText(), m_text.GetFontSize());
    const Vector2   position = {box.x + box.w + box.w * 0.3f,
                                TextAPI::GetCenteredBaseline(rect.y + rect.h / 2.0f, m_text.GetText(), textSize.y)};
    api.DrawTextEx(*font, position, m_text.GetText(), m_text.GetFontSize(), StateTint(m_textColor.GetColor()));
  }

  // | ====================================================== |
  // | Own methods                                            |
  // | ====================================================== |
  void Checkbox::Toggle(void)
  {
    m_checked = !m_checked;
    if (m_onChange)
      m_onChange(m_checked);
  }

  void Checkbox::SetOnChange(ChangeCallback callback)
  {
    m_onChange = std::move(callback);
  }

  void Checkbox::SetText(const std::string& text)
  {
    m_text.SetText(text);
  }

  void Checkbox::SetFont(Font& font)
  {
    m_text.SetFont(font.GetName());
  }

  void Checkbox::SetTextSize(float size)
  {
    m_text.SetFontSize(size);
  }

  void Checkbox::SetTextColor(const Color& color)
  {
    m_textColor.ChangeColor(color);
  }

  void Checkbox::SetCheckColor(const Color& color)
  {
    m_checkColor.ChangeColor(color);
  }
}
