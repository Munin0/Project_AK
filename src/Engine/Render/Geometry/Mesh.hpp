// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Render/Shaders/Vertex.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <cstddef>
#include <cstdint>
#include <vector>
// | -------------------------------

namespace ENG
{
  class Batch;

  /**
   * @brief Many shapes that never change, sent once to the GPU and drawn with one call.
   *
   * For what would be drawn the same in every frame: the terrain of a map, a city, a
   * background with thousands of pieces. What moves or changes goes through the Batch.
   * @code
   * ENG::Mesh ground;
   * ground.AddRectangle({0, 0, 4000, 3000}, GRASS);
   * for (const Tree& tree : trees)
   *   ground.AddCircle(tree.m_at, tree.m_radius, LEAVES, 10);
   * // in Render(), with the camera of the scene:
   * ground.Draw(b);
   * @endcode
   * The shapes are drawn in the order they were added, in the units of the camera, with the
   * default shader. Adding one after Draw() works, but sends all of them again.
   *
   * It must be destroyed while there is an OpenGL context: a member of a scene is.
   */
  class Mesh
  {
    public:
      Mesh() = default;
      ~Mesh();
      Mesh(Mesh&& other) noexcept;
      Mesh& operator=(Mesh&& other) noexcept;
      Mesh(const Mesh&) = delete;
      Mesh& operator=(const Mesh&) = delete;

      void AddTriangle(const Vector2& a, const Vector2& b, const Vector2& c, const Color& color);

      /// @brief Four corners in order, around it.
      void AddQuad(const Vector2& a, const Vector2& b, const Vector2& c, const Vector2& d, const Color& color);
      void AddRectangle(const Rectangle& rect, const Color& color);
      void AddLine(const Vector2& from, const Vector2& to, float width, const Color& color);
      void AddCircle(const Vector2& center, float radius, const Color& color, uint32_t segments = 16);

      /// @brief A circle that goes from a color in its center to another one at its edge: a glow,
      ///        with an edge that is transparent.
      void AddCircle(const Vector2& center, float radius, const Color& color, const Color& edge, uint32_t segments = 16);

      /// @brief A polygon whose corners are all seen from the first one (every convex one is).
      void AddPolygon(const std::vector<Vector2>& points, const Color& color);

      /// @brief The strip between two lines with the same number of points (Bezier::GetSide()).
      void AddStrip(const std::vector<Vector2>& left, const std::vector<Vector2>& right, const Color& color);

      void Clear(void);

      bool        IsEmpty(void) const { return m_indices.empty(); }
      std::size_t GetVertexCount(void) const { return m_vertices.size(); }
      std::size_t GetTriangleCount(void) const { return m_indices.size() / 3; }
      const std::vector<Vertex>& GetVertices(void) const { return m_vertices; }

      /// @brief Draws it with the camera of the batch, over what was drawn before.
      void Draw(Batch& b) const;

    private:
      friend class Batch;   // Batch::DrawMesh() reads the buffers

      uint32_t AddVertex(const Vector2& at, const Color& color);

      /// @brief Creates the buffers, or fills them again if a shape was added.
      void Upload(void) const;
      void DestroyBuffers(void);

      std::vector<Vertex>   m_vertices;
      std::vector<uint32_t> m_indices;
      mutable unsigned int  m_vao = 0, m_vbo = 0, m_ebo = 0;
      mutable bool          m_changed = true;
  };
}
