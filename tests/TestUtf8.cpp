// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Text/Utf8.hpp"
// | -------------------------------
#include <string>
// | -------------------------------

TEST_CASE("Utf8: length and offsets count codepoints, not bytes")
{
  const std::string s = "añ€😀";   // 1 + 2 + 3 + 4 bytes
  CHECK(s.size() == 10);
  CHECK(ENG::Utf8::Length(s) == 4);
  CHECK(ENG::Utf8::ByteOffset(s, 2) == 3);
  CHECK(ENG::Utf8::NextOffset(s, 1) == 3);
  CHECK(ENG::Utf8::Prev(s, 10) == 6);
  CHECK(ENG::Utf8::Prev(s, 0) == 0);
}

TEST_CASE("Utf8: decode and broken sequences")
{
  const std::string s = "ñ";
  size_t i = 0;
  CHECK(ENG::Utf8::Next(s, i) == 0xF1);
  CHECK(i == 2);

  const std::string cut = "\xC3";   // first byte of a 2-byte sequence only
  i = 0;
  CHECK(ENG::Utf8::Next(cut, i) == ENG::Utf8::REPLACEMENT);
  CHECK(i == 1);
}

TEST_CASE("Utf8: PopBack removes one whole codepoint")
{
  std::string s = "año€";
  ENG::Utf8::PopBack(s);
  CHECK(s == "año");
  ENG::Utf8::PopBack(s);
  ENG::Utf8::PopBack(s);
  CHECK(s == "a");
  ENG::Utf8::PopBack(s);
  ENG::Utf8::PopBack(s);   // empty: nothing happens
  CHECK(s.empty());
}
