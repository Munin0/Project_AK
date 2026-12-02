// | -------------------------------
#include "Slider.hpp"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/GUI/Widget.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Batching/Drawer.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
#include "SDL3/SDL_mouse.h"
// | -------------------------------
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
// | -------------------------------

namespace ENG
{
  Slider::Slider(const std::string& name, const Vector2& size, float min, float max)
    : Widget(name, size), m_fillColor{Color(0.2f, 0.5f, 0.9f, 1.0f)}, m_thumbColor{Color::White}
  {
    SetRange(min, max);
    m_value = m_min;
  }

  // | ====================================================== |
  // | Widget hooks                                           |
  // | ====================================================== |
  void Slider::UpdateWidget(float dt)
  {
    (void)dt;
    // The drag lasts while the claimed click is held.
    if (m_dragging && !PollEvent::Get().IsMouseButtonDown(SDL_BUTTON_LEFT))
    {
      PollEvent::Get().ConsumeMouseButtonRelease(SDL_BUTTON_LEFT);
      m_dragging = false;
      SetPressed(false);
    }
  }

  void Slider::OnPointerWidget(const Vector2& mouse)
  {
    auto& pEvent = PollEvent::Get();
    if (IsHover() && pEvent.ConsumeMouseButtonPress(SDL_BUTTON_LEFT))
    {
      m_dragging = true;
      SetPressed(true);
    }
    // Keeps following the mouse outside the widget until the button goes up.
    if (m_dragging && pEvent.IsMouseButtonDown(SDL_BUTTON_LEFT))
      SetFromMouse(mouse.x);
  }

  Rectangle Slider::GetBackgroundRect(void) const
  {
    // The track goes from the thumb's center at one end to its center at the other.
    const Rectangle rect   = GetRect();
    const float     inset  = std::min(m_thumbWidth * 0.5f, rect.w * 0.5f);
    const float     height = std::min(m_trackHeight, rect.h);
    return {rect.x + inset, rect.y + (rect.h - height) * 0.5f, rect.w - 2.0f * inset, height};
  }

  void Slider::DrawContent(Batch& b) const
  {
    (void)b;
    const Rectangle track = GetBackgroundRect();
    const Rectangle thumb = GetThumbRect();

    // Filled part: from the left end to the center of the thumb.
    const float filled = (thumb.x + thumb.w * 0.5f) - track.x;
    if (filled > 0.0f)
      Drawer::DrawRectangle(Rectangle{track.x, track.y, filled, track.h}, StateTint(m_fillColor.GetColor()));

    Drawer::DrawRectangle(thumb, StateTint(m_thumbColor.GetColor()));
    const WidgetStyle& style = GetStyle();
    if (style.m_outlineThickness > 0.0f)
    {
      const bool   active  = IsHover() || m_dragging;
      const Color& outline = active ? style.m_outlineFocused : style.m_outline;
      Drawer::DrawRectangleOutline(thumb, StateTint(outline), style.m_outlineThickness);
    }
  }

  void Slider::OnEnabledChanged(bool enabled)
  {
    if (!enabled)
      m_dragging = false;   // Widget already cleared the Pressed state
  }

  // | ====================================================== |
  // | Own methods                                            |
  // | ====================================================== |
  float Slider::Snap(float value) const
  {
    value = std::clamp(value, m_min, m_max);
    if (m_step > 0.0f)
      value = std::min(m_max, m_min + std::round((value - m_min) / m_step) * m_step);
    return value;
  }

  void Slider::SetFromMouse(float mouseX)
  {
    const Rectangle track = GetBackgroundRect();
    const float     t     = track.w > 0.0f ? std::clamp((mouseX - track.x) / track.w, 0.0f, 1.0f) : 0.0f;
    const float     value = Snap(m_min + t * (m_max - m_min));
    if (value == m_value)
      return;
    m_value = value;
    if (m_onChange)
      m_onChange(m_value);
  }

  Rectangle Slider::GetThumbRect(void) const
  {
    const Rectangle rect  = GetRect();
    const Rectangle track = GetBackgroundRect();
    const float     range = m_max - m_min;
    const float     t     = range > 0.0f ? (m_value - m_min) / range : 0.0f;
    const float     width = std::min(m_thumbWidth, rect.w);
    return {track.x + track.w * t - width * 0.5f, rect.y, width, rect.h};
  }

  void Slider::SetValue(float value)
  {
    m_value = Snap(value);
  }

  void Slider::SetRange(float min, float max)
  {
    if (max < min)
      std::swap(min, max);
    m_min   = min;
    m_max   = max;
    m_value = Snap(m_value);
  }

  void Slider::SetStep(float step)
  {
    m_step  = std::max(0.0f, step);
    m_value = Snap(m_value);
  }

  void Slider::SetOnChange(ChangeCallback callback)
  {
    m_onChange = std::move(callback);
  }

  void Slider::SetTrackHeight(float height)
  {
    m_trackHeight = std::max(1.0f, height);
  }

  void Slider::SetThumbWidth(float width)
  {
    m_thumbWidth = std::max(1.0f, width);
  }

  void Slider::SetFillColor(const Color& color)
  {
    m_fillColor.ChangeColor(color);
  }

  void Slider::SetThumbColor(const Color& color)
  {
    m_thumbColor.ChangeColor(color);
  }
}
