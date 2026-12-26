// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/GUI/TextReveal.hpp"
// | -------------------------------
#include <ostream>   // doctest prints the string_view of a CHECK (MSVC needs it)
// | -------------------------------

using ENG::TextReveal;

TEST_CASE("TextReveal: shows whole characters at the given speed")
{
  TextReveal reveal;
  reveal.Start("¡Año!", 10.0f);
  CHECK(reveal.GetVisible().empty());
  CHECK_FALSE(reveal.IsDone());
  reveal.Update(0.05f);                 // half a character
  CHECK(reveal.GetVisible().empty());
  reveal.Update(0.06f);
  CHECK(reveal.GetVisible() == "¡");    // 2 bytes, never cut
  reveal.Update(0.2f);
  CHECK(reveal.GetVisible() == "¡Añ");
  reveal.Update(10.0f);                 // past the end
  CHECK(reveal.GetVisible() == "¡Año!");
  CHECK(reveal.IsDone());
}

TEST_CASE("TextReveal: Finish, Show and a speed of 0 show everything")
{
  TextReveal reveal;
  CHECK(reveal.IsDone());               // no text yet

  reveal.Start("hola", 1.0f);
  reveal.Finish();
  CHECK(reveal.GetVisible() == "hola");
  CHECK(reveal.IsDone());

  reveal.Start("otra", 0.0f);
  CHECK(reveal.GetVisible() == "otra");
  reveal.Show("más");
  CHECK(reveal.GetVisible() == "más");
}

TEST_CASE("TextReveal: Start begins again")
{
  TextReveal reveal;
  reveal.Show("primero");
  reveal.Start("segundo", 10.0f);
  CHECK(reveal.GetVisible().empty());
  CHECK(reveal.GetText() == "segundo");
}
