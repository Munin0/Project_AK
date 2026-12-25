// | -------------------------------
#include "LineWrap.hpp"
// | -------------------------------
#include "Engine/Text/Utf8.hpp"
// | -------------------------------
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>
// | -------------------------------

namespace ENG
{
  namespace
  {
    /// @brief Rounding margin: a text exactly as wide as its area stays in one line.
    constexpr float WIDTH_MARGIN = 0.01f;

    /// @brief Wraps the bytes [begin, end) of @p text, which have no '\n'.
    void WrapParagraph(std::string_view text, size_t begin, size_t end, float maxWidth,
                       const std::function<float(uint32_t)>& advance, std::vector<TextLine>& lines)
    {
      size_t lineStart = begin;
      size_t wordsEnd  = begin;   // end of the last word before the last spaces seen
      size_t nextWord  = begin;   // start of the word after them (== lineStart: no place to cut yet)
      bool   inSpaces  = false;
      float  width     = 0.0f;

      for (size_t i = begin; i < end;)
      {
        const size_t   at = i;
        const uint32_t c  = Utf8::Next(text, i);
        const float    w  = advance(c);

        // Spaces never start a new line: they hang at the end of the current one.
        if (c == ' ' || c == '\t')
        {
          if (!inSpaces)
            wordsEnd = at;
          inSpaces = true;
          nextWord = i;
          width += w;
          continue;
        }
        inSpaces = false;

        if (width + w > maxWidth + WIDTH_MARGIN && at > lineStart)
        {
          const bool   cutAtSpace = nextWord > lineStart;
          const size_t lineEnd    = cutAtSpace ? wordsEnd : at;
          if (lineEnd > lineStart)   // only spaces so far (an indent): drop them
            lines.push_back({lineStart, lineEnd});
          lineStart = cutAtSpace ? nextWord : at;
          wordsEnd  = lineStart;
          nextWord  = lineStart;
          width     = 0.0f;
          i         = lineStart;     // measure again what moves to the new line
          continue;
        }
        width += w;
      }
      lines.push_back({lineStart, inSpaces ? wordsEnd : end});
    }
  }

  std::vector<TextLine> WrapText(std::string_view text, float maxWidth,
                                 const std::function<float(uint32_t)>& advance)
  {
    std::vector<TextLine> lines;
    for (size_t start = 0; start <= text.size();)
    {
      const size_t end = std::min(text.find('\n', start), text.size());
      if (maxWidth > 0.0f)
        WrapParagraph(text, start, end, maxWidth, advance, lines);
      else
        lines.push_back({start, end});
      start = end + 1;
    }
    return lines;
  }

  std::string JoinLines(std::string_view text, const std::vector<TextLine>& lines, size_t visibleBytes)
  {
    const size_t visible = std::min(visibleBytes, text.size());
    std::string joined;
    joined.reserve(visible + lines.size());
    for (size_t i = 0; i < lines.size() && lines[i].m_begin <= visible; ++i)
    {
      if (i > 0)
        joined += '\n';
      joined += text.substr(lines[i].m_begin, std::min(lines[i].m_end, visible) - lines[i].m_begin);
    }
    return joined;
  }
}
