#version 460 core
// A triangle that covers the whole screen, without vertex buffers.
out vec2 v_TexCoord;

void main()
{
  v_TexCoord  = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
  gl_Position = vec4(v_TexCoord * 2.0 - 1.0, 0.0, 1.0);
}
