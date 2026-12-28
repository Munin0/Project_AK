// | -------------------------------
#include "Object.hpp"
// | -------------------------------
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Image/AtlasData.hpp"
#include "Engine/Render/Image/SpriteTransform.hpp"
#include "Engine/Render/RenderSpace.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Services/ClockManager.hpp"
#include "Engine/Utils/Interpolation.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/TypeName.hpp"
#include "Engine/Utils/Vector2.hpp"
#include "Engine/Component/Component.hpp"
#include "Engine/Services/WorldSaver.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Component/ComponentSerializers.hpp"
#include "nlohmann/json_fwd.hpp"
// | -------------------------------
#include <cstdint>
#include <glm/common.hpp>
#include <glm/ext/vector_float4.hpp>
#include <glm/ext/vector_float2.hpp>
// | -------------------------------
#include <cmath>
#include <memory>
#include <string>
#include <sys/stat.h>
#include <typeindex>
#include <unordered_map>
#include <unordered_set>
#include <utility>
// | -------------------------------

namespace ENG
{
  Object::Object(const std::string& name)
  {
    m_name = name;
    LOG_INFO("Object: " + m_name);
  }

  void Object::OnStart(void)
  { }

  void Object::OnDestroy(void)
  { }

  EventQueue* Object::GetEvents(void) const
  {
    return m_pool ? m_pool->GetEventQueue() : nullptr;
  }

  void Object::Update(float dt)
  {
    if(auto* anim = this->GetComponent<IAnimator>())
    {
      anim->Advance(dt);
      // An invalid animator (missing atlas/animation) was already reported once; skip it
      // so SetFrame() does not log the same error every frame.
      if(auto* sprite = this->GetComponent<ISprite>(); sprite && anim->IsValid())
        sprite->SetFrame(anim->GetKeyAnimation(), anim->GetCurrentFrame());
    }
  }

  void Object::Draw(Batch& b) const
  {
    auto* sprite = this->GetComponent<ISprite>();
    if(!sprite)
      return;

    glm::vec2       pos, size;
    SpriteTransform xf;
    ComputeSpriteQuad(*sprite, pos, size, xf);

    glm::vec4 color = {1.0f,1.0f,1.0f,1.0f};
    if(HasComponent<IColor>())
    {
      auto c = GetComponent<IColor>();
      color = {c->GetColor().m_r,c->GetColor().m_g,c->GetColor().m_b,c->GetColor().m_a};
    }

    if(HasComponent<IMaterial>())
    {
      auto m = GetComponent<IMaterial>();
      b.SetMaterial(m->GetShader());
    }
    else
    {
      b.SetMaterial(nullptr);
    }

    const float effectMode = static_cast<float>(this->m_effectMode);
    if(sprite->IsAtlas())
    {
      const UVRect& uv = sprite->GetUV();
      b.DrawAtlasSprite(pos, size, sprite->GetAtlasLayer(), uv.m_uvMin, uv.m_uvMax, xf, color, effectMode);
    }
    else
    {
      b.DrawTexture(pos, size, sprite->GetImage(), xf, color, effectMode);
    }
  }

  void Object::ComputeSpriteQuad(const ISprite& sprite, glm::vec2& pos, glm::vec2& size, SpriteTransform& xf) const
  {
    // The frame (GetSizeSprite(), already with ISprite's scale) is what the
    // position and the boxes refer to; ITransform's scale grows it around the
    // pivot, so the pivot point stays where it is in the frame.
    const glm::vec2 frame = GetSizeSprite();
    const glm::vec2 scale = m_transform.m_scale;
    const glm::vec2 pivot = sprite.GetPivot();
    size = {frame.x * std::abs(scale.x), frame.y * std::abs(scale.y)};
    pos  = glm::vec2(GetRenderPosition()) + pivot * frame - pivot * size;

    xf.m_angle = GetRenderAngle();
    xf.m_pivot = pivot;
    xf.m_flipX = sprite.IsFlipX() != (scale.x < 0.0f);   // a negative scale mirrors too
    xf.m_flipY = sprite.IsFlipY() != (scale.y < 0.0f);
  }

  bool Object::GetSpriteCorners(SpriteCorners& corners) const
  {
    const auto* sprite = GetComponent<ISprite>();
    if(!sprite)
      return false;

    glm::vec2       pos, size;
    SpriteTransform xf;
    ComputeSpriteQuad(*sprite, pos, size, xf);
    corners = ComputeSpriteCorners(pos, size, xf);
    return true;
  }

  void Object::SetFlipX(bool flip)
  {
    if(auto* sprite = GetComponent<ISprite>())
      sprite->SetFlipX(flip);
  }

  void Object::SetFlipY(bool flip)
  {
    if(auto* sprite = GetComponent<ISprite>())
      sprite->SetFlipY(flip);
  }

  void Object::SetPosition(float x, float y)
  {
    m_transform.m_prevPosition = m_transform.m_position;
    m_transform.m_position.x = x;
    m_transform.m_position.y = y;
    if(auto box = this->GetComponent<ENG::IBoundingBox>())
      box->Update(m_transform.m_position);
  }

  void Object::SetPosition(const Vector2& newPos)
  {
    m_transform.m_prevPosition = m_transform.m_position;
    this->m_transform.m_position = newPos;
    if(auto box = this->GetComponent<ENG::IBoundingBox>())
      box->Update(m_transform.m_position);
  }

  const Vector2& Object::GetPosition(void) const
  {
    return this->m_transform.m_position;
  }

  void Object::UpdateRenderPosition(void)
  {
    this->m_renderPrevPosition = m_transform.m_position;
    this->m_renderPrevAngle    = m_transform.m_angle;
  }

  Vector2 Object::GetRenderPosition(void) const
  {
    const float alpha = Services::Clock().GetFixedAlpha();
    return Linear(m_renderPrevPosition, m_transform.m_position, alpha);
  }

  float Object::GetRenderAngle(void) const
  {
    const float current = m_transform.m_angle;
    if(current == m_renderPrevAngle)
      return current;
    // Shortest way: 350 -> 10 turns 20 degrees, not -340. Works for angles
    // that keep growing (spinning) too, as long as a step turns < 180.
    const float delta = std::remainder(current - m_renderPrevAngle, 360.0f);
    return current - delta * (1.0f - Services::Clock().GetFixedAlpha());
  }

  Vector2 Object::GetSizeSprite() const
  {
    if(auto s = GetComponent<ISprite>())
      return {(float)s->GetWidth() * s->GetScale(), (float)s->GetHeight() * s->GetScale()};
    return {0.0f,0.0f};
  }
  
  float Object::GetSortY() const
  {
    float pivot = 0.0f;
    if (m_hasSortPivot)
      pivot = m_sortPivot;
    else if (const auto* box = GetComponent<IBoundingBox>())
      pivot = box->GetOffset().y + box->GetSize().y;
    else
      pivot = GetSizeSprite().y;
    return GetRenderPosition().y + pivot;
  }

  /// Serialization
  ObjectState Object::Save() 
  {
    ObjectState state;
    state.m_name = this->m_name;
    state.m_layer = this->m_layer;
    state.m_renderSpace = static_cast<uint8_t>(this->m_renderSpace);
    state.m_visible = this->m_visible;

    // ITransform
    auto& t = this->GetTransform();
    state.m_tData = {
      .m_position      = t.m_position,
      .m_prevPosition = t.m_prevPosition,
      .m_direction  = t.m_direction,
      .m_prevDirection = t.m_prevDirection,
      .m_angle      = t.m_angle,
      .m_scale      = t.m_scale
    };

    // ISprite
    if (auto* sp = GetComponent<ISprite>())
    {
      state.m_spData = {
        .m_keyName = sp->GetKeyName(),
        .m_width   = sp->GetWidth(),
        .m_height  = sp->GetHeight(),
        .m_scale   = sp->GetScale(),
        .m_animKey = sp->GetAnimationKey(),
        .m_tileID  = sp->GetTileID(),
        .m_flipX   = sp->IsFlipX(),
        .m_flipY   = sp->IsFlipY(),
        .m_pivot   = sp->GetPivot()};
    }

    // IAnimator
    if (auto* an = GetComponent<IAnimator>())
    {
      state.m_anData = {
        .m_key = an->GetKeyAnimation(),
        .m_keyAtlas = an->GetKeyAtlas(),
        .m_frames = an->GetFrames(),
        .m_step = an->GetStep(),
        .m_speed = an->GetSpeed(),
        .m_playing = an->IsPlaying(),
        .m_currentFrame = an->GetCurrentFrame(),
        .m_elapsed = an->GetElapsed()};
    }

    // IColor
    if (auto* c = GetComponent<IColor>())
    {
      auto &col = c->GetColor();
      state.m_cData = {col.m_r, col.m_g, col.m_b, col.m_a};
    }

    // IBoundingBox
    if(auto* bb = GetComponent<IBoundingBox>())
    {
      state.m_bbData = {
        .m_width     = bb->GetSize().x,
        .m_height    = bb->GetSize().y,
        .m_isTrigger = bb->GetTrigger(),
        .m_offset    = bb->GetOffset(),
        .m_category  = bb->GetCategory(),
        .m_mask      = bb->GetMask()};
    }

    if(auto* rb = GetComponent<IRigidBody>())
    {
      state.m_rbData = {
        .m_type = rb->GetBodyType(),
        .m_velocity = rb->GetVelocity(),
        .m_force = rb->GetForce(),
        .m_drag = rb->GetDrag(),
        .m_gravity = rb->GetGravity(),
        .m_mass = rb->GetMass(),
        .m_rebound = rb->GetRebound(),
        .m_friction = rb->GetFriction()
      };
    }

    // IText (the font is stored by key; empty if the text has no font yet)
    if(auto* tx = GetComponent<IText>())
    {
      state.m_txData = {tx->GetText(), tx->GetFontSize(), tx->GetFontId()};
    }

    // ICircleBox
    if(auto* cc = GetComponent<ICircleBox>())
      state.m_ccData = ICircleBoxData{.m_radius = cc->GetRadius(), .m_isTrigger = cc->IsTrigger()};

    // ILight
    if(auto* li = GetComponent<ILight>())
    {
      const Light& l = li->m_light;
      state.m_liData = ILightData{.m_x = l.m_position.x, .m_y = l.m_position.y, .m_angle = l.m_angle, .m_radius = l.m_radius,
                                  .m_r = l.m_color.m_r, .m_g = l.m_color.m_g, .m_b = l.m_color.m_b, .m_intensity = l.m_intensity,
                                  .m_falloff = l.m_falloff, .m_cone = l.m_cone, .m_softness = l.m_softness, .m_glow = l.m_glow,
                                  .m_on = li->m_on};
    }

    // IMaterial (the shader is stored by key)
    if(auto* mt = GetComponent<IMaterial>())
      state.m_mtData = IMaterialData{.m_shaderKey = mt->GetKey()};

    // Data that Load() did not know goes back as it came; a registered component wins.
    if (m_unknownComponents)
      state.m_components = *m_unknownComponents;

    // Game components registered in ComponentSerializers
    for (const ComponentSerializer& serializer : ComponentSerializers::GetAll())
    {
      nlohmann::json j;
      if (serializer.m_save(*this, j))
        state.m_components[serializer.m_key] = std::move(j);
    }

#ifndef NDEBUG
    WarnUnsavedComponents();
#endif

    return state;
  }

  void Object::Load(const ObjectState& state)
  {
    this->m_name  = state.m_name;
    this->m_layer = state.m_layer;
    this->m_renderSpace = state.m_renderSpace == static_cast<uint8_t>(RenderSpace::Screen) ? RenderSpace::Screen : RenderSpace::World;
    this->m_visible = state.m_visible;

    auto& t = m_transform;
    t.m_position  = state.m_tData.m_position;
    t.m_direction = state.m_tData.m_direction;
    t.m_angle     = state.m_tData.m_angle;
    t.m_scale     = state.m_tData.m_scale;
    t.m_prevPosition  = state.m_tData.m_prevPosition;
    t.m_prevDirection = state.m_tData.m_prevDirection;

    this->m_renderPrevPosition = t.m_position;
    this->m_renderPrevAngle    = t.m_angle;

    if(state.m_spData)
    {
      const ISpriteData& sp = *state.m_spData;
      if(!sp.m_tileID.empty())
        AddComponent<ISprite>(sp.m_keyName, sp.m_tileID, sp.m_scale);
      else if(!sp.m_animKey.empty())
        AddComponent<ISprite>(sp.m_keyName, sp.m_animKey, 0, sp.m_scale);   // IAnimator sets the frame
      else
        AddComponent<ISprite>(sp.m_keyName, sp.m_scale);
      if(auto* sprite = GetComponent<ISprite>())
      {
        sprite->SetFlipX(sp.m_flipX);
        sprite->SetFlipY(sp.m_flipY);
        sprite->SetPivot(sp.m_pivot);
      }
    }

    if(state.m_anData)
    {
      auto& anim = AddComponent<IAnimator>(
          state.m_anData->m_keyAtlas,
          state.m_anData->m_key,
          state.m_anData->m_speed,
          state.m_anData->m_step
          );
      anim.RestorePlayback(state.m_anData->m_currentFrame, state.m_anData->m_elapsed, state.m_anData->m_playing);
      // The sprite was just built on frame 0: show the saved one from the first draw.
      if(auto* sprite = GetComponent<ISprite>(); sprite && anim.IsValid())
        sprite->SetFrame(anim.GetKeyAnimation(), anim.GetCurrentFrame());
    }

    if(state.m_cData)
    {
      AddComponent<IColor>(
          state.m_cData->m_r,
          state.m_cData->m_g,
          state.m_cData->m_b,
          state.m_cData->m_a
          );
    }

    if(state.m_bbData)
    {
      auto& bb = AddComponent<IBoundingBox>(
          Vector2{state.m_bbData->m_width, state.m_bbData->m_height},
          state.m_bbData->m_isTrigger);
      bb.SetOffset(state.m_bbData->m_offset);
      bb.SetCategory(state.m_bbData->m_category);
      bb.SetMask(state.m_bbData->m_mask);
      bb.Update(t.m_position);
    }

    if(state.m_rbData)
    {
      auto& rb = AddComponent<IRigidBody>();
      rb.SetBodyType(state.m_rbData->m_type);
      rb.SetVelocity(state.m_rbData->m_velocity);
      rb.SetForce(state.m_rbData->m_force);
      rb.SetDrag(state.m_rbData->m_drag);
      rb.SetGravity(state.m_rbData->m_gravity);
      rb.SetMass(state.m_rbData->m_mass);
      rb.SetRebound(state.m_rbData->m_rebound);
      rb.SetFriction(state.m_rbData->m_friction);
    }

    if(state.m_txData)
    {
      auto& tx = AddComponent<IText>("");
      tx.SetText(state.m_txData->m_text);
      tx.SetFontSize(state.m_txData->m_fontSize);
      tx.SetFont(state.m_txData->m_fontKey);
    }

    if(state.m_ccData)
    {
      auto& cc = AddComponent<ICircleBox>(state.m_ccData->m_radius, state.m_ccData->m_isTrigger);
      cc.Update(t.m_position);
    }

    if(state.m_liData)
    {
      const ILightData& l = *state.m_liData;
      auto& li = AddComponent<ILight>(Light{.m_position = {l.m_x, l.m_y}, .m_radius = l.m_radius, .m_color = {l.m_r, l.m_g, l.m_b},
                                            .m_intensity = l.m_intensity, .m_falloff = l.m_falloff, .m_angle = l.m_angle,
                                            .m_cone = l.m_cone, .m_softness = l.m_softness, .m_glow = l.m_glow});
      li.m_on = l.m_on;
    }

    if(state.m_mtData && !state.m_mtData->m_shaderKey.empty())
      AddComponent<IMaterial>(state.m_mtData->m_shaderKey);

    // Game components: each key is handed to its registered serializer. The data of the
    // others is kept for the next Save().
    std::unordered_map<std::string, nlohmann::json> unknown;
    for (const auto& [key, j] : state.m_components)
    {
      if (const ComponentSerializer* serializer = ComponentSerializers::Find(key))
        serializer->m_load(*this, j);
      else
      {
        LOG_ERROR("Object '" + m_name + "': no serializer registered for '" + key + "' (its data is kept as it is)");
        unknown.emplace(key, j);
      }
    }
    m_unknownComponents.reset();   // what a previous Load() left
    if (!unknown.empty())
      m_unknownComponents = std::make_shared<const std::unordered_map<std::string, nlohmann::json>>(std::move(unknown));
  }

  bool Object::IsNativeComponent(std::type_index type)
  {
    // Components the engine saves by itself in Save() / Load().
    static const std::type_index natives[] = {
      typeid(ISprite), typeid(IAnimator), typeid(IColor), typeid(IBoundingBox),
      typeid(ICircleBox), typeid(IText), typeid(IMaterial), typeid(IRigidBody),
      typeid(ILight)};
    for (const std::type_index& native : natives)
      if (type == native)
        return true;
    return false;
  }

#ifndef NDEBUG
  void Object::WarnUnsavedComponents() const
  {
    // Warn once per type, not once per object.
    static std::unordered_set<std::type_index> warned;

    m_components.ForEachType([&](std::type_index type)
    {
      if (IsNativeComponent(type))
        return;
      if (ComponentSerializers::IsRegistered(type) || ComponentSerializers::IsIgnored(type))
        return;
      if (warned.insert(type).second)
        LOG_ERROR("Object '" + m_name + "': component '" + TypeName(type) +
                  "' is not saved (use ComponentSerializers::Register<T>() or Ignore<T>())");
    });
  }
#endif
}
