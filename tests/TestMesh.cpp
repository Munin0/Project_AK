// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Render/Geometry/Mesh.hpp"
// | -------------------------------
#include <utility>
#include <vector>
// | -------------------------------

TEST_CASE("Mesh: keeps the shapes in the order they were added")
{
  ENG::Mesh mesh;
  CHECK(mesh.IsEmpty());
  mesh.AddRectangle({10, 20, 30, 40}, ENG::Color(1.0f, 0.0f, 0.0f));
  CHECK(mesh.GetTriangleCount() == 2);
  CHECK(mesh.GetVertexCount() == 4);
  CHECK(mesh.GetVertices()[2].m_position.x == 40.0f);
  CHECK(mesh.GetVertices()[2].m_position.y == 60.0f);
  CHECK(mesh.GetVertices()[2].m_color.r == 1.0f);
  CHECK(mesh.GetVertices()[2].m_arrayLayer == -1.0f);   // no atlas

  mesh.AddCircle({0, 0}, 5, {}, 8);
  CHECK(mesh.GetTriangleCount() == 10);
  CHECK(mesh.GetVertexCount() == 13);
  mesh.AddTriangle({0, 0}, {1, 0}, {0, 1}, {});
  CHECK(mesh.GetTriangleCount() == 11);
  mesh.AddPolygon({{0, 0}, {2, 0}, {3, 1}, {2, 2}, {0, 2}}, {});
  CHECK(mesh.GetTriangleCount() == 14);
  mesh.AddStrip({{0, 0}, {1, 0}, {2, 0}}, {{0, 1}, {1, 1}, {2, 1}}, {});
  CHECK(mesh.GetTriangleCount() == 18);

  mesh.Clear();
  CHECK(mesh.IsEmpty());
  CHECK(mesh.GetVertexCount() == 0);
  mesh.AddCircle({0, 0}, 5, ENG::Color(1.0f, 1.0f, 1.0f, 1.0f), ENG::Color(1.0f, 1.0f, 1.0f, 0.0f), 8);
  CHECK(mesh.GetVertices()[0].m_color.a == 1.0f);
  CHECK(mesh.GetVertices()[1].m_color.a == 0.0f);
}

TEST_CASE("Mesh: a line is as wide as it is told, and what is not a shape adds nothing")
{
  ENG::Mesh mesh;
  mesh.AddLine({0, 0}, {10, 0}, 4, {});
  REQUIRE(mesh.GetVertexCount() == 4);
  CHECK(mesh.GetVertices()[0].m_position.y == doctest::Approx(-2));
  CHECK(mesh.GetVertices()[2].m_position.y == doctest::Approx(2));
  CHECK(mesh.GetVertices()[2].m_position.x == doctest::Approx(10));
  mesh.AddLine({5, 5}, {5, 5}, 4, {});
  mesh.AddPolygon({{0, 0}, {1, 1}}, {});
  mesh.AddStrip({}, {}, {});
  CHECK(mesh.GetVertexCount() == 4);

  ENG::Mesh other = std::move(mesh);
  CHECK(other.GetVertexCount() == 4);
  mesh = ENG::Mesh{};
  CHECK(mesh.IsEmpty());
}
