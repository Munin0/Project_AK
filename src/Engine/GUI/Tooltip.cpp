// | -------------------------------
#include "Tooltip.hpp"
// | -------------------------------
#include "Engine/Inputs/Mouse.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Render/Batching/RenderEntry.hpp"
#include "Engine/Render/Layers.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Render/RenderSpace.hpp"
#include "Engine/Text/LineWrap.hpp"
#include "Engine/Text/TextAPI.hpp"
#include "SDL3/SDL_mouse.h"
// | -------------------------------
#include <algorithm>
#include <vector>
// | -------------------------------

namespace
{
  constexpr float BELOW  = 28.0f;   // under the arrow of the cursor
  constexpr float ABOVE  = 10.0f;
  constexpr float MARGIN = 8.0f;    // to the edges of the window
}

namespace ENG
{
  std::optional<TooltipTarget> FindTooltip(ObjectPool& pool, const Vector2& point)
  {
    const std::vector<RenderEntry>& queue = pool.Sort();
    for (auto it = queue.rbegin(); it != queue.rend(); ++it)   // top layer first
    {
      const Object* object = pool.Get(it->m_id);
      if (!object || !object->IsVisible() || it->m_space != RenderSpace::Screen)
        continue;
      if (const auto* widget = dynamic_cast<const Widget*>(object))
      {
        if (auto target = widget->FindTooltip(point))
          return target;
      }
      if (object->CoversPointer(point))
        return std::nullopt;
    }
    return std::nullopt;
  }

  Tooltip::Tooltip(const std::string& name)
    : Widget(name, {0.0f, 0.0f}), m_text{""}
  {
    SetLayer(LAYER_TOOLTIP);
    SetBlocksPointer(false);
    SetVisible(false);
  }

  void Tooltip::SetFont(Font& font)
  {
    m_text.SetFont(font.GetName());
  }

  void Tooltip::SetFontSize(float size)
  {
    m_text.SetFontSize(size);
  }

  void Tooltip::SetMaxWidth(float width)
  {
    m_maxWidth = std::max(width, 1.0f);
  }

  void Tooltip::SetPadding(float padding)
  {
    m_padding = std::max(padding, 0.0f);
  }

  // | ====================================================== |
  // | Widget hooks                                           |
  // | ====================================================== |
  void Tooltip::UpdateWidget(float dt)
  {
    const PollEvent& input = PollEvent::Get();
    const Render&    render = Render::Get();
    const Vector2    mouse  = render.WindowToCanvas(GetMousePosition());
    ObjectPool*      pool   = GetPool();
    const bool       press  = input.IsMouseButtonPressRaw(SDL_BUTTON_LEFT) || input.IsMouseButtonPressRaw(SDL_BUTTON_RIGHT) ||
                             input.IsMouseButtonPressRaw(SDL_BUTTON_MIDDLE);
    const bool       look   = pool && IsEnabled() && !input.IsMouseCaptured();
    Step(look ? ENG::FindTooltip(*pool, mouse) : std::nullopt, mouse, press, render.GetCanvasView(), dt);
  }

  void Tooltip::DrawContent(Batch& b) const
  {
    (void)b;
    const Font* font = m_text.GetFont();
    if (!font)
      return;
    const Rectangle rect     = GetRect();
    const float     size     = m_text.GetFontSize();
    TextAPI&        api      = TextAPI::Get();
    const float     height   = api.GetMeasureTextEx(font, m_lines, size).y;
    const float     baseline = TextAPI::GetCenteredBaseline(rect.y + rect.h * 0.5f, m_lines, height);
    api.DrawTextEx(*font, {rect.x + m_padding, baseline}, m_lines, size, m_textColor);
  }

  // | ====================================================== |
  // | Own methods                                            |
  // | ====================================================== |
  void Tooltip::Step(const std::optional<TooltipTarget>& target, const Vector2& mouse, bool press, const Rectangle& view, float dt)
  {
    if (!target)
    {
      m_over      = nullptr;
      m_dismissed = false;
      m_time      = 0.0f;
      Close();
      return;
    }

    const Rectangle& area = target->m_area;
    if (target->m_widget != m_over || area.x != m_area.x || area.y != m_area.y || area.w != m_area.w || area.h != m_area.h)
    {
      m_over      = target->m_widget;
      m_area      = area;
      m_dismissed = false;
      m_time      = 0.0f;
      Close();
    }
    if (press)
    {
      m_dismissed = true;
      Close();
    }
    if (m_dismissed)
      return;

    if (IsVisible())   // it stays where it is; only its text may change
    {
      if (target->m_text != m_shown)
        Open(target->m_text);
      return;
    }
    m_time += dt;   // also while it moves: a hand on the mouse is never completely still
    if (m_time < m_delay)
      return;
    Open(target->m_text);
    SetPosition(Place(mouse, GetSize(), view));
  }

  Vector2 Tooltip::Place(const Vector2& mouse, const Vector2& size, const Rectangle& view)
  {
    float y = mouse.y + BELOW;
    if (y + size.y > view.y + view.h - MARGIN)
      y = mouse.y - ABOVE - size.y;
    const float right = view.x + view.w - MARGIN - size.x;
    return {std::max(std::min(mouse.x, right), view.x + MARGIN), std::max(y, view.y + MARGIN)};
  }

  void Tooltip::Open(const std::string& text)
  {
    m_shown = text;
    m_lines = text;
    Vector2 size{0.0f, 0.0f};
    if (const Font* font = m_text.GetFont())
    {
      m_lines = JoinLines(text, TextAPI::WrapLines(font, text, m_text.GetFontSize(), m_maxWidth));
      size    = TextAPI::Get().GetMeasureTextEx(font, m_lines, m_text.GetFontSize());
    }
    SetSize({size.x + 2.0f * m_padding, size.y + 2.0f * m_padding});
    SetVisible(true);
  }

  void Tooltip::Close(void)
  {
    m_shown.clear();
    SetVisible(false);
  }
}
