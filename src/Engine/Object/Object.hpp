// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Component/ComponentStorage.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Image/SpriteTransform.hpp"
#include "Engine/Render/RenderSpace.hpp"
#include "Engine/Render/Shaders/Shader.hpp"
#include "Engine/Services/TimeMode.hpp"
#include "Engine/Utils/Vector2.hpp"
#include "Engine/Component/Component.hpp"
#include "Engine/Object/ObjectID.hpp"
// | -------------------------------
#include "nlohmann/json_fwd.hpp"
// | -------------------------------
#include <cstdint>
#include <memory>
#include <string>
#include <type_traits>
#include <typeindex>
#include <unordered_map>
// | -------------------------------

namespace ENG
{
  // Only used by reference/value in Save()/Load() declarations: the full type
  // (and nlohmann/json.hpp) lives in WorldSaver.hpp, included by Object.cpp.
  struct ObjectState;
  class EventQueue;
  class ObjectPool;
  class Panel;

  /**
   * @brief Base class of every object in the game world.
   *
   * An Object has a name, a tag, a layer, a render space, a transform and a
   * set of components (bounding box, sprite, animator, material, etc.). It
   * can be updated every frame, drawn through the Batch, and saved to /
   * loaded from an ObjectState.
   *
   * Derived classes (for example Text, GLine or GRectangle) customize the
   * behavior by overriding Draw(), Update(), Save() and Load().
   *
   * Usage:
   * @code
   * ENG::Object player("player");
   * player.SetPosition(100.0f, 200.0f);
   * player.AddComponent<ENG::IBoundingBox>(ENG::Vector2{32.0f, 32.0f});
   * @endcode
   */
  class Object
  {
    public:
      /**
       * @brief Creates an object.
       *
       * @param[in] name Name of the object.
       */
      explicit Object(const std::string& name);

      /// @brief Virtual destructor, so derived objects are destroyed correctly.
      virtual ~Object() = default;

      /**
       * @brief Called once, when the object enters its pool, before its first
       *        Update / UpdateFixed / Draw.
       *
       * The pool calls it in ObjectPool::PushObjects(), after whoever created
       * the object finished setting it up (it is not called inside Add()).
       * Objects added in the same frame are already in the pool, so it can
       * Get() them. It may add or remove objects. A Panel calls it on its
       * children. Does nothing by default.
       */
      virtual void OnStart(void);

      /**
       * @brief Called once, right before the object is destroyed by its pool.
       *
       * Called by ObjectPool::PushObjects() after a Remove(), and by
       * ObjectPool::Clear() (usually in Scene::Destroy()), only if OnStart()
       * was called before. Not called when the pool itself is destroyed
       * without Clear() (closing the game). It may still Get() other objects
       * and add or remove objects. A Panel calls it on its children. Does
       * nothing by default.
       */
      virtual void OnDestroy(void);

      /**
       * @brief Updates the object once per fixed step (ClockManager::FIXED_DT).
       *
       * Called by ENG::UpdateObjectsFixed() (PoolSystems.hpp) on every live
       * object, always with game time (no fixed steps run while paused, so
       * TimeMode does not apply here). The place for logic that must follow
       * the physics rate (AI, shooting, moving with SetPosition): it runs
       * before the scene's physics in UpdateFixed. Does nothing by default.
       *
       * @param[in] dt Duration of the fixed step, in seconds.
       */
      virtual void UpdateFixed(float dt) { (void)dt; }

      /**
       * @brief Submits the object to the Batch for rendering.
       *
       * Derived classes override it to draw themselves.
       *
       * @param[in,out] b Batch that collects the draw data of this frame.
       */
      virtual void Draw(Batch& b) const;

      /**
       * @brief Updates the object once per frame.
       *
       * Derived classes override it to add their own logic.
       *
       * @param[in] dt Time elapsed since the previous frame, in seconds.
       */
      virtual void Update(float dt);

      /**
       * @brief Receives the mouse position, for objects that react to the pointer.
       *
       * Called by ENG::DispatchPointer() (PoolSystems.hpp) once per frame on every visible
       * object of the pool, from the top layer down (the reverse of the draw
       * order), before the scene reads the mouse for the world. Does nothing by
       * default; UI objects (Button, TextBox) override it.
       *
       * To take a click, check it is yours first and then consume it, so the
       * objects below and the world do not get it:
       * @code
       * if (!covered && CollisionPointRect(mouse, rect) &&
       *     PollEvent::Get().ConsumeMouseButtonPress(SDL_BUTTON_LEFT))
       *   Action();
       * @endcode
       *
       * @param[in] mouse   Mouse position in this object's RenderSpace: canvas
       *                    units for Screen objects, world units (through the
       *                    active camera) for World objects.
       * @param[in] covered true if an object above already covers the pointer
       *                    (see CoversPointer()): this one must not show hover.
       *
       * Adding or removing objects from here is safe: the pool defers it
       * (ObjectPool::PushObjects()).
       */
      virtual void OnPointer(const Vector2& mouse, bool covered) { (void)mouse; (void)covered; }

      /**
       * @brief Whether the object hides the pointer from the objects below it.
       *
       * Asked by ENG::DispatchPointer() right after OnPointer(): from the first
       * object that returns true, the objects below get `covered = true`, so
       * only the top one under the mouse shows hover. False by default (the
       * pointer goes through); a Widget covers its rectangle.
       *
       * @param[in] mouse Mouse position in this object's RenderSpace.
       * @return true if the object is under the pointer and covers what is below.
       */
      virtual bool CoversPointer(const Vector2& mouse) const { (void)mouse; return false; }

      /**
       * @brief Adds a component to the object.
       *
       * The component is constructed in place inside the object's component
       * storage.
       *
       * @tparam T    Type of the component to add.
       * @tparam Args Types of the arguments forwarded to the constructor of T.
       * @param[in] args Arguments forwarded to the constructor of T.
       * @return Reference to the new component.
       */
      template<typename T, typename... Args>
      T& AddComponent(Args&&... args)
      {
        T& component = m_components.Emplace<T>(std::forward<Args>(args)...);
        if constexpr (std::is_same_v<T, IBoundingBox>)
        {
          // Center the box on the sprite (if there is one already), so a box
          // smaller than the frame sits in the middle instead of the corner.
          if (auto* sprite = GetComponent<ISprite>())
          {
            // Scaled like Object::Draw draws it.
            const Vector2 frame{(float)sprite->GetWidth() * sprite->GetScale(),
                                (float)sprite->GetHeight() * sprite->GetScale()};
            const Vector2 boxSize = component.GetSize();
            component.SetOffset({(frame.x - boxSize.x) * 0.5f,
                                 (frame.y - boxSize.y) * 0.5f});
          }
          component.Update(GetTransform().m_position);
        }
        return component;
      }

      /**
       * @brief Returns a component of the object.
       *
       * @tparam T Type of the component to look for. It must derive from IComponents.
       * @return Pointer to the component, or nullptr if the object does not
       *         have a component of that type.
       */
      template<typename T>
      T* GetComponent() const
      {
        static_assert(std::is_base_of_v<IComponent, T>);
        return m_components.Get<T>();
      }

      /**
       * @brief Tells whether the object has a component.
       *
       * @tparam T Type of the component to look for. It must derive from IComponents.
       * @return true if the object has a component of that type, false otherwise.
       */
      template<typename T>
      bool HasComponent() const
      {
        static_assert(std::is_base_of_v<IComponent, T>);
        return m_components.Has<T>();
      }

      /**
       * @brief Sets the name of the object.
       *
       * @param[in] name New name.
       */
      void SetName(const std::string& name)
      {
        this->m_name = name;
      }

      /**
       * @brief Returns the name of the object.
       * @return The name of the object.
       */
      const std::string& GetName(void) const
      {
        return this->m_name;
      }

      /**
       * @brief Returns the transform of the object.
       * @return Reference to the transform (position, velocity, etc.).
       */
      const ITransform& GetTransform(void) const
      {
        return m_transform;
      }

      /**
       * @brief Tells whether the object is alive.
       * @return true until it is removed from its pool (ObjectPool::Remove());
       *         then false until the pool destroys it at the next PushObjects().
       *         The pool systems skip objects that are not alive.
       */
      bool IsAlive(void) const
      {
        return m_alive;
      }

      /**
       * @brief Tells whether OnStart() was already called.
       * @return true from OnStart() until OnDestroy().
       */
      bool HasStarted(void) const
      {
        return m_started;
      }

      /**
       * @brief Returns the ID the pool gave the object.
       * @return Its ObjectID, or NULL_ID if it was never added to a pool
       *         (e.g. a Panel child).
       */
      ObjectID GetID(void) const
      {
        return m_id;
      }

      /**
       * @brief Returns the pool that owns the object.
       *
       * Lets an object add or remove objects from its own code, e.g. a bullet
       * that removes itself: `GetPool()->Remove(GetID());`.
       *
       * @return The pool, or nullptr if it was never added to one.
       */
      ObjectPool* GetPool(void) const
      {
        return m_pool;
      }

      /**
       * @brief Returns the event queue of the scene that owns the object.
       *
       * Lets an object publish what happened to it (ENG::EventQueue), e.g.
       * `if (auto* events = GetEvents()) events->Publish(CoinPicked{GetID(), 1});`.
       * Children of a Panel are not in a pool: they reach it through their panel.
       *
       * @return The queue of its pool (ObjectPool::GetEventQueue()), or
       *         nullptr if it is in no pool or the pool has no queue.
       */
      EventQueue* GetEvents(void) const;

      /**
       * @brief Returns the components of the object.
       * @return Constant reference to the component storage.
       */
      const ComponentStorage& GetListComponents(void) const
      {
        return m_components;
      }

      /**
       * @brief Tells whether a component type is one the engine saves by itself
       *        in Save() / Load() (ISprite, IAnimator, IColor, IBoundingBox,
       *        ICircleBox, IText, IMaterial).
       *
       * ITransform is not in the component storage (every object has one).
       *
       * @param[in] type Component type.
       * @return true for a native component type.
       */
      static bool IsNativeComponent(std::type_index type);

      /**
       * @brief Sets the position of the object.
       *
       * @param[in] x New X coordinate.
       * @param[in] y New Y coordinate.
       */
      void SetPosition(float x, float y);

      /**
       * @brief Sets the position of the object.
       *
       * @param[in] newPos New position.
       */
      void SetPosition(const Vector2& newPos);

      /**
       * @brief Returns the position of the object.
       * @return The current position.
       */
      const Vector2& GetPosition(void) const;

      /**
       * @brief Stores the current position and angle as the previous render ones.
       *
       * Call it at the start of every fixed step (Scene::UpdateFixed) for the
       * objects of the pool, and right after placing an object at once (spawn,
       * map change), so it is not drawn sliding (or turning) from where it was.
       */
      void UpdateRenderPosition(void);

      /**
       * @brief Returns the position to draw the object at.
       *
       * Interpolated between the position stored by UpdateRenderPosition() and
       * the current one, with ClockManager::GetFixedAlpha(). Only for objects
       * moved in UpdateFixed; logic and collisions use GetPosition().
       *
       * @return The interpolated position.
       */
      Vector2 GetRenderPosition(void) const;

      /**
       * @brief Sets the rotation of the drawn sprite (ITransform::m_angle).
       *
       * Visual only: the bounding box and the physics do not rotate. The sprite
       * turns around ISprite::GetPivot(). Interpolated like the position (see
       * GetRenderAngle()); after a sudden change call UpdateRenderPosition().
       *
       * @param[in] degrees Rotation in degrees, clockwise.
       */
      void SetAngle(float degrees) { m_transform.m_angle = degrees; }

      /// @brief Rotation of the drawn sprite, in degrees (see SetAngle()).
      float GetAngle(void) const { return m_transform.m_angle; }

      /**
       * @brief Returns the angle to draw the object with.
       *
       * Interpolated between the angle stored by UpdateRenderPosition() and the
       * current one with ClockManager::GetFixedAlpha(), the short way round.
       *
       * @return The interpolated angle, in degrees.
       */
      float GetRenderAngle(void) const;

      /**
       * @brief Sets the scale of the drawn sprite (ITransform::m_scale).
       *
       * Applied on top of ISprite's scale, around ISprite::GetPivot(). Visual
       * only: GetSizeSprite(), the bounding box and the physics keep the
       * unscaled frame. A negative axis mirrors the sprite on that axis.
       *
       * @param[in] scale Scale X/Y.
       */
      void SetScale(const Vector2& scale) { m_transform.m_scale = scale; }

      /// @brief Scale of the drawn sprite (see SetScale()).
      const Vector2& GetScale(void) const { return m_transform.m_scale; }

      /**
       * @brief Mirrors the sprite horizontally (ISprite::SetFlipX()).
       *
       * Does nothing if the object has no ISprite.
       *
       * @param[in] flip true to draw it mirrored.
       */
      void SetFlipX(bool flip);

      /// @brief Mirrors the sprite vertically (ISprite::SetFlipY()). Does nothing without ISprite.
      void SetFlipY(bool flip);

      /**
       * @brief Corners of the sprite as Draw() draws it this frame.
       *
       * Rotated, scaled and at the render (interpolated) position, in the
       * object's RenderSpace. Used by the debug view to outline the sprite.
       *
       * @param[out] corners Corners in SpriteCorners order.
       * @return false if the object has no ISprite (corners untouched).
       */
      bool GetSpriteCorners(SpriteCorners& corners) const;

      /**
       * @brief Sets the direction of the object.
       *
       * Keeps the previous direction in ITransform::m_prevDirection, like
       * SetPosition() does with the position.
       *
       * @param[in] direction New direction.
       */
      void SetDirection(const Vector2& direction)
      {
        m_transform.m_prevDirection = m_transform.m_direction;
        m_transform.m_direction = direction;
      }

      void SetTag(const std::string& tag)
      {
        this->m_tag = tag;
      }

      const std::string& GetTag(void) const
      {
        return this->m_tag;
      }

      /**
       * @brief Returns the size of the object's sprite frame.
       *
       * Width/height of the texture or atlas region times ISprite's scale: the
       * unrotated frame the position is the top-left corner of. It does not
       * include ITransform::m_scale (see SetScale()).
       *
       * @return The size of the sprite: { width, height }.
       */
      Vector2 GetSizeSprite(void) const;

      /**
       * @brief Y used to order the object on a LayerSort::Y layer (its "feet").
       *
       * GetRenderPosition().y + the sort pivot: the one given with SetSortPivot() or, by
       * default, the bottom of the IBoundingBox (offset + height), else the bottom of
       * the sprite frame (GetSizeSprite().y), else 0.
       */
      float GetSortY(void) const;

      /**
       * @brief Distance from the position (top-left) down to the line used to order the
       *        object on a LayerSort::Y layer, e.g. the feet of a tall sprite.
       *
       * @param[in] pivotY World units below the position.
       */
      void SetSortPivot(float pivotY) { m_sortPivot = pivotY; m_hasSortPivot = true; }

      /// @brief Back to the default sort pivot (see GetSortY()).
      void ResetSortPivot(void) { m_hasSortPivot = false; }

      /**
       * @brief Sets the layer of the object.
       *
       * @param[in] layer New layer.
       */
      void SetLayer(uint8_t layer) { m_layer = layer;}

      // bool ChangeOnLayer(void) const { return m_layer != m_lastLayer;}

      /**
       * @brief Returns the layer of the object.
       * @return The layer the object belongs to.
       */
      uint8_t GetLayer() const { return m_layer; }

      /**
       * @brief Sets whether the object moves with the camera or stays fixed on screen.
       *
       * World (default): world coordinates, affected by the scene Camera2D.
       * Screen: UI canvas units (Render::GetCanvasSize()), the camera is ignored (HUD, menus, dialog boxes).
       *
       * It can be changed at any time: ObjectPool::Sort() notices it and
       * rebuilds the render queue.
       *
       * @param[in] space New render space.
       */
      void SetRenderSpace(RenderSpace space) { m_renderSpace = space; }

      /**
       * @brief Returns the render space of the object.
       * @return World or Screen.
       */
      RenderSpace GetRenderSpace() const { return m_renderSpace; }

      /**
       * @brief Shows or hides the object.
       *
       * A hidden object is not drawn (ENG::RenderObjects skips it) but it is
       * still updated and stays in the pool, so it can be shown again at once.
       *
       * @param[in] visible true to draw it (default), false to hide it.
       */
      void SetVisible(bool visible) { m_visible = visible; }

      /**
       * @brief Whether the object is drawn.
       * @return true if it is visible.
       */
      bool IsVisible() const { return m_visible; }

      /**
       * @brief Chooses the clock the object's Update() gets from ENG::UpdateObjects.
       *
       * Scaled (default for objects): game time, 0 while paused. Unscaled
       * (default for Widgets): real time, so a pause menu keeps animating.
       * Not saved.
       *
       * @param[in] mode Clock to follow.
       */
      void SetTimeMode(TimeMode mode) { m_timeMode = mode; }

      /**
       * @brief Returns the clock the object follows (see SetTimeMode()).
       * @return TimeMode::Scaled or TimeMode::Unscaled.
       */
      TimeMode GetTimeMode() const { return m_timeMode; }

      /**
       * @brief Returns the shader of the object.
       *
       * The shader comes from the object's IMaterial component.
       *
       * @return Pointer to the shader, or nullptr if the object has no
       *         IMaterial component.
       */
      Shader* GetShader() const
      {
        if(HasComponent<IMaterial>())
          return GetComponent<IMaterial>()->GetShader();
        else
          return nullptr;
      }

      // Serialization

      /**
       * @brief Saves the state of the object.
       *
       * Derived classes override it to save their own data.
       *
       * @return An ObjectState describing this object, suitable for
       *         restoring it later with Load().
       */
      virtual ObjectState Save();

      /**
       * @brief Restores the object from a previously saved state.
       *
       * Derived classes override it to load their own data.
       *
       * @param[in] state State produced by Save().
       */
      virtual void Load(const ObjectState& state);

      //
      void SetEffectMode(int effectMode)
      {
        this->m_effectMode = effectMode;
      }

    private:
      // The pool and the Panel (for its children) run the lifecycle and mark removals.
      friend class ObjectPool;
      friend class Panel;

      /// @brief Calls OnStart() and marks the object as started.
      void RunStart(void)
      {
        m_started = true;
        OnStart();
      }

      /// @brief Calls OnDestroy() if the object had started (only once).
      void RunDestroy(void)
      {
        if (!m_started)
          return;
        m_started = false;
        OnDestroy();
      }

      /// @brief Pool that owns the object (set by ObjectPool::Add()). nullptr if none.
      ObjectPool* m_pool = nullptr;
      /// @brief ID given by ObjectPool::Add(). NULL_ID if none.
      ObjectID m_id = NULL_ID;
      /// @brief Whether OnStart() was called and OnDestroy() was not yet.
      bool m_started = false;

      /**
       * @brief Where and how Draw() draws the sprite this frame.
       *
       * @param[in]  sprite The object's sprite.
       * @param[out] pos    Top-left corner of the scaled, unrotated quad.
       * @param[out] size   Size of the scaled quad.
       * @param[out] xf     Angle, pivot and mirroring.
       */
      void ComputeSpriteQuad(const ISprite& sprite, glm::vec2& pos, glm::vec2& size, SpriteTransform& xf) const;

#ifndef NDEBUG
      /// @brief Debug only: logs (once per type) the components of the object
      ///        that are neither native, registered nor ignored, so they are
      ///        not saved by Save(). See ComponentSerializers.
      void WarnUnsavedComponents() const;
#endif
    protected:
      /// @brief Layer the object belongs to.
      uint8_t m_layer = 0;
      /// @brief World (moves with the camera) or Screen (fixed on screen).
      RenderSpace m_renderSpace = RenderSpace::World;
      Vector2 m_renderPrevPosition = {0.0f, 0.0f};  ///< Position at the start of the last fixed step (see GetRenderPosition()).
      float   m_renderPrevAngle = 0.0f;             ///< Angle at the start of the last fixed step (see GetRenderAngle()).

      /// @brief Whether the object is drawn (it is updated anyway).
      bool m_visible = true;

      /// @brief Clock of its Update() (see SetTimeMode()).
      TimeMode m_timeMode = TimeMode::Scaled;

      /// @brief false once removed from its pool (see IsAlive()).
      bool m_alive = true;

      /// @brief Name of the object.
      std::string m_name = "";
      std::string m_tag = "";

      /// @brief Effect mode
      int m_effectMode = 0;
      float m_sortPivot    = 0.0f;    ///< SetSortPivot(); used when m_hasSortPivot.
      bool  m_hasSortPivot = false;   ///< false: default pivot (see GetSortY()).

      /// @brief Transform of the object (position, velocity, etc.).
      ITransform m_transform;

      /// @brief Components attached to the object.
      ComponentStorage m_components;

    private:
      /// @brief Data of the last Load() whose key has no registered serializer: Save() writes
      ///        it back as it came, so it is not lost. nullptr (almost always) if there is none.
      std::shared_ptr<const std::unordered_map<std::string, nlohmann::json>> m_unknownComponents;
  };
}
