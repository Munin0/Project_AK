// | -------------------------------
#include "Mesh.hpp"
// | -------------------------------
#include "Engine/Render/Batching/Batch.hpp"
// | -------------------------------
#include <glad/glad.h>
#include <glm/gtc/constants.hpp>
// | -------------------------------
#include <algorithm>
#include <cmath>
#include <utility>
// | -------------------------------

namespace ENG
{
  Mesh::~Mesh()
  {
    DestroyBuffers();
  }

  Mesh::Mesh(Mesh&& other) noexcept
  {
    *this = std::move(other);
  }

  Mesh& Mesh::operator=(Mesh&& other) noexcept
  {
    if (this == &other)
      return *this;
    DestroyBuffers();
    m_vertices = std::move(other.m_vertices);
    m_indices  = std::move(other.m_indices);
    m_vao      = std::exchange(other.m_vao, 0u);
    m_vbo      = std::exchange(other.m_vbo, 0u);
    m_ebo      = std::exchange(other.m_ebo, 0u);
    m_changed  = std::exchange(other.m_changed, true);
    other.m_vertices.clear();
    other.m_indices.clear();
    return *this;
  }

  void Mesh::DestroyBuffers(void)
  {
    if (m_vao == 0)   // never drawn: there may be no OpenGL at all (tests)
      return;
    glDeleteVertexArrays(1, &m_vao);
    glDeleteBuffers(1, &m_vbo);
    glDeleteBuffers(1, &m_ebo);
    m_vao = m_vbo = m_ebo = 0;
  }

  void Mesh::Clear(void)
  {
    m_vertices.clear();
    m_indices.clear();
    m_changed = true;
  }

  uint32_t Mesh::AddVertex(const Vector2& at, const Color& color)
  {
    // Slot 0 is the white texture and layer -1 is no atlas: only the color.
    m_vertices.push_back({.m_position = {at.x, at.y, 0.0f}, .m_color = color, .m_texCoord = {0.0f, 0.0f},
                          .m_texIndex = 0.0f, .m_arrayLayer = -1.0f, .m_effectMode = 0.0f});
    m_changed = true;
    return static_cast<uint32_t>(m_vertices.size() - 1);
  }

  void Mesh::AddTriangle(const Vector2& a, const Vector2& b, const Vector2& c, const Color& color)
  {
    const uint32_t first = AddVertex(a, color);
    AddVertex(b, color);
    AddVertex(c, color);
    m_indices.insert(m_indices.end(), {first, first + 1, first + 2});
  }

  void Mesh::AddQuad(const Vector2& a, const Vector2& b, const Vector2& c, const Vector2& d, const Color& color)
  {
    const uint32_t first = AddVertex(a, color);
    AddVertex(b, color);
    AddVertex(c, color);
    AddVertex(d, color);
    m_indices.insert(m_indices.end(), {first, first + 1, first + 2, first, first + 2, first + 3});
  }

  void Mesh::AddRectangle(const Rectangle& rect, const Color& color)
  {
    AddQuad({rect.x, rect.y}, {rect.x + rect.w, rect.y}, {rect.x + rect.w, rect.y + rect.h}, {rect.x, rect.y + rect.h}, color);
  }

  void Mesh::AddLine(const Vector2& from, const Vector2& to, float width, const Color& color)
  {
    const Vector2 along  = to - from;
    const float   length = along.Length();
    if (length <= 0.0f)
      return;
    const Vector2 side = Vector2{-along.y, along.x} * (width * 0.5f / length);
    AddQuad(from - side, to - side, to + side, from + side, color);
  }

  void Mesh::AddCircle(const Vector2& center, float radius, const Color& color, uint32_t segments)
  {
    AddCircle(center, radius, color, color, segments);
  }

  void Mesh::AddCircle(const Vector2& center, float radius, const Color& color, const Color& edge, uint32_t segments)
  {
    segments = std::max(segments, 3u);
    const uint32_t middle = AddVertex(center, color);
    for (uint32_t i = 0; i < segments; ++i)
    {
      const float angle = 2.0f * glm::pi<float>() * static_cast<float>(i) / static_cast<float>(segments);
      AddVertex(center + Vector2{std::cos(angle), std::sin(angle)} * radius, edge);
      m_indices.insert(m_indices.end(), {middle, middle + 1 + i, middle + 1 + (i + 1) % segments});
    }
  }

  void Mesh::AddPolygon(const std::vector<Vector2>& points, const Color& color)
  {
    if (points.size() < 3)
      return;
    const uint32_t first = AddVertex(points[0], color);
    AddVertex(points[1], color);
    for (std::size_t i = 2; i < points.size(); ++i)
    {
      const uint32_t last = AddVertex(points[i], color);
      m_indices.insert(m_indices.end(), {first, last - 1, last});
    }
  }

  void Mesh::AddStrip(const std::vector<Vector2>& left, const std::vector<Vector2>& right, const Color& color)
  {
    const std::size_t count = std::min(left.size(), right.size());
    for (std::size_t i = 0; i < count; ++i)
    {
      const uint32_t at = AddVertex(left[i], color);
      AddVertex(right[i], color);
      if (i > 0)
        m_indices.insert(m_indices.end(), {at - 2, at - 1, at + 1, at - 2, at + 1, at});
    }
  }

  void Mesh::Upload(void) const
  {
    if (!m_changed)
      return;
    if (m_vao == 0)
    {
      glCreateVertexArrays(1, &m_vao);
      glCreateBuffers(1, &m_vbo);
      glCreateBuffers(1, &m_ebo);
      Batch::SetVertexFormat(m_vao, m_vbo, m_ebo);
    }
    glNamedBufferData(m_vbo, static_cast<GLsizeiptr>(m_vertices.size() * sizeof(Vertex)), m_vertices.data(), GL_STATIC_DRAW);
    glNamedBufferData(m_ebo, static_cast<GLsizeiptr>(m_indices.size() * sizeof(uint32_t)), m_indices.data(), GL_STATIC_DRAW);
    m_changed = false;
  }

  void Mesh::Draw(Batch& b) const
  {
    b.DrawMesh(*this);
  }
}
