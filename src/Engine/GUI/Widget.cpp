// | -------------------------------
#include "Widget.hpp"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/GUI/Panel.hpp"
#include "Engine/Physics/Collision.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Batching/Drawer.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Image/AtlasData.hpp"
#include "Engine/Render/Layers.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Render/RenderSpace.hpp"
#include "Engine/Services/AssetsManager.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Services/TimeMode.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <optional>
#include <string>
// | -------------------------------

namespace ENG
{
  Widget::Widget(const std::string& name, const Vector2& size)
    : Object(name)
  {
    AddComponent<IBoundingBox>(size);
    SetLayer(LAYER_UI);
    SetRenderSpace(RenderSpace::Screen);
    SetTimeMode(TimeMode::Unscaled);   // UI keeps running in a pause menu
  }

  namespace
  {
    /// @brief Where the anchor sits in the reference, per axis: 0 = start, 0.5 = center, 1 = end.
    Vector2 AnchorFactor(Anchor anchor)
    {
      switch (anchor)
      {
        case Anchor::TopLeft:     return {0.0f, 0.0f};
        case Anchor::Top:         return {0.5f, 0.0f};
        case Anchor::TopRight:    return {1.0f, 0.0f};
        case Anchor::Left:        return {0.0f, 0.5f};
        case Anchor::Center:      return {0.5f, 0.5f};
        case Anchor::Right:       return {1.0f, 0.5f};
        case Anchor::BottomLeft:  return {0.0f, 1.0f};
        case Anchor::Bottom:      return {0.5f, 1.0f};
        case Anchor::BottomRight: return {1.0f, 1.0f};
        case Anchor::None:        break;
      }
      return {0.0f, 0.0f};
    }
  }

  /// Object hooks
  void Widget::ApplyAnchor(void)
  {
    if (m_anchor == Anchor::None)
      return;

    // Reference: the parent's content area, or the visible canvas (window edges).
    Rectangle reference;
    if (m_parent)
      reference = m_parent->GetContentRect();
    else if (GetRenderSpace() == RenderSpace::Screen)
      reference = Render::Get().GetCanvasView();
    else
      return;   // a World widget in the pool has nothing to attach to

    // The same point of the widget goes on the anchor point of the reference.
    const Vector2 factor = AnchorFactor(m_anchor);
    const Vector2 size   = GetSize();
    const Vector2 target = {reference.x + (reference.w - size.x) * factor.x + m_anchorOffset.x,
                            reference.y + (reference.h - size.y) * factor.y + m_anchorOffset.y};
    if (target != GetPosition())
      SetPosition(target);
  }

  void Widget::RefreshLayout(void)
  {
    // Parents refresh before their children (Panel), so the reference is up to date.
    ApplyAnchor();

    // Detect any change of position or size (SetPosition, SetSize, the transform...).
    const Vector2 position = GetPosition();
    const Vector2 size     = GetSize();
    if (m_layoutDirty || position.x != m_lastPosition.x || position.y != m_lastPosition.y || size.x != m_lastSize.x || size.y != m_lastSize.y)
    {
      m_lastPosition = position;
      m_lastSize     = size;
      m_layoutDirty  = false;
      OnLayoutChanged();
    }
  }

  void Widget::OnStart(void)
  {
    OnStartWidget();
  }

  void Widget::OnDestroy(void)
  {
    OnDestroyWidget();
  }

  void Widget::Update(float dt)
  {
    RefreshLayout();

    // hidden (or its Panel is): nobody gives it the pointer, do not keep a stale hover
    if (!IsShown())
      m_hover = false;

    UpdateWidget(dt);
  }

  void Widget::OnPointer(const Vector2& mouse, bool covered)
  {
    RefreshLayout();   // the pointer comes before Update(): use the current rectangle
    // Only the top widget under the mouse is in hover: covered = one above took it.
    const bool enabled = IsEnabled();
    m_pointerCovered   = covered;
    m_hover            = enabled && !covered && CollisionPointRect(mouse, GetRect());
    if (enabled)
      OnPointerWidget(mouse);
  }

  bool Widget::CoversPointer(const Vector2& mouse) const
  {
    return m_blocksPointer && CollisionPointRect(mouse, GetRect());
  }

  void Widget::Draw(Batch& b) const
  {
    if(HasComponent<IMaterial>())
    {
      auto m = GetComponent<IMaterial>();
      b.SetMaterial(m->GetShader());
    }
    else
    {
      b.SetMaterial(nullptr);
    }

    // Normally done in Update(); this covers a widget drawn before its first update
    // (created mid-frame) or moved after it. Pool objects are never really const.
    const_cast<Widget*>(this)->RefreshLayout();
    DrawBackground(b);
    DrawContent(b);
  }

  /// Geometry
  void Widget::SetSize(const Vector2& size)
  {
    if (auto* box = GetComponent<IBoundingBox>())
      box->ChangeSize(size);
  }

  Vector2 Widget::GetSize(void) const
  {
    const auto* box = GetComponent<IBoundingBox>();
    return box ? box->GetSize() : Vector2{0.0f, 0.0f};
  }

  Rectangle Widget::GetRect(void) const
  {
    const Vector2 position = GetPosition();
    const Vector2 size     = GetSize();
    return {position.x, position.y, size.x, size.y};
  }

  // | ====================================================== |
  // | Layout                                                 |
  // | ====================================================== |
  void Widget::SetAnchor(Anchor anchor, const Vector2& offset)
  {
    m_anchor       = anchor;
    m_anchorOffset = offset;
    MarkLayoutDirty();
  }

  void Widget::SetAnchorOffset(const Vector2& offset)
  {
    m_anchorOffset = offset;
    MarkLayoutDirty();
  }

  bool Widget::IsShown(void) const
  {
    return IsVisible() && (!m_parent || m_parent->IsShown());
  }

  // | ====================================================== |
  // | State                                                  |
  // | ====================================================== |
  bool Widget::IsEnabled(void) const
  {
    return m_enabled && (!m_parent || m_parent->IsEnabled());
  }

  void Widget::SetEnabled(bool enabled)
  {
    // Only the effective state matters: enabling a child of a disabled Panel changes nothing yet.
    const bool wasEnabled = IsEnabled();
    m_enabled             = enabled;
    const bool isEnabled  = IsEnabled();
    if (wasEnabled == isEnabled)
      return;
    if (!isEnabled)
    {
      m_hover   = false;
      m_pressed = false;
    }
    OnEnabledChanged(isEnabled);
  }

  void Widget::NotifyParentEnabled(bool enabled)
  {
    if (!m_enabled)
      return;   // disabled by its own setting: the parent changes nothing
    if (!enabled)
    {
      m_hover   = false;
      m_pressed = false;
    }
    OnEnabledChanged(enabled);
  }

  Widget::State Widget::GetState(void) const
  {
    if (!IsEnabled())      return State::Disabled;
    if (IsFocusedWidget()) return State::Focused;
    if (m_pressed)         return State::Pressed;
    if (m_hover)           return State::Hover;
    return State::Normal;
  }

  Color Widget::StateTint(const Color& color) const
  {
    if (IsEnabled())
      return color;
    return Color(color.m_r, color.m_g, color.m_b, color.m_a * 0.5f);
  }

  // | ====================================================== |
  // | Help                                                   |
  // | ====================================================== |
  std::optional<TooltipTarget> Widget::FindTooltip(const Vector2& point) const
  {
    const Rectangle rect = GetRect();
    if (m_tooltip.empty() || !CollisionPointRect(point, rect))
      return std::nullopt;
    return TooltipTarget{this, rect, m_tooltip};
  }

  // | ====================================================== |
  // | Style                                                  |
  // | ====================================================== |
  void Widget::SetBackgroundColor(const Color& color)
  {
    m_style.m_background        = color;
    m_style.m_backgroundHover   = color;
    m_style.m_backgroundPressed = color;
  }

  void Widget::SetOutlineColor(const Color& color)
  {
    m_style.m_outline        = color;
    m_style.m_outlineFocused = color;
  }

  void Widget::SetTexture(const std::string& atlas, const std::string& tileName)
  {
    m_texture = Services::Assets().GetAtlas(atlas);
    if (m_texture)
      m_textureRect = GetTileUV(*m_texture, tileName);
  }

  void Widget::DrawBackground(Batch& b) const
  {
    const Rectangle rect  = GetBackgroundRect();
    const State     state = GetState();

    if (m_texture)
    {
      b.DrawAtlasSprite(
          {rect.x, rect.y}, {rect.w, rect.h},
          m_texture->m_atlasLayer,
          m_textureRect.m_uvMin, m_textureRect.m_uvMax,
          StateTint(Color::White), 0.0f
      );
      return;
    }

    if (m_style.m_drawBackground)
    {
      const Color& background =
        state == State::Disabled ? m_style.m_backgroundDisabled
        : state == State::Pressed ? m_style.m_backgroundPressed
        : state == State::Hover   ? m_style.m_backgroundHover
        :                           m_style.m_background;
      Drawer::DrawRectangle(rect, background);
    }

    if (m_style.m_outlineThickness > 0.0f)
    {
      const Color& outline = ( state == State::Focused  || state == State::Hover) ? m_style.m_outlineFocused : m_style.m_outline;
      Drawer::DrawRectangleOutline(rect, StateTint(outline), m_style.m_outlineThickness);
    }
  }
}
