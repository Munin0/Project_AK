// | -------------------------------
#pragma once
// | -------------------------------
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>
// | -------------------------------

namespace ENG
{
  /// @brief One drawn line of a text: the bytes [m_begin, m_end) of it, without its line break.
  struct TextLine
  {
    size_t m_begin = 0;   ///< First byte of the line.
    size_t m_end   = 0;   ///< Byte after the last one.
  };

  /**
   * @brief Splits a text in lines no wider than @p maxWidth, cutting between words.
   *
   * A '\n' always starts a new line. The spaces where a line is cut belong to no line,
   * so they do not count when it is aligned. A word wider than @p maxWidth is cut by
   * characters (never inside a UTF-8 sequence), and every line takes at least one
   * character, however small @p maxWidth is. It draws and copies nothing: the lines
   * point into @p text. TextAPI::WrapLines() calls it with the widths of a Font.
   *
   * @param[in] text     UTF-8 text.
   * @param[in] maxWidth Width available for each line; <= 0 only cuts at '\n'.
   * @param[in] advance  Width of a codepoint, same units as @p maxWidth.
   * @return The lines, in order; at least one (empty for an empty text).
   */
  std::vector<TextLine> WrapText(std::string_view text, float maxWidth,
                                 const std::function<float(uint32_t)>& advance);

  /**
   * @brief Joins the lines of a wrapped text with '\n', ready to measure or draw.
   *
   * @param[in] text         Text given to WrapText().
   * @param[in] lines        What it returned.
   * @param[in] visibleBytes Only the first bytes of @p text are taken (TextReveal);
   *                         by default, all of them.
   */
  std::string JoinLines(std::string_view text, const std::vector<TextLine>& lines,
                        size_t visibleBytes = std::string_view::npos);
}
