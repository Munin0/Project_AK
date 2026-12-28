// | -------------------------------
#include "LightRenderer.hpp"
// | -------------------------------
#include "Engine/Render/Camera/Camera2D.hpp"
#include "Engine/Render/Light/Lighting.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Render/Shaders/Shader.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Services/ShaderManager.hpp"
#include "Engine/Utils/Log.hpp"
// | -------------------------------
#include <glad/glad.h>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/trigonometric.hpp>
// | -------------------------------
#include <algorithm>
#include <cmath>
// | -------------------------------

namespace
{
  constexpr float RESOLUTION = 0.5f;   // of the light map, against the screen: light has no sharp edges

  // Locations and bindings of light.vs, light.fs and lightmap.fs
  constexpr GLint  VIEW_PROJECTION = 0;
  constexpr GLint  SCALE           = 0;
  constexpr GLuint LIGHTS          = 0;

  unsigned int MakeTexture(int width, int height)
  {
    unsigned int texture = 0;
    glCreateTextures(GL_TEXTURE_2D, 1, &texture);
    glTextureStorage2D(texture, 1, GL_RGBA16F, width, height);   // several lights add up to more than 1
    glTextureParameteri(texture, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(texture, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(texture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(texture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return texture;
  }
}

namespace ENG
{
  bool LightRenderer::Prepare(void)
  {
    if (m_failed)
      return false;
    if (m_vao != 0)
      return true;
    auto& shaders = Services::Shaders();
    if (!shaders.Load("gl/light.fs", "gl/light.vs", LIGHT_KEY) || !shaders.Load("gl/lightmap.fs", "gl/lightmap.vs", MAP_KEY))
    {
      m_failed = true;   // already logged, once: the game goes on without lights
      return false;
    }
    glCreateVertexArrays(1, &m_vao);
    glCreateBuffers(1, &m_buffer);
    return true;
  }

  bool LightRenderer::UpdateTarget(int width, int height)
  {
    if (m_framebuffer != 0 && width == m_width && height == m_height)
      return true;
    DestroyTarget();
    m_light = MakeTexture(width, height);
    m_glow  = MakeTexture(width, height);
    glCreateFramebuffers(1, &m_framebuffer);
    glNamedFramebufferTexture(m_framebuffer, GL_COLOR_ATTACHMENT0, m_light, 0);
    glNamedFramebufferTexture(m_framebuffer, GL_COLOR_ATTACHMENT1, m_glow, 0);
    const GLenum buffers[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glNamedFramebufferDrawBuffers(m_framebuffer, 2, buffers);
    if (glCheckNamedFramebufferStatus(m_framebuffer, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
      LOG_ERROR("LightRenderer: the framebuffer of the lights is not complete; the game goes on without them");
      DestroyTarget();
      m_failed = true;
      return false;
    }
    m_width  = width;
    m_height = height;
    return true;
  }

  void LightRenderer::DestroyTarget(void)
  {
    glDeleteFramebuffers(1, &m_framebuffer);
    glDeleteTextures(1, &m_light);
    glDeleteTextures(1, &m_glow);
    m_framebuffer = m_light = m_glow = 0;
    m_width = m_height = 0;
  }

  void LightRenderer::Shutdown(void)
  {
    if (m_vao == 0)
      return;
    DestroyTarget();
    glDeleteVertexArrays(1, &m_vao);
    glDeleteBuffers(1, &m_buffer);
    m_vao = m_buffer = 0;
  }

  void LightRenderer::Draw(Batch& b, const Lighting& lighting)
  {
    auto&         render = ENG::Render::Get();
    const Vector2 pixels = render.GetPixelSize();
    if (pixels.x < 1.0f || pixels.y < 1.0f || !Prepare() ||
        !UpdateTarget(std::max(1, static_cast<int>(std::ceil(pixels.x * RESOLUTION))),
                      std::max(1, static_cast<int>(std::ceil(pixels.y * RESOLUTION)))))
      return;
    const Shader* light = Services::Shaders().Get(LIGHT_KEY);
    const Shader* map   = Services::Shaders().Get(MAP_KEY);
    if (!light || !map)
      return;
    b.Flush();   // the lights change what is already on the screen

    const Camera2D* camera = b.GetCamera2D();
    const glm::mat4 view   = camera ? camera->GetViewProjectionMatrix() : render.GetCanvasProjection();
    const Rectangle seen   = camera ? camera->GetRectCamera() : render.GetCanvasView();
    bool            glow   = false;
    m_visible.clear();
    for (const Light& l : lighting.GetLights())
    {
      if (l.m_radius <= 0.0f || l.m_intensity <= 0.0f || !l.Touches(seen))
        continue;
      const float angle = glm::radians(l.m_angle);
      const float half  = l.m_cone < 360.0f ? glm::radians(l.m_cone * 0.5f) : -1.0f;   // -1: all around
      m_visible.push_back({.m_place = {l.m_position.x, l.m_position.y, l.m_radius, l.m_falloff},
                           .m_color = {l.m_color.m_r * l.m_intensity, l.m_color.m_g * l.m_intensity, l.m_color.m_b * l.m_intensity, l.m_glow},
                           .m_cone  = {std::cos(angle), std::sin(angle), half,
                                       std::max(half * std::clamp(l.m_softness, 0.0f, 1.0f), 0.0002f)}});
      glow = glow || l.m_glow > 0.0f;
    }

    // The light map: the ambient, and each light added to it.
    const Color& ambient    = lighting.GetAmbient();
    const float  start[]    = {ambient.m_r, ambient.m_g, ambient.m_b, 1.0f};
    const float  nothing[]  = {0.0f, 0.0f, 0.0f, 0.0f};
    glDisable(GL_SCISSOR_TEST);   // the batch sets it again in its next flush
    glClearNamedFramebufferfv(m_framebuffer, GL_COLOR, 0, start);
    glClearNamedFramebufferfv(m_framebuffer, GL_COLOR, 1, nothing);
    glBindVertexArray(m_vao);
    if (!m_visible.empty())
    {
      glNamedBufferData(m_buffer, static_cast<GLsizeiptr>(m_visible.size() * sizeof(LightGPU)), m_visible.data(), GL_STREAM_DRAW);
      glBindBufferBase(GL_SHADER_STORAGE_BUFFER, LIGHTS, m_buffer);
      glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
      glViewport(0, 0, m_width, m_height);
      glBlendFunc(GL_ONE, GL_ONE);
      glUseProgram(light->GetProgram());
      glUniformMatrix4fv(VIEW_PROJECTION, 1, GL_FALSE, glm::value_ptr(view));
      glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(m_visible.size()));
      b.CountDrawCall();
    }

    // Screen * light. The blending gives 2 * screen * source, so half of the light goes in:
    // a source cannot be more than 1, and this way a light can make the screen up to twice as bright.
    render.BindTarget();
    glUseProgram(map->GetProgram());
    glBindTextureUnit(0, m_light);
    glUniform1f(SCALE, 0.5f);
    glBlendFuncSeparate(GL_DST_COLOR, GL_SRC_COLOR, GL_ZERO, GL_ONE);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    b.CountDrawCall();
    if (glow)
    {
      glBindTextureUnit(0, m_glow);
      glUniform1f(SCALE, 1.0f);
      glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
      glDrawArrays(GL_TRIANGLES, 0, 3);
      b.CountDrawCall();
    }
    glBindVertexArray(0);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);   // the one of Render::InitGLContext()
  }
}
