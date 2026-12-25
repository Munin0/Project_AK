// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Text/LineWrap.hpp"
// | -------------------------------
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
// | -------------------------------

namespace
{
  /// @brief Every character is 10 wide.
  float Fixed(uint32_t) { return 10.0f; }

  /// @brief The wrapped text, lines joined with '\n'.
  std::string Wrap(std::string_view text, float width)
  {
    return ENG::JoinLines(text, ENG::WrapText(text, width, Fixed));
  }
}

TEST_CASE("LineWrap: cuts between words")
{
  CHECK(Wrap("hola mundo cruel", 100.0f) == "hola mundo\ncruel");   // "hola mundo" fits exactly
  CHECK(Wrap("hola mundo cruel", 99.0f) == "hola\nmundo\ncruel");
  CHECK(Wrap("hola", 100.0f) == "hola");
  CHECK(Wrap("", 100.0f).empty());
  CHECK(ENG::WrapText("", 100.0f, Fixed).size() == 1);
}

TEST_CASE("LineWrap: keeps the line breaks of the text")
{
  CHECK(Wrap("a\n\nbb cc\n", 30.0f) == "a\n\nbb\ncc\n");
  CHECK(Wrap("hola mundo\ncruel", 0.0f) == "hola mundo\ncruel");   // no width: only '\n'
}

TEST_CASE("LineWrap: spaces at a cut belong to no line")
{
  CHECK(Wrap("hola   mundo", 50.0f) == "hola\nmundo");
  CHECK(Wrap("hola mundo   ", 50.0f) == "hola\nmundo");
  CHECK(Wrap("a  b", 100.0f) == "a  b");        // kept inside a line
  CHECK(Wrap("  mundo", 50.0f) == "mundo");     // an indent does not cut a word that fits
}

TEST_CASE("LineWrap: a word wider than the line is cut by characters")
{
  CHECK(Wrap("abcdefg", 30.0f) == "abc\ndef\ng");
  CHECK(Wrap("yo abcdefg", 40.0f) == "yo\nabcd\nefg");
  CHECK(Wrap("ñañañ", 20.0f) == "ña\nña\nñ");    // never inside a UTF-8 sequence
  CHECK(Wrap("abc", 1.0f) == "a\nb\nc");         // at least one character per line
}

TEST_CASE("LineWrap: a partly revealed text never moves a word to another line")
{
  const std::string text  = "¿Cómo estás, compañero? abcdefghijklmnop\nfin";
  const auto        lines = ENG::WrapText(text, 120.0f, Fixed);
  const std::string whole = ENG::JoinLines(text, lines);
  CHECK(lines.size() > 4);
  for (size_t bytes = 0; bytes <= text.size(); ++bytes)
  {
    const std::string part = ENG::JoinLines(text, lines, bytes);
    CHECK(whole.compare(0, part.size(), part) == 0);
  }
  CHECK(ENG::JoinLines(text, lines, text.size()) == whole);
}
