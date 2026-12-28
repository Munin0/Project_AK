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
#include <optional>
#include <string>
#include <utility>
// | -------------------------------

namespace ENG
{
  class Panel;
  class Widget;

  /// @brief A help text and what it is about (Widget::FindTooltip()).
  struct TooltipTarget
  {
    const Widget* m_widget = nullptr;
    Rectangle     m_area{};   ///< Of the widget, or of a part of it with its own text.
    std::string   m_text;
  };

  /**
   * @brief Point of the reference rectangle a Widget is attached to (SetAnchor()).
   *
   * The reference is the parent Panel (its content area) or, for a widget in
   * the pool, the visible part of the canvas (Render::GetCanvasView(): the
   * real window edges). None = no anchor: the widget stays where SetPosition()
   * put it.
   */
  enum class Anchor
  {
    None,         ///< Free position (SetPosition()). Default.
    TopLeft,      ///< Top-left corner.
    Top,          ///< Center of the top edge.
    TopRight,     ///< Top-right corner.
    Left,         ///< Center of the left edge.
    Center,       ///< Center.
    Right,        ///< Center of the right edge.
    BottomLeft,   ///< Bottom-left corner.
    Bottom,       ///< Center of the bottom edge.
    BottomRight   ///< Bottom-right corner.
  };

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
   * - Layout: an optional Anchor (SetAnchor()) that keeps it attached to a
   *   corner, an edge or the center of its parent Panel or of the window.
   * - Parent: a widget added to a Panel (Panel::AddChild()) is owned, updated,
   *   drawn and given the pointer by the Panel; it is hidden / disabled with it.
   *
   * It is a template: Widget decides *when* and the derived class *what*.
   * - Update() (final):    layout check, then UpdateWidget(dt).
   * - OnPointer() (final): hover (only if nothing above covers the pointer),
   *                        skip if disabled, then OnPointerWidget(mouse).
   * - Draw() (final):      background/outline for the state, then DrawContent(b).
   * - OnStart() / OnDestroy() (final): OnStartWidget() / OnDestroyWidget().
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
      void OnStart(void) final;
      void OnDestroy(void) final;
      void Update(float dt) final;
      void OnPointer(const Vector2& mouse, bool covered) final;
      void Draw(Batch& b) const final;

      /// @brief Covers its rectangle (if SetBlocksPointer(true)), so the widgets below get no hover.
      bool CoversPointer(const Vector2& mouse) const override;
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

      /// @brief Area where the children of the widget are anchored (Panel: minus the padding).
      virtual Rectangle GetContentRect(void) const { return GetRect(); }
      /// @}

      /// @name Layout
      /// @{

      /**
       * @brief Attaches the widget to a point of its parent Panel or of the window.
       *
       * The point of the widget given by @p anchor is placed on the same point
       * of the reference (e.g. BottomRight: its bottom-right corner on the
       * window's bottom-right corner), then moved by @p offset (x right, y down;
       * use negative values to move it inwards from the right / bottom).
       * It is kept: when the window, the parent or the size change, the widget
       * is placed again. While anchored, SetPosition() is overwritten: move it
       * with SetAnchorOffset().
       *
       * The reference is the parent Panel's content area; without a parent, the
       * visible canvas (Render::GetCanvasView(), the real window edges) for a
       * Screen widget. A World widget without a parent ignores the anchor.
       *
       * @param[in] anchor Point to attach to (Anchor::None = free position again).
       * @param[in] offset Distance from that point, in canvas units (or the parent's units).
       */
      void SetAnchor(Anchor anchor = Anchor::None, const Vector2& offset = {0.0f, 0.0f});

      /// @brief Changes only the distance to the anchor point (see SetAnchor()).
      void SetAnchorOffset(const Vector2& offset);

      /// @brief Current anchor (Anchor::None if it has a free position).
      Anchor GetAnchor(void) const { return m_anchor; }

      /// @brief Distance to the anchor point.
      const Vector2& GetAnchorOffset(void) const { return m_anchorOffset; }

      /// @brief Panel that owns the widget, or nullptr if it lives in the pool.
      Panel* GetParent(void) const { return m_parent; }

      /// @brief Whether the widget is drawn: visible, and so is every parent.
      bool IsShown(void) const;
      /// @}

      /// @name State
      /// @{

      /**
       * @brief Enables or disables the widget.
       *
       * A disabled widget does not get the mouse (no hover, no clicks) and is
       * drawn with the disabled background. Disabling a Panel disables its
       * children too (each keeps its own setting for when the Panel is enabled
       * again). Derived classes react in OnEnabledChanged() (e.g. a TextBox
       * drops the focus).
       *
       * @param[in] enabled false to disable it.
       */
      void SetEnabled(bool enabled);

      /// @brief Whether the widget is enabled: SetEnabled(true) and so is every parent.
      bool IsEnabled(void) const;

      /// @brief Whether the mouse is over the widget and nothing above covers it
      ///        (always false if disabled or hidden).
      bool IsHover(void) const { return m_hover; }

      /**
       * @brief Whether the widget hides the pointer from what is below it.
       *
       * true by default: over its rectangle, the objects below get no hover
       * (and clicks are taken by the top one). Set it to false for decoration
       * placed on top of other widgets (a text over a button), so the pointer
       * goes through.
       *
       * @param[in] blocks false to let the pointer go through.
       */
      void SetBlocksPointer(bool blocks) { m_blocksPointer = blocks; }

      /// @brief Whether the widget hides the pointer from what is below it.
      bool BlocksPointer(void) const { return m_blocksPointer; }

      /// @brief Current state (Disabled > Focused > Pressed > Hover > Normal).
      State GetState(void) const;
      /// @}

      /// @name Help
      /// @{

      /**
       * @brief Text that explains the widget, for the ENG::Tooltip of its pool.
       *
       * It is also the one of its children that have none (Panel). Empty = no help.
       */
      void SetTooltip(std::string text) { m_tooltip = std::move(text); }

      const std::string& GetTooltip(void) const { return m_tooltip; }

      /// @brief The help of a point: its text, if the point is inside. A widget with different
      ///        parts (Panel, Table) gives the one of the part. Not called while it is hidden.
      virtual std::optional<TooltipTarget> FindTooltip(const Vector2& point) const;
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
      /// @brief The widget entered its pool (or its Panel started): see Object::OnStart().
      virtual void OnStartWidget(void) {}

      /// @brief The widget is about to be destroyed: see Object::OnDestroy().
      virtual void OnDestroyWidget(void) {}

      /// @brief Per-frame logic of the widget (Label reveal, TextBox typing...).
      virtual void UpdateWidget(float dt) { (void)dt; }

      /// @brief Mouse logic of the widget; called only when visible and enabled.
      ///        IsHover() is already up to date (false if something above covers
      ///        the pointer). Consume the clicks you take.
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

      /// @brief Where the background and outline are drawn. The whole rectangle by
      ///        default; a Checkbox uses only its box, a Slider its track.
      virtual Rectangle GetBackgroundRect(void) const { return GetRect(); }

      /// @brief Whether an object above covered the pointer at the last OnPointer().
      bool IsPointerCovered(void) const { return m_pointerCovered; }

      /// @brief Asks for OnLayoutChanged() before the next update (text, font, alignment changed).
      void MarkLayoutDirty(void) { m_layoutDirty = true; }

      /// @brief Marks the widget as being pressed (Button while the mouse is held).
      void SetPressed(bool pressed) { m_pressed = pressed; }

      /// @brief @p color as it should be drawn in the current state (more transparent if disabled).
      Color StateTint(const Color& color) const;

    private:
      friend class Panel;   // sets m_parent and passes its enabled state down

      /// @brief Applies the anchor, then calls OnLayoutChanged() if the position,
      ///        size or a layout setting changed.
      void RefreshLayout(void);

      /// @brief Moves the widget to its anchor point (nothing if Anchor::None).
      void ApplyAnchor(void);

      /// @brief The parent Panel was enabled / disabled (Panel::OnEnabledChanged()).
      void NotifyParentEnabled(bool enabled);

      /// @brief Background and outline for the current state.
      void DrawBackground(Batch& b) const;

      WidgetStyle      m_style;                    ///< Colors per state.
      const AtlasData* m_texture = nullptr;        ///< Background tile atlas. Not owned. nullptr = colors.
      UVRect           m_textureRect{};            ///< UVs of the background tile.
      std::string      m_tooltip;                  ///< SetTooltip().
      Panel*           m_parent  = nullptr;        ///< Owner Panel (outlives the widget). nullptr = in the pool.
      Anchor           m_anchor  = Anchor::None;   ///< SetAnchor().
      Vector2          m_anchorOffset{0, 0};       ///< Distance to the anchor point.
      Vector2          m_lastPosition{0, 0};       ///< Position at the last layout.
      Vector2          m_lastSize{0, 0};           ///< Size at the last layout.
      bool             m_layoutDirty    = true;    ///< OnLayoutChanged() pending.
      bool             m_enabled        = true;    ///< SetEnabled() (own setting, without the parents).
      bool             m_hover          = false;   ///< Mouse over it and not covered (from OnPointer).
      bool             m_pointerCovered = false;   ///< Last OnPointer(): an object above covered the pointer.
      bool             m_blocksPointer  = true;    ///< SetBlocksPointer().
      bool             m_pressed        = false;   ///< SetPressed().
  };
}
