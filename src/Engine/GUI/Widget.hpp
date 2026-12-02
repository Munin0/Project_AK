// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/Object/Object.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Image/AtlasData.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <string>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Look of a Widget: background and outline colors per state.
   *
   * The background of each state is used as is; set the hover / pressed
   * colors different from the normal one to get visual feedback.
   */
  struct WidgetStyle
  {
    Color m_background         = Color::White;               ///< Normal background.
    Color m_backgroundHover    = Color::White;               ///< Mouse over it.
    Color m_backgroundPressed  = Color::White;               ///< Being pressed (Button).
    Color m_backgroundDisabled = Color(0.8f, 0.8f, 0.8f, 1); ///< SetEnabled(false).
    Color m_outline            = Color::Black;               ///< Outline.
    Color m_outlineFocused     = Color::Black;               ///< Outline while focused (TextBox).
    float m_outlineThickness   = 1.0f;                       ///< 0 = no outline.
    bool  m_drawBackground     = true;                       ///< false = transparent (text only).
  };

  /**
   * @brief Base class of every UI element (Button, Label, TextBox...).
   *
   * A Widget is an Object, so it lives in the scene pool like any other: it is
   * sorted by layer, drawn by RenderObjects, updated by UpdateObjects and gets
   * the mouse from DispatchPointer. By default it is on LAYER_UI and in Screen
   * space (fixed pixels); both can be changed (SetLayer, SetRenderSpace).
   *
   * It holds what every widget shares, so each one only adds its own part:
   * - Geometry: one rectangle (position + IBoundingBox size), so the click area
   *   is always what is drawn. Position or size changes, however they are made,
   *   are detected and OnLayoutChanged() is called before the next update.
   * - State: Normal, Hover, Pressed, Focused, Disabled (GetState()).
   * - Style: background/outline colors per state, or an atlas texture.
   *
   * It is a template: Widget decides *when* and the derived class *what*.
   * - Update() (final):    layout check, then UpdateWidget(dt).
   * - OnPointer() (final): hover, skip if disabled, then OnPointerWidget(mouse).
   * - Draw() (final):      background/outline for the state, then DrawContent(b).
   *
   * @code
   * class Checkbox : public ENG::Widget
   * {
   *   protected:
   *     void OnPointerWidget(const Vector2& mouse) override { if (IsHover() && Consume...) m_on = !m_on; }
   *     void DrawContent(Batch& b) const override         { if (m_on) Drawer::DrawRectangle(...); }
   * };
   * @endcode
   */
  class Widget : public Object
  {
    public:
      /// @brief Visual / interaction state, in priority order (Disabled wins).
      enum class State { Normal, Hover, Pressed, Focused, Disabled };

      /**
       * @brief Creates a widget with a size; it is placed with SetPosition().
       *
       * @param[in] name Name of the widget.
       * @param[in] size Size: { width, height }.
       */
      Widget(const std::string& name, const Vector2& size);

      /// @brief Default destructor.
      ~Widget() override = default;

      /// @name Object hooks (fixed order; derived classes use the *Widget hooks)
      /// @{
      void Update(float dt) final;
      void OnPointer(const Vector2& mouse) final;
      void Draw(Batch& b) const final;
      /// @}

      /// @name Geometry
      /// @{

      /**
       * @brief Changes the size of the widget (and of its click area).
       *
       * @param[in] size New size: { width, height }.
       */
      void SetSize(const Vector2& size);

      /// @brief Size of the widget.
      Vector2 GetSize(void) const;

      /// @brief Rectangle of the widget: { x, y, w, h } (position and size).
      Rectangle GetRect(void) const;
      /// @}

      /// @name State
      /// @{

      /**
       * @brief Enables or disables the widget.
       *
       * A disabled widget does not get the mouse (no hover, no clicks) and is
       * drawn with the disabled background. Derived classes react in
       * OnEnabledChanged() (e.g. a TextBox drops the focus).
       *
       * @param[in] enabled false to disable it.
       */
      void SetEnabled(bool enabled);

      /// @brief Whether the widget is enabled.
      bool IsEnabled(void) const { return m_enabled; }

      /// @brief Whether the mouse is over the widget (always false if disabled or hidden).
      bool IsHover(void) const { return m_hover; }

      /// @brief Current state (Disabled > Focused > Pressed > Hover > Normal).
      State GetState(void) const;
      /// @}

      /// @name Style
      /// @{

      /// @brief Replaces the whole style.
      void SetStyle(const WidgetStyle& style) { m_style = style; }

      /// @brief The current style.
      const WidgetStyle& GetStyle(void) const { return m_style; }

      /**
       * @brief Sets the background of every state except Disabled (flat look).
       *
       * @param[in] color New background color.
       */
      void SetBackgroundColor(const Color& color);

      /**
       * @brief Sets the outline color (normal and focused).
       *
       * @param[in] color New outline color.
       */
      void SetOutlineColor(const Color& color);

      /**
       * @brief Draws an atlas tile as background instead of the colors.
       *
       * @param[in] atlas    Key of the atlas (must be loaded).
       * @param[in] tileName Name of the tile inside the atlas.
       */
      void SetTexture(const std::string& atlas, const std::string& tileName);
      /// @}

    protected:
      /// @brief Per-frame logic of the widget (Label reveal, TextBox typing...).
      virtual void UpdateWidget(float dt) { (void)dt; }

      /// @brief Mouse logic of the widget; called only when visible and enabled.
      ///        IsHover() is already up to date. Consume the clicks you take.
      virtual void OnPointerWidget(const Vector2& mouse) { (void)mouse; }

      /// @brief Draws what is inside the widget (text, caret, check mark...).
      virtual void DrawContent(Batch& b) const = 0;

      /// @brief Position, size or a layout setting changed: recompute what depends on it.
      ///        Called from Update(), before UpdateWidget().
      virtual void OnLayoutChanged(void) {}

      /// @brief Called after SetEnabled() changed the state.
      virtual void OnEnabledChanged(bool enabled) { (void)enabled; }

      /// @brief Whether the widget has the focus (TextBox). Used by GetState().
      virtual bool IsFocusedWidget(void) const { return false; }

      /// @brief Asks for OnLayoutChanged() before the next update (text, font, alignment changed).
      void MarkLayoutDirty(void) { m_layoutDirty = true; }

      /// @brief Marks the widget as being pressed (Button while the mouse is held).
      void SetPressed(bool pressed) { m_pressed = pressed; }

      /// @brief @p color as it should be drawn in the current state (more transparent if disabled).
      Color StateTint(const Color& color) const;

    private:
      /// @brief Calls OnLayoutChanged() if the position, size or a layout setting changed.
      void RefreshLayout(void);

      /// @brief Background and outline for the current state.
      void DrawBackground(Batch& b) const;

      WidgetStyle      m_style;                 ///< Colors per state.
      const AtlasData* m_texture = nullptr;     ///< Background tile atlas. Not owned. nullptr = colors.
      UVRect           m_textureRect{};         ///< UVs of the background tile.
      Vector2          m_lastPosition{0, 0};    ///< Position at the last layout.
      Vector2          m_lastSize{0, 0};        ///< Size at the last layout.
      bool             m_layoutDirty = true;    ///< OnLayoutChanged() pending.
      bool             m_enabled     = true;    ///< SetEnabled().
      bool             m_hover       = false;   ///< Mouse over it (from OnPointer).
      bool             m_pressed     = false;   ///< SetPressed().
  };
}
