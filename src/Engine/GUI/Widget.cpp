// | -------------------------------
#include "Widget.hpp"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Physics/Collision.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Batching/Drawer.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Image/AtlasData.hpp"
#include "Engine/Render/Layers.hpp"
#include "Engine/Render/RenderSpace.hpp"
#include "Engine/Services/AssetsManager.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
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
  }

  // | ====================================================== |
  // | Object hooks                                           |
  // | ====================================================== |
  void Widget::RefreshLayout(void)
  {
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

  void Widget::Update(float dt)
  {
    RefreshLayout();

    if (!IsVisible())
      m_hover = false;   // DispatchPointer skips hidden objects: do not keep a stale hover

    UpdateWidget(dt);
  }

  void Widget::OnPointer(const Vector2& mouse)
  {
    m_hover = m_enabled && CollisionPointRect(mouse, GetRect());
    if (m_enabled)
      OnPointerWidget(mouse);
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

  // | ====================================================== |
  // | Geometry                                               |
  // | ====================================================== |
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
  // | State                                                  |
  // | ====================================================== |
  void Widget::SetEnabled(bool enabled)
  {
    if (m_enabled == enabled)
      return;
    m_enabled = enabled;
    if (!enabled)
    {
      m_hover   = false;
      m_pressed = false;
    }
    OnEnabledChanged(enabled);
  }

  Widget::State Widget::GetState(void) const
  {
    if (!m_enabled)        return State::Disabled;
    if (IsFocusedWidget()) return State::Focused;
    if (m_pressed)         return State::Pressed;
    if (m_hover)           return State::Hover;
    return State::Normal;
  }

  Color Widget::StateTint(const Color& color) const
  {
    if (m_enabled)
      return color;
    return Color(color.m_r, color.m_g, color.m_b, color.m_a * 0.5f);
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
    const Rectangle rect  = GetRect();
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
