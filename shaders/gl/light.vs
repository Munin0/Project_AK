#version 460 core
// One quad around each light, without vertex buffers (ENG::LightRenderer).
struct Light
{
  vec4 place;   // x, y, radius, falloff
  vec4 color;   // color with its intensity, glow
  vec4 cone;    // direction (x, y), half of the opening (-1 = all around), faded part
};

layout(std430, binding = 0) readonly buffer Lights
{
  Light u_Lights[];
};

layout(location = 0) uniform mat4 u_ViewProjection;

out vec2 v_Offset;   // from the light, in radii
flat out int v_Light;

void main()
{
  v_Offset = vec2(gl_VertexID & 1, gl_VertexID >> 1) * 2.0 - 1.0;
  v_Light  = gl_InstanceID;
  vec4 place  = u_Lights[gl_InstanceID].place;
  gl_Position = u_ViewProjection * vec4(place.xy + v_Offset * place.z, 0.0, 1.0);
}
