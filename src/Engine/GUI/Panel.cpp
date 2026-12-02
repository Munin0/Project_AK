// | -------------------------------
#include "Panel.hpp"
// | -------------------------------
#include "Engine/GUI/Widget.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Physics/Collision.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
#include "SDL3/SDL_mouse.h"
// | -------------------------------
#include <algorithm>
#include <memory>
#include <string>
#include <utility>
// | -------------------------------

namespace ENG
{
  Panel::Panel(const std::string& name, const Vector2& size)
    : Widget(name, size)
  { }

  // | ====================================================== |
  // | Widget hooks                                           |
  // | ====================================================== |
  void Panel::UpdateWidget(float dt)
  {
    // The panel's layout is already refreshed (Widget::Update), so anchored
    // children are placed against its current rectangle.
    for (const auto& child : m_children)
      child->Update(dt);
  }

  void Panel::OnPointerWidget(const Vector2& mouse)
  {
    // Children see the pointer as covered when something above the panel covers
    // it, or when it is outside the panel and the children are clipped.
    bool covered = IsPointerCovered() || (m_clip && !CollisionPointRect(mouse, GetRect()));
    for (auto it = m_children.rbegin(); it != m_children.rend(); ++it)   // last drawn = on top
    {
      Widget* child = it->get();
      if (!child->IsVisible())
        continue;
      child->OnPointer(mouse, covered);
      if (!covered && child->CoversPointer(mouse))
        covered = true;
    }

    // A click on the empty area of the panel stops here: the world below does not get it.
    if (IsHover() && BlocksPointer())
      PollEvent::Get().ConsumeMouseButtonPress(SDL_BUTTON_LEFT);
  }

  void Panel::DrawContent(Batch& b) const
  {
    if (m_children.empty())
      return;

    const Rectangle rect = GetRect();
    if (m_clip)
      b.PushClipRect({rect.x, rect.y, rect.w, rect.h});
    for (const auto& child : m_children)
      if (child->IsVisible())
        child->Draw(b);   // each child sets its own material
    if (m_clip)
      b.PopClipRect();
  }

  void Panel::OnEnabledChanged(bool enabled)
  {
    for (const auto& child : m_children)
      child->NotifyParentEnabled(enabled);
  }

  bool Panel::CoversPointer(const Vector2& mouse) const
  {
    if (Widget::CoversPointer(mouse))
      return true;
    if (m_clip)
      return false;   // clipped children are never outside the panel
    for (const auto& child : m_children)
      if (child->IsVisible() && child->CoversPointer(mouse))
        return true;
    return false;
  }

  // | ====================================================== |
  // | Own methods                                            |
  // | ====================================================== |
  void Panel::AddChildWidget(std::unique_ptr<Widget> child)
  {
    if (!child)
    {
      LOG_ERROR(" | << Panel '" + GetName() + "': AddChild with a null widget");
      return;
    }
    if (child->m_parent)
    {
      LOG_ERROR(" | << Panel '" + GetName() + "': '" + child->GetName() + "' already has a parent");
      return;
    }

    child->m_parent = this;
    // Without an anchor, the position it had is its place inside the panel.
    if (child->GetAnchor() == Anchor::None)
      child->SetAnchor(Anchor::TopLeft, child->GetPosition());
    child->MarkLayoutDirty();
    m_children.push_back(std::move(child));
  }

  Widget* Panel::FindChild(const std::string& name) const
  {
    for (const auto& child : m_children)
      if (child->GetName() == name)
        return child.get();
    return nullptr;
  }

  bool Panel::RemoveChild(const std::string& name)
  {
    auto it = std::find_if(m_children.begin(), m_children.end(),
                           [&name](const std::unique_ptr<Widget>& c) { return c->GetName() == name; });
    if (it == m_children.end())
      return false;
    m_children.erase(it);
    return true;
  }

  void Panel::ClearChildren(void)
  {
    m_children.clear();
  }

  void Panel::SetPadding(float padding)
  {
    m_padding = std::max(0.0f, padding);
    // The children are anchored to the content area: place them again.
    for (const auto& child : m_children)
      child->MarkLayoutDirty();
  }

  Rectangle Panel::GetContentRect(void) const
  {
    const Rectangle rect = GetRect();
    return {rect.x + m_padding, rect.y + m_padding,
            std::max(0.0f, rect.w - 2.0f * m_padding), std::max(0.0f, rect.h - 2.0f * m_padding)};
  }
}
