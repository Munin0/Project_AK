// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Physics/Collision.hpp"
#include "Engine/Utils/RawGeometry.hpp"
// | -------------------------------

using ENG::Circle;
using ENG::Rectangle;

TEST_CASE("Collision: rectangles")
{
  CHECK(ENG::CollisionAABB(Rectangle{0, 0, 10, 10}, Rectangle{5, 5, 10, 10}));
  CHECK_FALSE(ENG::CollisionAABB(Rectangle{0, 0, 10, 10}, Rectangle{20, 0, 10, 10}));
  CHECK(ENG::CollisionPointRect({5, 5}, Rectangle{0, 0, 10, 10}));
  CHECK_FALSE(ENG::CollisionPointRect({15, 5}, Rectangle{0, 0, 10, 10}));
}

TEST_CASE("Collision: circles")
{
  CHECK(ENG::CollisionCircle(Circle{{0, 0}, 5}, Circle{{8, 0}, 5}));
  CHECK_FALSE(ENG::CollisionCircle(Circle{{0, 0}, 5}, Circle{{11, 0}, 5}));
}
