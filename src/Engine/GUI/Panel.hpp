// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/GUI/Widget.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <cstddef>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
// | -------------------------------

namespace ENG
{
  /**
   * @brief UI container: a Widget that owns other widgets (its children).
   *
   * The Panel is the one in the pool; its children are not. It updates them,
   * draws them on top of its background (in the order they were added) and
   * gives them the pointer (the last added first), so they move, hide and
   * get disabled with it. The layer and RenderSpace of a child are ignored:
   * it is drawn where and when its Panel is. Panels can hold Panels.
   *
   * - Position: a child is placed with an Anchor inside the content area
   *   (the rectangle minus SetPadding()). A child added without an anchor gets
   *   Anchor::TopLeft with its current position as offset, so SetPosition()
   *   before AddChild() means "this far from the top-left corner of the panel".
   * - Clip: by default, what the children draw outside the panel is cut
   *   (Batch::PushClipRect()), and the pointer outside it does not reach them
   *   (a list that scrolls, text longer than the box...). SetClip(false) turns it off.
   * - Pointer: the panel covers its rectangle (the widgets below get no hover)
   *   and takes the left clicks on its empty area, so they do not reach the
   *   world below. SetBlocksPointer(false) for a panel used only to group (an
   *   invisible HUD root over the whole window).
   *
   * Game code keeps the ObjectID of the panel and reaches the children by
   * name (GetChild()); AddChild() returns the child only to set it up.
   *
   * Usage:
   * @code
   * auto* panel = static_cast<ENG::Panel*>(m_pool.Get(m_pool.Add(
   *   std::make_unique<ENG::Panel>("Options", ENG::Vector2{600.0f, 400.0f}))));
   * panel->SetAnchor(ENG::Anchor::Center);
   * panel->SetPadding(20.0f);
   *
   * auto* music = panel->AddChild(std::make_unique<ENG::Slider>("Music", ENG::Vector2{300.0f, 30.0f}));
   * music->SetAnchor(ENG::Anchor::Top, {0.0f, 40.0f});
   *
   * // later, from the panel's ObjectID:
   * auto* slider = static_cast<ENG::Panel*>(m_pool.Get(m_optionsId))->GetChild<ENG::Slider>("Music");
   * @endcode
   *
   * Children can be added or removed at any time, also from a child's
   * callback or OnPointer: while the panel walks its children the change is
   * deferred and applied when the walk ends (a removed child is skipped at
   * once). Lifecycle: the panel calls OnStart() on its children when it
   * starts (or when they are added to a started panel) and OnDestroy() when
   * they are removed or the panel itself is destroyed.
   */
  class Panel : public Widget
  {
    public:
      /**
       * @brief Creates an empty panel.
       *
       * @param[in] name Name of the panel.
       * @param[in] size Size of the panel: { width, height }.
       */
      Panel(const std::string& name, const Vector2& size);

      /// @brief Destroys the panel and its children.
      ~Panel() override = default;

      /// @name Children
      /// @{

      /**
       * @brief Adds a child; the panel takes ownership of it.
       *
       * @tparam T Type of the child (a Widget).
       * @param[in] child Widget to add. Without an anchor, its position is taken
       *                  as the offset from the top-left of the content area.
       * @return The child, to set it up (valid while it is in the panel), or
       *         nullptr if @p child was null or already had a parent (logged).
       */
      template<typename T>
      T* AddChild(std::unique_ptr<T> child)
      {
        static_assert(std::is_base_of_v<Widget, T>, "Panel children must be Widgets");
        T* raw = child.get();
        return AddChildWidget(std::move(child)) ? raw : nullptr;
      }

      /**
       * @brief Finds a child by name (direct children only).
       *
       * @tparam T Type expected (Widget by default).
       * @param[in] name Name of the child.
       * @return The child, or nullptr if there is none with that name or it is
       *         not a T.
       */
      template<typename T = Widget>
      T* GetChild(const std::string& name) const
      {
        static_assert(std::is_base_of_v<Widget, T>, "Panel children are Widgets");
        return dynamic_cast<T*>(FindChild(name));
      }

      /**
       * @brief Removes (destroys) a child.
       *
       * It gets OnDestroy() at once (if it had started); if the panel is
       * walking its children, the child is skipped from now on and destroyed
       * when the walk ends.
       *
       * @param[in] name Name of the child.
       * @return false if there is no child with that name.
       */
      bool RemoveChild(const std::string& name);

      /// @brief Removes (destroys) every child, like RemoveChild().
      void ClearChildren(void);

      /// @brief Number of children (a removed one counts until the walk that removed it ends).
      size_t GetChildCount(void) const { return m_children.size(); }

      /**
       * @brief Returns a child by its position in the add order (tools: debug UI inspector).
       *
       * @param[in] index From 0 to GetChildCount() - 1.
       * @return The child, or nullptr if @p index is out of range.
       */
      Widget* GetChildAt(size_t index) const { return index < m_children.size() ? m_children[index].get() : nullptr; }
      /// @}

      /// @name Layout
      /// @{

      /**
       * @brief Space between the border and the area where children are anchored.
       *
       * @param[in] padding Padding on the four sides. Defaults to 0.
       */
      void SetPadding(float padding);

      /// @brief Current padding.
      float GetPadding(void) const { return m_padding; }

      /// @brief The rectangle minus the padding: where children are anchored.
      Rectangle GetContentRect(void) const override;

      /**
       * @brief Whether the children are cut at the border of the panel.
       *
       * @param[in] clip false to let them draw (and get the pointer) outside. Defaults to true.
       */
      void SetClip(bool clip) { m_clip = clip; }

      /// @brief Whether the children are cut at the border of the panel.
      bool GetClip(void) const { return m_clip; }
      /// @}

      /// @brief Its rectangle, plus the children that stick out when the clip is off.
      bool CoversPointer(const Vector2& mouse) const override;

      /// @brief The help of the top child there that has any, or its own.
      std::optional<TooltipTarget> FindTooltip(const Vector2& point) const override;

    protected:
      /// @brief Starts the children. A derived panel that overrides it must call it.
      void OnStartWidget(void) override;

      /// @brief Calls OnDestroy() on the children. A derived panel that overrides it must call it.
      void OnDestroyWidget(void) override;

      /// @brief Updates the children.
      void UpdateWidget(float dt) override;

      /// @brief Gives the pointer to the children (top first), then takes the clicks on its empty area.
      void OnPointerWidget(const Vector2& mouse) override;

      /// @brief Draws the visible children, clipped to the panel.
      void DrawContent(Batch& b) const override;

      /// @brief Disables / enables the children with it.
      void OnEnabledChanged(bool enabled) override;

    private:
      /// @brief Non-template part of AddChild(): stores it and sets its parent and anchor.
      /// @return false if @p child is null or already has a parent (logged; it is destroyed).
      bool AddChildWidget(std::unique_ptr<Widget> child);

      /// @brief Starts a walk over the children: changes are deferred until EndChildLoop().
      void BeginChildLoop(void) { ++m_walking; }

      /// @brief Ends a walk; the last one applies the deferred changes.
      void EndChildLoop(void);

      /// @brief Drops removed children, adds the pending ones and starts them (if the panel started).
      void ApplyChildChanges(void);

      /// @brief Direct child called @p name, or nullptr.
      Widget* FindChild(const std::string& name) const;

      std::vector<std::unique_ptr<Widget>> m_children;  ///< Children, in draw order.
      std::vector<std::unique_ptr<Widget>> m_pendingChildren;  ///< Added during a walk, not in m_children yet.
      int                                  m_walking = 0;      ///< Nested walks over m_children running.
      bool                                 m_hasRemoved = false;  ///< m_children holds removed children to drop.
      float                                m_padding = 0.0f;  ///< SetPadding().
      bool                                 m_clip    = true;  ///< SetClip().
  };
}
