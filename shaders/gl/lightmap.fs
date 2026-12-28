#version 460 core
layout(binding = 0) uniform sampler2D u_Map;
layout(location = 0) uniform float u_Scale;

in vec2 v_TexCoord;
out vec4 FragColor;

void main()
{
  vec3 light = texture(u_Map, v_TexCoord).rgb * u_Scale;
  // A little noise, less than a step of the 256 that a screen has: without it a soft
  // light in the dark is seen as rings.
  float noise = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) - 0.5;
  FragColor   = vec4(max(light + noise / 255.0 * step(0.001, light), 0.0), 1.0);
}
