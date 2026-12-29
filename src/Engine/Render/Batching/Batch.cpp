// | ------------------------------------ |
#include "Batch.hpp"
// | ------------------------------------ |
#include "Engine/Debug/DebugView.hpp"
#include "Engine/Render/Camera/Camera2D.hpp"
#include "Engine/Render/Geometry/Mesh.hpp"
#include "Engine/Render/Image/AtlasData.hpp"
#include "Engine/Render/Render.hpp"
#include "Engine/Render/Image/Image.hpp"
#include "Engine/Render/Shaders/Vertex.hpp"
#include "Engine/Render/Shaders/Shader.hpp"
#include "Engine/Services/Services.hpp"
#include "Engine/Services/AssetsManager.hpp"
#include "Engine/Services/ClockManager.hpp"
#include "Engine/Services/ShaderManager.hpp"
#include "Engine/Text/TextAPI.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Vector2.hpp"
// | ------------------------------------ |
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/ext/scalar_constants.hpp>
#include <glm/ext/vector_float2.hpp>
#include <glm/ext/vector_float4.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/type_ptr.hpp>
// | ------------------------------------ |
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <memory>
#include <string>
#include <vector>
// | ------------------------------------ |

namespace ENG
{
#ifndef NDEBUG   // only registered in debug builds (see Init)
  static void GLAPIENTRY GLDebugCallback(GLenum /*source*/, GLenum type, GLuint id, GLenum severity, GLsizei, const GLchar* message, const void*)
  {
    if (severity == GL_DEBUG_SEVERITY_NOTIFICATION) return;
 
    const char* severityStr =
      severity == GL_DEBUG_SEVERITY_HIGH   ? "HIGH"   :
      severity == GL_DEBUG_SEVERITY_MEDIUM ? "MEDIUM" :
      severity == GL_DEBUG_SEVERITY_LOW    ? "LOW"    : "NOTIFICATION";
 
    const char* typeStr =
      type == GL_DEBUG_TYPE_ERROR               ? "ERROR"      :
      type == GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR  ? "DEPRECATED" :
      type == GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR   ? "UB"         :
      type == GL_DEBUG_TYPE_PORTABILITY          ? "PORTABILITY": "OTHER";
 
    auto msg = TextAPI::Get().FormatText("[GL %s][%s] (id=%u) %s", severityStr, typeStr, id, message);
    LOG_ERROR("" + msg);
  }
#endif


  void Batch::SetVertexFormat(unsigned int vao, unsigned int vbo, unsigned int ebo)
  {
    // VBO to binding point 0 of the VAO (stripe = sizeof(Vertex))
    glVertexArrayVertexBuffer(vao, 0, vbo, 0, sizeof(Vertex));
    glVertexArrayElementBuffer(vao,ebo);

    // Vertex attributes
    // | -> Position
    glEnableVertexArrayAttrib(vao, 0);
    glVertexArrayAttribFormat(vao, 0, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, m_position));
    glVertexArrayAttribBinding(vao, 0, 0);

    // | -> Color
    glEnableVertexArrayAttrib(vao, 1);
    glVertexArrayAttribFormat(vao, 1, 4, GL_FLOAT, GL_FALSE, offsetof(Vertex, m_color));
    glVertexArrayAttribBinding(vao, 1, 0);

    // | -> TextCoord
    glEnableVertexArrayAttrib(vao, 2);
    glVertexArrayAttribFormat(vao, 2, 2, GL_FLOAT, GL_FALSE, offsetof(Vertex, m_texCoord));
    glVertexArrayAttribBinding(vao, 2, 0);

    // | -> TexIndex
    glEnableVertexArrayAttrib(vao, 3);
    glVertexArrayAttribFormat(vao, 3, 1, GL_FLOAT, GL_FALSE, offsetof(Vertex, m_texIndex));
    glVertexArrayAttribBinding(vao, 3, 0);

    // | -> ArrayLayer
    glEnableVertexArrayAttrib(vao, 4);
    glVertexArrayAttribFormat(vao, 4, 1, GL_FLOAT, GL_FALSE, offsetof(Vertex, m_arrayLayer));
    glVertexArrayAttribBinding(vao, 4, 0);

    // | -> ArrayLayer
    glEnableVertexArrayAttrib(vao, 5);
    glVertexArrayAttribFormat(vao, 5, 1, GL_FLOAT, GL_FALSE, offsetof(Vertex, m_effectMode));
    glVertexArrayAttribBinding(vao, 5, 0);
  }

  void Batch::Init()
  {
    // Starting buffer on CPU
    m_vertexBufferBase = new Vertex[MAX_VERTS];
    m_indexBufferBase  = new uint32_t[MAX_INDICES];
 
#ifndef NDEBUG
    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageCallback(GLDebugCallback, nullptr);
    glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
#endif

    // Create objects via DSA
    glCreateVertexArrays(1, &m_vao);
    glCreateBuffers(1,&m_vbo);
    glCreateBuffers(1,&m_ebo);

    glNamedBufferData(m_vbo, MAX_VERTS * sizeof(Vertex), nullptr, GL_DYNAMIC_DRAW);
    glNamedBufferData(m_ebo, MAX_INDICES * sizeof(uint32_t), nullptr, GL_DYNAMIC_DRAW);

    SetVertexFormat(m_vao, m_vbo, m_ebo);

    // White Texture 1x1 -> DSA + storage immutable (glTextureStorage2D)
    glCreateTextures(GL_TEXTURE_2D, 1, &m_whiteTexture);
    glTextureParameteri(m_whiteTexture, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTextureParameteri(m_whiteTexture, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTextureParameteri(m_whiteTexture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(m_whiteTexture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    uint32_t white = 0xFFFFFFFF;
    glTextureStorage2D(m_whiteTexture, 1, GL_RGBA8, 1, 1);
    glTextureSubImage2D(m_whiteTexture, 0,0,0,1,1, GL_RGBA, GL_UNSIGNED_BYTE, &white);
    m_textureSlots[0] = m_whiteTexture;

    // Shader
    // Without the default shader nothing can be drawn: nothing to recover.
    if(!Services::Shaders().Load("gl/texture.fs","gl/texture.vs", ShaderManager::DEFAULT_KEY))
      LOG_FATAL("The default shader (shaders/gl/texture) could not be loaded. Files of the game may be missing: install it again.");
    this->m_shader = Services::Shaders().Get(ShaderManager::DEFAULT_KEY);
    this->m_defaultShader = this->m_shader;
    glUseProgram(this->m_shader->GetProgram());

    m_arrayTextureID = Services::Assets().GetTextureArrayID();

    glCreateBuffers(1, &m_frameUBO);
    glNamedBufferData(m_frameUBO, sizeof(FrameDataGPU), nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, m_frameUBO);
  }

  void Batch::UpdateFrameData(const glm::mat4& viewProj)
  {
    FrameDataGPU data;
    data.ViewProjection = viewProj;
    data.Time           = Services::Clock().GetTime();
 
    Vector2 wS = Render::Get().GetScreenSize();
    data.ScreenWidth  = wS.x;
    data.ScreenHeight = wS.y;
 
    glNamedBufferSubData(m_frameUBO, 0, sizeof(FrameDataGPU), &data);
  }

  void Batch::Shutdown()
  {
    m_camera = nullptr;
    m_defaultShader = nullptr;

    glDeleteVertexArrays(1, &m_vao);
    glDeleteBuffers(1, &m_vbo);
    glDeleteBuffers(1, &m_ebo);
    glDeleteBuffers(1, &m_frameUBO);
    glDeleteTextures(1, &m_whiteTexture);
    delete [] m_vertexBufferBase;
    delete [] m_indexBufferBase;
  }

  void Batch::Begin()
  {
    StartBatch();
    m_frameStats = {};
    m_clipStack.clear();
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_SCISSOR_TEST);   // Render::Clear (glClear) must not be clipped
  }
  
  void Batch::End()
  {
    Flush();
    SetMaterial(nullptr);
    m_lastFrameStats = m_frameStats;
    if (!m_clipStack.empty())
      LOG_ERROR("Batch: PushClipRect without PopClipRect");
    m_clipStack.clear();
    glDisable(GL_SCISSOR_TEST);
  }

  void Batch::PushClipRect(const glm::vec4& rect)
  {
    Flush();   // what was batched before is not clipped by this rect
    glm::vec4 clip = rect;
    if (!m_clipStack.empty())
    {
      // Nested: only the part inside the current clip is visible.
      const glm::vec4& top = m_clipStack.back();
      const float x0 = std::max(clip.x, top.x);
      const float y0 = std::max(clip.y, top.y);
      const float x1 = std::min(clip.x + clip.z, top.x + top.z);
      const float y1 = std::min(clip.y + clip.w, top.y + top.w);
      clip = {x0, y0, std::max(0.0f, x1 - x0), std::max(0.0f, y1 - y0)};
    }
    m_clipStack.push_back(clip);
  }

  void Batch::PopClipRect()
  {
    if (m_clipStack.empty())
    {
      LOG_ERROR("Batch: PopClipRect without PushClipRect");
      return;
    }
    Flush();   // what was batched inside the clip is drawn with it
    m_clipStack.pop_back();
  }

  void Batch::ApplyClip(const glm::mat4& proj) const
  {
    if (m_clipStack.empty())
    {
      glDisable(GL_SCISSOR_TEST);
      return;
    }

    // Clip corners -> NDC -> window pixels (GL: origin at the bottom-left).
    // The four corners, so a rotated camera still gets the box that contains them.
    const glm::vec4& r         = m_clipStack.back();
    const Vector2    pixelSize = Render::Get().GetPixelSize();
    const glm::vec2  corners[4] = {{r.x, r.y}, {r.x + r.z, r.y}, {r.x, r.y + r.w}, {r.x + r.z, r.y + r.w}};
    float minX = pixelSize.x, minY = pixelSize.y, maxX = 0.0f, maxY = 0.0f;
    for (const glm::vec2& corner : corners)
    {
      const glm::vec4 ndc = proj * glm::vec4(corner, 0.0f, 1.0f);
      const float px = (ndc.x / ndc.w * 0.5f + 0.5f) * pixelSize.x;
      const float py = (ndc.y / ndc.w * 0.5f + 0.5f) * pixelSize.y;
      minX = std::min(minX, px);
      minY = std::min(minY, py);
      maxX = std::max(maxX, px);
      maxY = std::max(maxY, py);
    }

    const GLint x = static_cast<GLint>(std::floor(std::max(minX, 0.0f)));
    const GLint y = static_cast<GLint>(std::floor(std::max(minY, 0.0f)));
    const GLint w = std::max(0, static_cast<GLint>(std::ceil(maxX)) - x);
    const GLint h = std::max(0, static_cast<GLint>(std::ceil(maxY)) - y);
    glEnable(GL_SCISSOR_TEST);
    glScissor(x, y, w, h);
    DebugView::NoteClipRect(x, y, w, h);   // debug overlay; nothing in Release
  }

  void Batch::SetMaterial(Shader* material)
  {
    Shader* target = material != nullptr ? material : m_defaultShader;
    if(m_shader != target)
    {
      Flush();
      m_shader = target;
    }
  }

  void Batch::SetCamera2D(ENG::Camera2D* camera)
  {
    // The camera is read at Flush(): draw what was batched with the old one first,
    // so a scene can switch to screen space (nullptr) for its UI in the same frame.
    if(camera != m_camera)
      Flush();
    m_camera = camera;
  }

  Camera2D* Batch::GetCamera2D() const
  {
    return this->m_camera;
  }

  void Batch::StartBatch()
  {
    m_vertexBufferPtr = m_vertexBufferBase;
    m_indexBufferPtr  = m_indexBufferBase;
    m_indexCount = 0;
    m_vertexCount = 0;
    m_textureSlotIndex = 1;
  }

  void Batch::Prepare(Shader* shader)
  {
    // No camera = Screen space: canvas units, scaled and centered in the window.
    m_proj = Render::Get().GetCanvasProjection();

    // Load Matrix
    glm::mat4 proj = m_proj;
    if(m_camera != nullptr)
    {
      proj = m_camera->GetViewProjectionMatrix();
    }

    glUseProgram(shader->GetProgram());

    // Per-frame data (view-projection, time, screen size) and clip
    UpdateFrameData(proj);
    ApplyClip(proj);

    // Bind all textures
    for(uint32_t i = 0; i < m_textureSlotIndex; i++)
      glBindTextureUnit(i, m_textureSlots[i]);
    glBindTextureUnit(ARRAY_TEXTURE_UNIT, m_arrayTextureID);
  }

  void Batch::DrawMesh(const Mesh& mesh)
  {
    if (mesh.IsEmpty())
      return;
    Flush();   // what was drawn before goes under it
    mesh.Upload();
    Prepare(m_defaultShader);
    glBindVertexArray(mesh.m_vao);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(mesh.m_indices.size()), GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
    ++m_frameStats.m_drawCalls;
    m_frameStats.m_vertices += static_cast<uint32_t>(mesh.m_vertices.size());
    m_frameStats.m_indices  += static_cast<uint32_t>(mesh.m_indices.size());
  }

  void Batch::Flush()
  {
    if(m_indexCount == 0) return;

    Prepare(m_shader);

    // Push vertex to VRam
    uint32_t dataSize = (uint32_t)((uint8_t*)m_vertexBufferPtr - (uint8_t*)m_vertexBufferBase);
    glNamedBufferSubData(m_vbo, 0, dataSize, m_vertexBufferBase);
    
    uint32_t indexSize = (uint32_t)((uint8_t*)m_indexBufferPtr - (uint8_t*)m_indexBufferBase);
    glNamedBufferSubData(m_ebo, 0, indexSize, m_indexBufferBase);

    glBindVertexArray(m_vao);
    glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
    ++m_frameStats.m_drawCalls;
    m_frameStats.m_vertices += m_vertexCount;
    m_frameStats.m_indices  += m_indexCount;
    glBindVertexArray(0);

    StartBatch();  // Reset
  }

  float Batch::GetTextureIndex(const RImage& texture)
  {
    GLuint id = texture.GetID();
  
    // Search if exist on index;
    for(uint32_t i = 1; i< m_textureSlotIndex; i++)
    {
      if(m_textureSlots[i] == id)
        return (float)i;
    }

    // if Slots full -> Flush and reset
    if(m_textureSlotIndex >= MAX_TEXTURES)
      Flush();

    m_textureSlots[m_textureSlotIndex] = id;
    return (float)m_textureSlotIndex++;
  }

  bool Batch::EnsureCapacity(uint32_t vertexCount, uint32_t indexCount)
  {
    // Geometry that would not fit even in an empty batch can never be drawn.
    if(vertexCount > MAX_VERTS || indexCount > MAX_INDICES)
      return false;

    if(m_vertexCount + vertexCount > MAX_VERTS || m_indexCount + indexCount > MAX_INDICES)
      Flush();

    return true;
  }

  void Batch::PushVertex(const glm::vec2& pos, const glm::vec4& color, const glm::vec2& uv, float texIndex, float arrayLayer, float effectMode)
  {
    m_vertexBufferPtr->m_position   = {pos.x, pos.y, 0.0f};
    m_vertexBufferPtr->m_color      = color;
    m_vertexBufferPtr->m_texCoord   = uv;
    m_vertexBufferPtr->m_texIndex   = texIndex;
    m_vertexBufferPtr->m_arrayLayer = arrayLayer;
    m_vertexBufferPtr->m_effectMode = effectMode;
    m_vertexBufferPtr++;
    m_vertexCount++;
  }

  void Batch::PushQuadIndices(uint32_t base)
  {
    *m_indexBufferPtr++ = base + 0;
    *m_indexBufferPtr++ = base + 1;
    *m_indexBufferPtr++ = base + 2;
    *m_indexBufferPtr++ = base + 2;
    *m_indexBufferPtr++ = base + 3;
    *m_indexBufferPtr++ = base + 0;
    m_indexCount += 6;
  }

  void Batch::PushTriangleIndices(uint32_t a, uint32_t b, uint32_t c)
  {
    *m_indexBufferPtr++ = a;
    *m_indexBufferPtr++ = b;
    *m_indexBufferPtr++ = c;
    m_indexCount += 3;
  }

  void Batch::DrawQuad(const glm::vec2& pos, const glm::vec2& size, const glm::vec4& color)
  {
    EnsureCapacity(4, 6);

    uint32_t base = m_vertexCount;
    PushVertex({pos.x,          pos.y},          color, {0.0f, 0.0f}, 0.0f, -1.0f); // Bottom-left
    PushVertex({pos.x + size.x, pos.y},          color, {1.0f, 0.0f}, 0.0f, -1.0f); // Bottom-right
    PushVertex({pos.x + size.x, pos.y + size.y}, color, {1.0f, 1.0f}, 0.0f, -1.0f); // Top-right
    PushVertex({pos.x,          pos.y + size.y}, color, {0.0f, 1.0f}, 0.0f, -1.0f); // Top-left
    PushQuadIndices(base);
  }

  void Batch::DrawQuadOutline(const glm::vec2& pos, const glm::vec2& size, const glm::vec4& color, float thickness)
  {
    const float x = pos.x, y = pos.y, w = size.x, h = size.y;
    // Thicker than half the rect: the sides would get a negative height.
    thickness = std::min(thickness, std::min(w, h) * 0.5f);

    DrawQuad({x, y}, {w, thickness}, color);                                                // Top
    DrawQuad({x, y + h - thickness}, {w, thickness}, color);                              // Bottom
    DrawQuad({x, y + thickness}, {thickness, h - thickness * 2}, color);                   // Left
    DrawQuad({x + w - thickness, y + thickness}, {thickness, h - thickness * 2}, color); // Right
  }
  
  void Batch::DrawGlyph(const glm::vec2& pos, const glm::vec2& size, 
      std::shared_ptr<RImage> fontAtlas, const glm::vec2& uvMin, const glm::vec2& uvMax, const glm::vec4& tint, float effectMode)
  {
    if(!fontAtlas)
      return;

    // Capacity first: GetTextureIndex() may flush too, and a flush after it
    // would invalidate the slot it returned.
    EnsureCapacity(4, 6);
    float textureIndex = GetTextureIndex(*fontAtlas);

    uint32_t base = m_vertexCount;
    PushVertex({pos.x,          pos.y},          tint, {uvMin.x, uvMin.y}, textureIndex, -1.0f, effectMode);
    PushVertex({pos.x + size.x, pos.y},          tint, {uvMax.x, uvMin.y}, textureIndex, -1.0f, effectMode);
    PushVertex({pos.x + size.x, pos.y + size.y}, tint, {uvMax.x, uvMax.y}, textureIndex, -1.0f, effectMode);
    PushVertex({pos.x,          pos.y + size.y}, tint, {uvMin.x, uvMax.y}, textureIndex, -1.0f, effectMode);
    PushQuadIndices(base);
  }

  void Batch::DrawTexture(const glm::vec2& pos, const glm::vec2& size, std::shared_ptr<RImage> texture, const glm::vec4& tint, float effectMode)
  {
    if(!texture)
      return;

    // Capacity first: see DrawGlyph().
    EnsureCapacity(4, 6);
    float textureIndex = GetTextureIndex(*texture);

    uint32_t base = m_vertexCount;
    PushVertex({pos.x,          pos.y},          tint, {0.0f, 0.0f}, textureIndex, -1.0f, effectMode);
    PushVertex({pos.x + size.x, pos.y},          tint, {1.0f, 0.0f}, textureIndex, -1.0f, effectMode);
    PushVertex({pos.x + size.x, pos.y + size.y}, tint, {1.0f, 1.0f}, textureIndex, -1.0f, effectMode);
    PushVertex({pos.x,          pos.y + size.y}, tint, {0.0f, 1.0f}, textureIndex, -1.0f, effectMode);
    PushQuadIndices(base);
  }

  void Batch::DrawAtlasSprite(const glm::vec2& pos, const glm::vec2& size, int layer, const glm::vec2& uvMin, const glm::vec2& uvMax, const glm::vec4& tint, float effectMode)
  {
    EnsureCapacity(4, 6);

    uint32_t base = m_vertexCount;
    float arrayLayer = static_cast<float>(layer);
    PushVertex({pos.x,          pos.y},          tint, {uvMin.x, uvMin.y}, 0.0f, arrayLayer, effectMode);
    PushVertex({pos.x + size.x, pos.y},          tint, {uvMax.x, uvMin.y}, 0.0f, arrayLayer, effectMode);
    PushVertex({pos.x + size.x, pos.y + size.y}, tint, {uvMax.x, uvMax.y}, 0.0f, arrayLayer, effectMode);
    PushVertex({pos.x,          pos.y + size.y}, tint, {uvMin.x, uvMax.y}, 0.0f, arrayLayer, effectMode);
    PushQuadIndices(base);
  }

  void Batch::DrawAtlasSprite(const glm::vec2& pos, const glm::vec2& size, int layer, const glm::vec2& uvMin, const glm::vec2& uvMax, const SpriteTransform& xf, const glm::vec4& tint, float effectMode)
  {
    EnsureCapacity(4, 6);

    glm::vec2 uv0 = uvMin, uv1 = uvMax;
    ApplySpriteFlip(uv0, uv1, xf);
    PushTexturedQuad(ComputeSpriteCorners(pos, size, xf), uv0, uv1, tint, 0.0f, static_cast<float>(layer), effectMode);
  }

  void Batch::DrawTexture(const glm::vec2& pos, const glm::vec2& size, std::shared_ptr<RImage> texture, const SpriteTransform& xf, const glm::vec4& tint, float effectMode)
  {
    if(!texture)
      return;

    // Capacity first: see DrawGlyph().
    EnsureCapacity(4, 6);
    float textureIndex = GetTextureIndex(*texture);

    glm::vec2 uv0{0.0f, 0.0f}, uv1{1.0f, 1.0f};
    ApplySpriteFlip(uv0, uv1, xf);
    PushTexturedQuad(ComputeSpriteCorners(pos, size, xf), uv0, uv1, tint, textureIndex, -1.0f, effectMode);
  }

  void Batch::PushTexturedQuad(const SpriteCorners& corners, const glm::vec2& uvMin, const glm::vec2& uvMax,
      const glm::vec4& tint, float texIndex, float arrayLayer, float effectMode)
  {
    uint32_t base = m_vertexCount;
    PushVertex(corners[0], tint, {uvMin.x, uvMin.y}, texIndex, arrayLayer, effectMode);
    PushVertex(corners[1], tint, {uvMax.x, uvMin.y}, texIndex, arrayLayer, effectMode);
    PushVertex(corners[2], tint, {uvMax.x, uvMax.y}, texIndex, arrayLayer, effectMode);
    PushVertex(corners[3], tint, {uvMin.x, uvMax.y}, texIndex, arrayLayer, effectMode);
    PushQuadIndices(base);
  }

  void Batch::DrawAtlasIsometric(int atlasLayer, const UVRect& rect, const glm::vec2& pos, const glm::vec2& size, float offset)
  {
    glm::vec2 drawPos = pos - glm::vec2(0.0f, offset);
    DrawAtlasSprite(drawPos, size, atlasLayer, rect.m_uvMin, rect.m_uvMax);
  }

  void Batch::DrawCircle(const glm::vec2& center, float radius, const glm::vec4& color, uint32_t segments)
  {
    if(segments < 3)
      segments = 3;

    float angleIncrement = 2.0f * glm::pi<float>() / static_cast<float>(segments);

    // One triangle (3 vertices, 3 indices) per segment. The capacity is checked
    // per segment, so a circle with many segments may be split across flushes.
    for (uint32_t i = 0; i < segments; ++i)
    {
      EnsureCapacity(3, 3);

      float angle1 = static_cast<float>(i) * angleIncrement;
      float angle2 = static_cast<float>(i + 1) * angleIncrement;
      float c1 = std::cos(angle1), s1 = std::sin(angle1);
      float c2 = std::cos(angle2), s2 = std::sin(angle2);

      uint32_t base = m_vertexCount;
      PushVertex(center,                                        color, {0.5f, 0.5f},                         0.0f, -1.0f);
      PushVertex({center.x + radius * c1, center.y + radius * s1}, color, {0.5f + 0.5f * c1, 0.5f + 0.5f * s1}, 0.0f, -1.0f);
      PushVertex({center.x + radius * c2, center.y + radius * s2}, color, {0.5f + 0.5f * c2, 0.5f + 0.5f * s2}, 0.0f, -1.0f);
      PushTriangleIndices(base, base + 1, base + 2);
    }
  }

  void Batch::DrawCircleOutline(const glm::vec2& center, float radius, const glm::vec4& outcolor, float thickness, uint32_t segments)
  {
    if(segments < 3)
      segments = 3;

    float angleIncrement = 2.0f * glm::pi<float>() / static_cast<float>(segments);

    for (uint32_t i = 0; i < segments; ++i)
    {
      float angle1 = static_cast<float>(i) * angleIncrement;
      float angle2 = static_cast<float>(i + 1) * angleIncrement;

      glm::vec2 p1 = {center.x + radius * std::cos(angle1), center.y + radius * std::sin(angle1)};
      glm::vec2 p2 = {center.x + radius * std::cos(angle2), center.y + radius * std::sin(angle2)};

      DrawLine(p1, p2, thickness, outcolor);
    }
  }

  void Batch::DrawTriangle(const glm::vec2& pointA, const glm::vec2& pointB, const glm::vec2& pointC, const glm::vec4& color)
  {
    EnsureCapacity(3, 3);

    uint32_t base = m_vertexCount;
    PushVertex(pointA, color, {0.0f, 0.0f}, 0.0f, -1.0f);
    PushVertex(pointB, color, {0.5f, 1.0f}, 0.0f, -1.0f);
    PushVertex(pointC, color, {1.0f, 0.0f}, 0.0f, -1.0f);
    PushTriangleIndices(base, base + 1, base + 2);
  }

  void Batch::DrawLine(const glm::vec2& a, const glm::vec2& b, float thickness, const glm::vec4& color)
  {
    EnsureCapacity(4, 6);

    Vector2 v = {a.x, a.y};
    Vector2 vb = {b.x,b.y};
    Vector2 r = v-vb;
    r.Normalize();

    glm::vec2 direction = {r.x,r.y};
    glm::vec2 normal    = glm::vec2(-direction.y, direction.x) * (thickness * 0.5f);

    uint32_t base = m_vertexCount;
    PushVertex(a - normal, color, {0.0f, 0.0f}, 0.0f, -1.0f); // Bottom-left
    PushVertex(b - normal, color, {1.0f, 0.0f}, 0.0f, -1.0f); // Bottom-right
    PushVertex(b + normal, color, {1.0f, 1.0f}, 0.0f, -1.0f); // Top-right
    PushVertex(a + normal, color, {0.0f, 1.0f}, 0.0f, -1.0f); // Top-left
    PushQuadIndices(base);
  }
  
  void Batch::DrawPolygon(const std::vector<glm::vec2>& points, const glm::vec4& color)
  {
    if(points.size() < 3) return;

    // Triangle fan: n vertices and (n - 2) triangles. A fan cannot be split
    // across flushes, so all of it must fit in one batch.
    const auto vertexCount = static_cast<uint32_t>(points.size());
    const uint32_t indexCount = (vertexCount - 2) * 3;
    if(!EnsureCapacity(vertexCount, indexCount))
    {
      LOG_ERROR("Batch::DrawPolygon: too many points (" + std::to_string(vertexCount) + ")");
      return;
    }

    uint32_t base = m_vertexCount;
    for(const auto& p : points)
      PushVertex(p, color, {0.0f, 0.0f}, 0.0f, -1.0f);

    for(uint32_t i = 1; i < vertexCount - 1; i++)
      PushTriangleIndices(base, base + i, base + i + 1);
  }

}
