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
#include <initializer_list>
#include <memory>
#include <string>
#include <utility>
#include <vector>
// | -------------------------------

namespace ENG
{
  Panel::Panel(const std::string& name, const Vector2& size)
    : Widget(name, size)
  { }

  // | ====================================================== |
  // | Widget hooks                                           |
  // | ====================================================== |
  void Panel::OnStartWidget(void)
  {
    BeginChildLoop();
    for (const auto& child : m_children)
      if (child->IsAlive() && !child->HasStarted())
        child->RunStart();
    EndChildLoop();
  }

  void Panel::OnDestroyWidget(void)
  {
    BeginChildLoop();
    for (const auto& child : m_children)
      child->RunDestroy();   // only the started ones get OnDestroy()
    EndChildLoop();
  }

  void Panel::UpdateWidget(float dt)
  {
    // The panel's layout is already refreshed (Widget::Update), so anchored
    // children are placed against its current rectangle.
    BeginChildLoop();
    for (const auto& child : m_children)
      if (child->IsAlive())
        child->Update(dt);
    EndChildLoop();
  }

  void Panel::OnPointerWidget(const Vector2& mouse)
  {
    // Children see the pointer as covered when something above the panel covers
    // it, or when it is outside the panel and the children are clipped.
    bool covered = IsPointerCovered() || (m_clip && !CollisionPointRect(mouse, GetRect()));
    BeginChildLoop();   // a child's callback may add / remove children (e.g. a "Close" button)
    for (auto it = m_children.rbegin(); it != m_children.rend(); ++it)   // last drawn = on top
    {
      Widget* child = it->get();
      if (!child->IsAlive() || !child->IsVisible())
        continue;
      child->OnPointer(mouse, covered);
      if (!covered && child->IsAlive() && child->CoversPointer(mouse))
        covered = true;
    }
    EndChildLoop();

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
      if (child->IsAlive() && child->IsVisible())
        child->Draw(b);   // each child sets its own material
    if (m_clip)
      b.PopClipRect();
  }

  void Panel::OnEnabledChanged(bool enabled)
  {
    BeginChildLoop();   // a child's OnEnabledChanged may add / remove children
    for (const auto& child : m_children)
      if (child->IsAlive())
        child->NotifyParentEnabled(enabled);
    EndChildLoop();
  }

  bool Panel::CoversPointer(const Vector2& mouse) const
  {
    if (Widget::CoversPointer(mouse))
      return true;
    if (m_clip)
      return false;   // clipped children are never outside the panel
    for (const auto& child : m_children)
      if (child->IsAlive() && child->IsVisible() && child->CoversPointer(mouse))
        return true;
    return false;
  }

  std::optional<TooltipTarget> Panel::FindTooltip(const Vector2& point) const
  {
    if (!m_clip || CollisionPointRect(point, GetRect()))
    {
      for (auto it = m_children.rbegin(); it != m_children.rend(); ++it)
      {
        if (!(*it)->IsAlive() || !(*it)->IsVisible())
          continue;
        if (auto target = (*it)->FindTooltip(point))
          return target;
      }
    }
    return Widget::FindTooltip(point);
  }

  // | ====================================================== |
  // | Own methods                                            |
  // | ====================================================== |
  bool Panel::AddChildWidget(std::unique_ptr<Widget> child)
  {
    if (!child)
    {
      LOG_ERROR("Panel '" + GetName() + "': AddChild with a null widget");
      return false;
    }
    if (child->m_parent)
    {
      LOG_ERROR("Panel '" + GetName() + "': '" + child->GetName() + "' already has a parent");
      return false;
    }

    child->m_parent = this;
    // Without an anchor, the position it had is its place inside the panel.
    if (child->GetAnchor() == Anchor::None)
      child->SetAnchor(Anchor::TopLeft, child->GetPosition());
    child->MarkLayoutDirty();
    // Always through the pending list: added now if no walk is running, else
    // when the walk ends. It is started there if the panel already started.
    m_pendingChildren.push_back(std::move(child));
    if (m_walking == 0)
      ApplyChildChanges();
    return true;
  }

  Widget* Panel::FindChild(const std::string& name) const
  {
    for (const auto& child : m_children)
      if (child->IsAlive() && child->GetName() == name)
        return child.get();
    for (const auto& child : m_pendingChildren)
      if (child->IsAlive() && child->GetName() == name)
        return child.get();
    return nullptr;
  }

  bool Panel::RemoveChild(const std::string& name)
  {
    Widget* child = FindChild(name);
    if (!child)
      return false;

    child->RunDestroy();
    child->m_alive = false;   // skipped by every walk from now on
    m_hasRemoved = true;
    if (m_walking == 0)
      ApplyChildChanges();
    return true;
  }

  void Panel::ClearChildren(void)
  {
    for (auto* list : {&m_children, &m_pendingChildren})
      for (const auto& child : *list)
        if (child->IsAlive())
        {
          child->RunDestroy();
          child->m_alive = false;
        }
    m_hasRemoved = true;
    if (m_walking == 0)
      ApplyChildChanges();
  }

  void Panel::EndChildLoop(void)
  {
    if (--m_walking == 0 && (m_hasRemoved || !m_pendingChildren.empty()))
      ApplyChildChanges();
  }

  void Panel::ApplyChildChanges(void)
  {
    if (m_hasRemoved)
    {
      std::erase_if(m_children, [](const std::unique_ptr<Widget>& c) { return !c->IsAlive(); });
      m_hasRemoved = false;
    }

    std::vector<Widget*> added;
    for (auto& child : std::exchange(m_pendingChildren, {}))
      if (child->IsAlive())   // removed before it was added: dropped
      {
        added.push_back(child.get());
        m_children.push_back(std::move(child));
      }

    // A child's OnStart() may add / remove children: deferred like in any walk.
    if (HasStarted() && !added.empty())
    {
      BeginChildLoop();
      for (Widget* child : added)
        if (child->IsAlive() && !child->HasStarted())
          child->RunStart();
      EndChildLoop();
    }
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
