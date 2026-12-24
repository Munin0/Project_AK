// | -------------------------------
#include "Button.hpp"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/GUI/Widget.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Text/Font/Font.hpp"
#include "Engine/Text/TextAPI.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
#include "SDL3/SDL_mouse.h"
// | -------------------------------
#include <any>
#include <functional>
#include <string>
#include <utility>
// | -------------------------------

namespace ENG
{
  Button::Button(const std::string& name, const Vector2& size)
    : Widget{name, size}, m_callback{nullptr}, m_text{""}, m_fontColor{Color::Black}
  { }

  Button::Button(const std::string& name, const Vector2& size, ButtonCallback func)
    : Widget{name, size}, m_callback{func}, m_text{""}, m_fontColor{Color::Black}
  { }

  // | ====================================================== |
  // | Widget hooks                                           |
  // | ====================================================== |
  void Button::UpdateWidget(float dt)
  {
    (void)dt;
    // Pressed lasts while the claimed click is held.
    if (GetState() == State::Pressed && !PollEvent::Get().IsMouseButtonDown(SDL_BUTTON_LEFT))
      SetPressed(false);
  }

  void Button::OnPointerWidget(const Vector2& mouse)
  {
    (void)mouse;
    // Check the hit first, then take the click: only the button under the mouse eats it.
    if (IsHover() && PollEvent::Get().ConsumeMouseButtonPress(SDL_BUTTON_LEFT))
    {
      SetPressed(true);
      Action();
    }
  }

  void Button::DrawContent(Batch& b) const
  {
    (void)b;
    const Font* font = m_text.GetFont();
    if (m_text.GetText().empty() || !font)
      return;

    const Rectangle rect = GetRect();
    auto& api            = TextAPI::Get();
    const Vector2 textSize = api.GetMeasureTextEx(font, m_text.GetText(), m_text.GetFontSize());
    const Vector2 position = {
      (rect.x + rect.w / 2.0f) - (textSize.x / 2.0f),
      TextAPI::GetCenteredBaseline(rect.y + rect.h / 2.0f, m_text.GetText(), textSize.y)
    };
    api.DrawTextEx(*font, position, m_text.GetText(), m_text.GetFontSize(), StateTint(m_fontColor.GetColor()),
                   api.GetLineOffsets(font, m_text.GetText(), m_text.GetFontSize(), 0.5f));
  }

  // | ====================================================== |
  // | Own methods                                            |
  // | ====================================================== |
  void Button::Action()
  {
    if (m_callback == nullptr)
      return;
    this->m_callback(this->m_data);
  }

  void Button::SetFunction(ButtonCallback func)
  {
    if (func == nullptr)
      LOG_ERROR("Function not assigned to " + this->GetName());
    this->m_callback = std::move(func);
  }

  void Button::SetData(std::any data)
  {
    this->m_data = std::move(data);
  }

  std::any& Button::GetData(void)
  {
    return this->m_data;
  }

  const std::any& Button::GetData(void) const
  {
    return this->m_data;
  }

  void Button::SetText(const std::string& text)
  {
    this->m_text.SetText(text);
  }

  void Button::SetTextSize(float size)
  {
    this->m_text.SetFontSize(size);
  }

  void Button::SetTextColor(const Color& color)
  {
    this->m_fontColor.ChangeColor(color);
  }

  void Button::SetFont(Font& font)
  {
    this->m_text.SetFont(font.GetName());
  }
}
