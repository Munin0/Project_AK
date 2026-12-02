// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Component/ComponentStorage.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/RenderSpace.hpp"
#include "Engine/Render/Shaders/Shader.hpp"
#include "Engine/Utils/Vector2.hpp"
#include "Engine/Component/Component.hpp"
// | -------------------------------
#include <cstdint>
#include <string>
#include <type_traits>
// | -------------------------------

namespace ENG
{
  // Only used by reference/value in Save()/Load() declarations: the full type
  // (and nlohmann/json.hpp) lives in WorldSaver.hpp, included by Object.cpp.
  struct ObjectState;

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
       * @warning Do not add or remove objects of the pool from here.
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
            const Vector2 frame{(float)sprite->GetWidth(), (float)sprite->GetHeight()};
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
      const ITransform& GetTransform(void)
      {
        return m_transform;
      }

      /**
       * @brief Tells whether the object is alive.
       * @return The alive flag (true once the object is constructed); the
       *         engine does not change it afterwards.
       */
      bool IsAlive(void) const
      {
        return m_alive;
      }

      /**
       * @brief Returns the components of the object.
       * @return Constant reference to the component storage.
       */
      const ComponentStorage& GetListComponents(void)
      {
        return m_components;
      }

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
       * @brief Stores the current position as the previous render position.
       *
       * Call it at the start of every fixed step (Scene::UpdateFixed) for the
       * objects of the pool, and right after placing an object at once (spawn,
       * map change), so it is not drawn sliding from where it was.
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

      /**
       * @brief Sets the velocity of the object.
       *
       * @param[in] velocity New velocity (X, Y).
       */
      void SetVelocity(const Vector2& velocity) { m_transform.m_velocity = velocity; }

      void SetTag(const std::string& tag)
      {
        this->m_tag = tag;
      }

      const std::string GetTag(void) const
      {
        return this->m_tag;
      }

      /**
       * @brief Returns the size of the object's sprite.
       * @return The size of the sprite: { width, height }.
       */
      Vector2 GetSizeSprite(void) const;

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

      /// @brief Whether the object is drawn (it is updated anyway).
      bool m_visible = true;

      /// @brief Alive flag (see IsAlive()).
      bool m_alive = false;

      /// @brief Name of the object.
      std::string m_name = "";
      std::string m_tag = "";

      /// @brief Effect mode
      int m_effectMode = 0;

      /// @brief Transform of the object (position, velocity, etc.).
      ITransform m_transform;

      /// @brief Components attached to the object.
      ComponentStorage m_components;
  };
}
