#version 460 core
// The same formula as ENG::Light::GetStrength(): change both.
struct Light
{
  vec4 place;
  vec4 color;
  vec4 cone;
};

layout(std430, binding = 0) readonly buffer Lights
{
  Light u_Lights[];
};

in vec2 v_Offset;
flat in int v_Light;

layout(location = 0) out vec4 LightColor;
layout(location = 1) out vec4 GlowColor;

void main()
{
  Light light   = u_Lights[v_Light];
  float inside  = 1.0 - dot(v_Offset, v_Offset);
  if (inside <= 0.0)
    discard;
  float strength = pow(inside, light.place.w);

  float opening = light.cone.z;
  if (opening >= 0.0)
  {
    vec2  to   = normalize(v_Offset + vec2(1e-6, 0.0));
    float away = acos(clamp(dot(to, light.cone.xy), -1.0, 1.0));
    strength *= 1.0 - smoothstep(opening - light.cone.w, opening, away);
  }
  vec3 color = light.color.rgb * strength;
  LightColor = vec4(color, 0.0);
  GlowColor  = vec4(color * light.color.a, 0.0);
}
