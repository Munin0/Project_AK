// | ------------------------------------ |
#pragma once
// | ------------------------------------ |
#include "Engine/Render/Image/AtlasData.hpp"
#include "Engine/Render/Image/Image.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Light/Light.hpp"
#include "Engine/Render/Shaders/Shader.hpp"
#include "Engine/Text/Font/Font.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | ------------------------------------ |
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
// | ------------------------------------ |

namespace ENG
{
  /// Father class for all component
  class IComponent
  {
    public:
      virtual ~IComponent()=default;
  };

  /// ITransform, control movement, direction of the Object.
  /// ALL objects have it mandatory
  class ITransform: public IComponent
  {
    public:
      /// Default constructor.
      ITransform();
      /// Constructor with Position and Angle.
      ITransform(const Vector2& pos);
      /// Default destructor
      ~ITransform() override {}

    public:
      Vector2 m_position = {0.0f, 0.0f};          ///< The Actual position of the Object.
      Vector2 m_prevPosition = {0.0f, 0.0f};      ///< The prev position of the Object (1 Frame behind).
      Vector2 m_direction = {0.0f, 0.0f};         ///< Direction from the object, (X , Y).
      Vector2 m_prevDirection = {0.0f, 0.0f};     ///< Prev direction from the object, (X , Y).
      float   m_angle = 0.0f;                     ///< Rotation of the drawn sprite, in degrees (clockwise). Visual only: boxes do not rotate.
      Vector2 m_scale = {1.0f, 1.0f};             ///< Scale of the drawn sprite, X/Y (on top of ISprite's scale). Visual only. Negative = mirrored.
  };

  /// ISprite, control the graphics to draw on the engine, this are only reference to the sprites.
  class ISprite : public IComponent
  {
    public:
      /// Only for have one texture, its going yo be unique.
      ISprite(const std::string& key, float scale = 1.0f);
      /// Only for atlas and animation draw logic/
      ISprite(const std::string& atlasKey, const std::string& animName, int frameIndex, float scale = 1.0f);
      /// Only for the atlas.
      ISprite(const std::string& atlasKey, const std::string& tileID, float scale = 1.0f);
      /// Default destructor.
      ~ISprite() override {}

      /// Get the key from the loaded texture.
      const std::string& GetKeyName(void) const {return this->m_keyTexture;}
      /// Get a const texture from the texture.
      const std::shared_ptr<RImage>& GetImage(void) const {return  this->m_image;}
      /// Get the with from the texture.
      int GetWidth(void) const {return  this->m_width;}
      /// Get the height from the texture.
      int GetHeight(void) const {return  this->m_height;}
      /// Get the scale, if you dont put a scale is 1.0f.
      float GetScale(void) const {return  this->m_scale;}

      /// Verify if the texture loaded is a Atlas. (Boolean)
      bool IsAtlas(void) const {return this->m_isAtlas;}
      /// Get the AtlasLayer. (GPU information)
      int GetAtlasLayer(void) const {return this->m_atlasLayer;}
      /// Get the section of the Atlas to draw. (Example: Frame to animation or the Tile)
      const UVRect& GetUV(void) const {return this->m_uv;}
      /// Animation key, if it was built from an atlas animation (empty otherwise).
      const std::string& GetAnimationKey(void) const {return this->m_animationKey;}
      /// Tile id, if it was built from an atlas tile (empty otherwise).
      const std::string& GetTileID(void) const {return this->m_tileID;}

      /// Set the actual frame form the animation to draw and Update the UVRect to draw.
      void SetFrame(const std::string& animKey, int frameIndex);

      /// Mirror the sprite horizontally when drawn (the frame and the boxes do not move).
      void SetFlipX(bool flip) { m_flipX = flip; }
      /// Mirror the sprite vertically when drawn (the frame and the boxes do not move).
      void SetFlipY(bool flip) { m_flipY = flip; }
      /// Whether the sprite is drawn mirrored horizontally.
      bool IsFlipX(void) const { return m_flipX; }
      /// Whether the sprite is drawn mirrored vertically.
      bool IsFlipY(void) const { return m_flipY; }

      /**
       * @brief Sets the point the sprite rotates and scales around (ITransform::m_angle / m_scale).
       *
       * Normalized over the frame: {0,0} top-left (default), {0.5,0.5} center,
       * {1,1} bottom-right. The object's position stays the top-left corner of
       * the unrotated frame, so changing the pivot does not move the sprite.
       *
       * @param[in] pivot Normalized pivot.
       */
      void SetPivot(const Vector2& pivot) { m_pivot = pivot; }
      /// Normalized pivot (see SetPivot()).
      const Vector2& GetPivot(void) const { return m_pivot; }
    private:
      std::string             m_keyTexture; ///< String Key to take the original texture from the Service::Assets().
      std::shared_ptr<RImage> m_image;      ///< Shared_ptr.

      int   m_width   = 0;    ///< Width of the original texture.
      int   m_height  = 0;   ///< Height of the original texture.
      float m_scale   = 1.0f;    ///< Scale of the sprite to draw.

      bool    m_isAtlas = false;      ///< The texture is Atlas or not.
      int     m_atlasLayer = -1;      ///< Layer of the Atlas. (GPU information)
      UVRect  m_uv{};                 ///< Secction of the Atlas to draw.
      std::string m_animationKey;     ///< Key of the animation to draw.
      std::string m_tileID;           ///< Tile of the atlas to draw.

      bool    m_flipX = false;         ///< Drawn mirrored horizontally.
      bool    m_flipY = false;         ///< Drawn mirrored vertically.
      Vector2 m_pivot = {0.0f, 0.0f};  ///< Rotation/scale center, normalized over the frame.
  };
    
  /// IAnimator, takes the logic of how the animation works.
  /// Why IAnimator need ISprite to work:
  /// Because IAnimator is only the logic and the ISprite is the logic to Draw and give to the batching what to draw.
  class IAnimator : public IComponent
  {
    public:
      /// Constructor "Default", this create automatic the rectangles to draw.
      IAnimator(const std::string& atlas, const std::string& key, float speed, int step = 1);
      /// Constructor needs the rectables to manage the animation.
      IAnimator(const std::string& atlas, const std::string& key, std::vector<ENG::Rectangle> rects, float speed, int step = 1);
      /// Default destructor.
      ~IAnimator() override {}

      /// Play the animation from the begin.
      void Play(void);
      /// Stop the animation completely.
      void Stop(void);
      /// Pause the animator, stop the animation right were is right now.
      void Pause(void);
      /// Continues the animation from were was pause.
      void Resume(void);

      /// Advance the animation, validating if the animation can advance.
      void Advance(float dt);
      /// GetThe current frame where is playin the animation.
      int GetCurrentFrame(void) const {return this->m_currentFrame;}
      /// Whether the animation is advancing (Play / Resume, not Pause / Stop).
      bool IsPlaying(void) const {return this->m_playing;}
      /// Time spent in the current frame, in seconds.
      float GetElapsed(void) const {return this->m_elapsed;}
      /// Puts the playback back where it was (Object::Load()). A frame or a time outside
      /// the animation (a broken save) goes back to 0.
      void RestorePlayback(int frame, float elapsed, bool playing);

      /// Changes the animation to play and updates the frame count from the atlas.
      /// If it is a different animation, it restarts from frame 0. Returns false (and the
      /// animator stops advancing) if the atlas or the animation does not exist.
      bool SetAnimation(const std::string& keyAnim);
      /// Whether the animator has a valid animation to play (frame count > 0).
      bool IsValid(void) const { return this->m_frames > 0; }
      /// Get the name from the animation
      const std::string& GetKeyAnimation(void)const {return this->m_keyAnimation;}
      /// Get the atlas key
      const std::string& GetKeyAtlas(void)const {return this->m_keyAtlas;}
      /// Get the amount of frames to pass.
      int GetFrames(void) const  { return this->m_frames;  }
      /// Get how many frames need to pass (If step is 1.0f, pass frame per frame).
      int GetStep(void) const    { return this->m_step;    }
      /// Get the speed of the animation.
      float GetSpeed(void) const { return this->m_speed;   }

    private:
      std::string m_keyAnimation;                 ///< Key to get the animation, from the Service::Assets().
      std::string m_keyAtlas;                     ///< Key to get the texture, from the Service::Assets().
      std::vector<ENG::Rectangle> m_rectangles;   ///< Rectangles of the animation.
      int         m_frames        = 0;            ///< Amount of animation to draw.
      int         m_step          = 1;            ///< How many frames advance.
      float       m_speed         = 0.0f;         ///< Speed of the animation.
      float       m_elapsed       = 0.0f;         ///< How much time passed between last frame to the actual to meet the animation schedule.
      bool        m_playing       = false;        ///< If the animation is playing.
      int         m_currentFrame  = 0;         ///< Current frame of the animation.
  };

  /// IBoundingBox, Vector2 position and Vector2 size.
  /// Used for the physics system
  class IBoundingBox: public IComponent
  {
    public:
      /// Unique constructor, size and if isTrigger (Default is solid).
      /// explicit because, you always need to pass a IBoundingBox.
      /// Example: void sum(const IBoundingBox& bb), when sum({{3,4},false});, this not work.
      /// need to explicit make the object: sum( IBoundingBox{{3,4},false} );
      explicit IBoundingBox(const Vector2& dim, bool isTrigger = false);
      ~IBoundingBox() override {}

      /// Position is the same anchor Object/Batch::DrawQuad use to draw a sprite (its
      /// bottom-left corner), not the box's center -- this keeps the box aligned with what's
      /// actually drawn on screen. The offset is added on top so a box smaller than the
      /// sprite can stay centered on it.
      void Update(const Vector2& position)   { this->m_position = position + this->m_offset; };
      void Update(float x, float y)           { this->m_position = Vector2{x,y} + this->m_offset; };
      /// Change the size from the IBoundingBox.
      void ChangeSize(const Vector2& size)     { this->m_size = size;     }
      /// Get the actual size from the IBoundingBox.
      const Vector2& GetSize(void) const      { return this->m_size;    }
      /// Get if the IBoundingBox is trigger.
      bool GetTrigger(void) const             { return this->m_isTrigger;}
      /// Get the position from the IBoundingBox.
      const Vector2& GetPosition(void) const  { return this->m_position;}
      /// Get the center from the IBoundingBox.
      Vector2 GetCenter(void) const           { return this->m_position + this->m_size / 2.0f;}
      /// Get box rectangle
      Rectangle GetRectangleBB(void) const
      {
        return {this->m_position.x, this->m_position.y, this->m_size.x, this->m_size.y};
      }
      /// Offset added on top of the object position when Update is called. Used
      /// to keep a smaller box centered on the sprite it belongs to.
      void SetOffset(const Vector2& offset)  { this->m_offset = offset; }
      const Vector2& GetOffset(void) const    { return this->m_offset;   }

      /// Validate if the IBoundingBox was created for be a TriggerBox.
      bool IsTrigger(void) const {return this->m_isTrigger;}
      /// You can change a IBoundingBox from Solid to Trigger.
      void SetTrigger(bool isTrigger) {this->m_isTrigger = isTrigger;}

      /// @brief What this box is: one or more bits (e.g. 1 << 0 player, 1 << 1 enemy).
      void SetCategory(uint32_t category)     { this->m_category = category; }
      /// @brief Which categories it collides with / detects (default: all).
      void SetMask(uint32_t mask)             { this->m_mask = mask; }
      uint32_t GetCategory(void) const        { return this->m_category; }
      uint32_t GetMask(void) const            { return this->m_mask; }
      /// @brief true when each box's category is in the other's mask (both must agree).
      bool CanCollideWith(const IBoundingBox& other) const
      {
        return (this->m_category & other.m_mask) != 0 && (other.m_category & this->m_mask) != 0;
      }
    private:
      Vector2  m_position;
      Vector2  m_size;
      Vector2  m_offset{0.0f, 0.0f};
      bool     m_isTrigger;
      uint32_t m_category = 1u;            ///< See SetCategory().
      uint32_t m_mask     = 0xFFFFFFFFu;   ///< See SetMask().
  };

  class ICircleBox : public IComponent
  {
    public:
      /// Unique constructor, Raidus and if isTrigger (Default is solid).
      /// explicit because, you always need to pass a ICircleBox.
      explicit ICircleBox(float radius, bool isTrigger = false);
      ~ICircleBox() override {}
      /// Position is the same anchor Object/Batch::DrawQuad use to draw a sprite (its
      /// bottom-left corner), not the box's center -- this keeps the box aligned with what's
      /// actually drawn on screen.
      void Update(const Vector2& position) {this->m_position = position;}
      void Update(float x, float y) {this->m_position = {x,y};}

      /// Get actual position
      Vector2 GetPosition(void) const {return this->m_position;}
      /// Change the Radius of the ICircleBox.
      void ChangeRadius(float radius) {this->m_radius = radius;}
      /// Get the actual radius.
      float GetRadius(void) const {return this->m_radius;}
      /// Validate if the ICircleBox was created for be a TriggerBox.
      bool IsTrigger(void) const {return this->m_isTrigger;}
      /// Can change the resolution for the ICircleBox.
      void SetTrigger(bool status) {this->m_isTrigger = status;}
    private:
      Vector2 m_position;
      float   m_radius;
      bool    m_isTrigger;
  };

  /// IColor, is a storage for the object to save a color, change it and serialization
  class IColor : public IComponent
  {
    public:
      /// Constructor, you can give a color. (Example: ENG::Color::White).
      IColor(const Color& c);
      /// Constructor, you can create a color from the RGBA. (A can be avoided, from default is 1.0f).
      IColor(float r, float g, float b, float a = 1.0f);
      /// Default destructor.
      ~IColor() override {}
        
      /// You can change the actual color with a ENG::Color.
      void ChangeColor(const Color& color);
      /// You can change the actual color with the RGBA.
      void ChangeColor(float r, float g, float b, float a = 1.0f);
      /// Get the color stored.
      const Color& GetColor(void) const { return this->m_color;}
    private:
      Color m_color; ///< ENG::Color.
  };

  /// IMaterial, this class storage one shader.
  /// Automatically draw the shader if have one.
  /**
   * @brief A light that goes with the object (see CollectLights() in PoolSystems.hpp).
   *
   * m_light.m_position is from the position of the object, and m_light.m_angle is added
   * to its angle.
   */
  class ILight : public IComponent
  {
    public:
      explicit ILight(const Light& light = {}) : m_light(light) {}
      ~ILight() override {}

    public:
      Light m_light;
      bool  m_on = true;   ///< Whether it lights.
  };
  class IMaterial : public IComponent
  {
    public:
      /// Default constructor, takes a Shader from Service::Shader() with the key.
      IMaterial(const std::string& idKey);
      /// Gets the stored shader, if have one.
      Shader* GetShader(void)const;
      /// Key of the shader in Service::Shaders() (used to save / load it).
      const std::string& GetKey(void) const {return this->m_key;}
    private:
      std::string m_key;                    ///< Key of the shader.
      mutable Shader* m_shader = nullptr;   ///< Shader to storage
  };

  /// IText, text storage
  class IText : public IComponent
  {
    public:
      /// Constructor, need the text to storage.
      IText(const std::string& text);

      /// You can change the original text to a new one.
      void SetText(const std::string& text)
      {
        this->m_text = text;
      }

      /// Can change the size the font size.
      void SetFontSize(float size)
      {
        this->m_fontSize = size;
      }

      /// If you want to draw text, need a Font to draw it. MANDATORY.
      /// fontId is the key of a font loaded in Services::Fonts() (Font::GetName()).
      void SetFont(const std::string& fontId)
      {
        if(fontId != m_fontId)
        {
          this->m_fontId = fontId;
          this->m_font   = nullptr; // Invalidate the cache.
        }
      }

      /// Get the font key (empty if the text has no font).
      const std::string& GetFontId() const
      {
        return this->m_fontId;
      }

      /// Get the text stored
      std::string GetText() const
      {
        return this->m_text;
      }

      /// Get the font size.
      float GetFontSize() const
      {
        return this->m_fontSize;
      }

      /// Get the Font* of m_fontId (nullptr if it isn't loaded).
      /// Defined in Component.cpp: Services.hpp can't be included here (include cycle).
      Font* GetFont() const;
    private:
      std::string   m_text;               ///< Text to storage.
      std::string   m_fontId;             ///< Font key in Services::Fonts().
      mutable Font* m_font = nullptr;     ///< Cache of m_fontId; reset by SetFont().
      float         m_fontSize = 0.0f;    ///< Font size.
  };

  // Enum class for the IRigidBody type
  enum class BodyType : uint8_t 
  {
    Static,
    Kinematic,
    Dynamic
  };

  /// What a body touched in its last physics step (written by ENG::PhysicsWorld::Step; also from other bodies).
  struct MoveContacts
  {
    bool m_ground   = false;   ///< Solid right under the feet (also while standing still).
    bool m_ceiling  = false;   ///< Hit something above.
    bool m_wallL    = false;   ///< Hit a wall on the left.
    bool m_wallR    = false;   ///< Hit a wall on the right.
  };

  // IRigidBody, this class used for the physics system.
  class IRigidBody : public IComponent
  {
    public:
      IRigidBody()
        : IComponent{}
      {}

      void SetContacts(const MoveContacts& moveContacts)  {this->m_moveContacts = moveContacts;}
      void SetBodyType(const BodyType& bodyType)          {this->m_type = bodyType;}
      void SetVelocity(const Vector2& velocity)           {this->m_velocity = velocity;}
      void SetForce(const Vector2& force)                 {this->m_force = force;}
      void SetRebound(float rebound)                      {this->m_rebound = rebound;}
      void SetGravity(float gravity)                      {this->m_gravity = gravity;}
      void SetDrag(float drag)                            {this->m_drag = drag;}
      void SetMass(float mass)                            {this->m_mass = mass;}
      /// @brief Horizontal braking while on the ground (world units / s^2; 0 = slides forever).
      void SetFriction(float friction)                    {this->m_friction = friction;}


      MoveContacts GetMoveContacts(void) const    { return this->m_moveContacts;}
      BodyType GetBodyType(void) const            {return this->m_type;}
      Vector2 GetVelocity(void) const             {return this->m_velocity;}
      Vector2 GetForce(void) const                {return this->m_force;}
      float GetDrag(void) const                   {return this->m_drag;}
      float GetGravity(void) const                {return this->m_gravity;}
      float GetMass(void) const                   {return this->m_mass;}
      float GetRebound(void) const                {return this->m_rebound;}
      float GetFriction(void) const               {return this->m_friction;}

    private:
      BodyType m_type     = BodyType::Dynamic;
      MoveContacts m_moveContacts;   ///< Runtime only: not saved.
      Vector2 m_velocity  = {0.0f, 0.0f};
      Vector2 m_force     = {0.0f, 0.0f};
      float m_drag        = 0.0f;
      float m_gravity     = 0.0f;
      float m_mass        = 1.0f;
      float m_rebound     = 0.0f;
      float m_friction    = 0.0f;
  };
}
