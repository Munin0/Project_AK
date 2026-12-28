// | -------------------------------
#include "Table.hpp"
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/GUI/Widget.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Batching/Drawer.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Text/Font/Font.hpp"
#include "Engine/Text/TextAPI.hpp"
#include "Engine/Text/Utf8.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
#include "SDL3/SDL_mouse.h"
// | -------------------------------
#include <algorithm>
#include <charconv>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
// | -------------------------------

namespace
{
  constexpr float PADDING   = 8.0f;   // between the text and the edges of its cell
  constexpr float GRID_LINE = 2.0f;   // one unit could vanish in a window smaller than the canvas

  std::optional<double> ToNumber(std::string_view text)
  {
    if (text.starts_with('+'))   // from_chars does not take it
      text.remove_prefix(1);
    double     number        = 0.0;
    const auto [end, result] = std::from_chars(text.data(), text.data() + text.size(), number, std::chars_format::fixed);
    if (result != std::errc{} || end != text.data() + text.size())
      return std::nullopt;
    return number == number ? std::optional(number) : std::nullopt;   // "nan" is a text
  }
}

namespace ENG
{
  int CompareCells(std::string_view a, std::string_view b)
  {
    const auto numberA = ToNumber(a), numberB = ToNumber(b);
    if (numberA && numberB)
      return (*numberA > *numberB) - (*numberA < *numberB);
    if (numberA || numberB)
      return numberA ? -1 : 1;
    const int order = a.compare(b);
    return (order > 0) - (order < 0);
  }

  Table::Table(const std::string& name, const Vector2& size)
    : Widget(name, size), m_text{""}
  { }

  // | ====================================================== |
  // | Widget hooks                                           |
  // | ====================================================== |
  void Table::OnPointerWidget(const Vector2& mouse)
  {
    m_mouse = mouse;
    if (!IsHover())
      return;

    // Check the hit first, then take the click (like Button).
    if (const auto row = RowAt(mouse); row && m_selectable)
    {
      if (!PollEvent::Get().ConsumeMouseButtonPress(SDL_BUTTON_LEFT))
        return;
      const uint64_t id = m_rows[*row].m_id;   // the callback may change the rows
      m_selected        = id;
      if (m_onSelect)
        m_onSelect(id);
      return;
    }

    const Rectangle header = GetRowRect(0);
    if (!m_sortable || mouse.y >= header.y + header.h)
      return;
    for (std::size_t c = 0; c + 1 < m_edges.size(); ++c)
    {
      if (mouse.x < m_edges[c] || mouse.x >= m_edges[c + 1])
        continue;
      if (PollEvent::Get().ConsumeMouseButtonPress(SDL_BUTTON_LEFT))
        SortBy(c, m_sortColumn == c && !m_sortDescending);
      return;
    }
  }

  void Table::OnLayoutChanged(void)
  {
    const Rectangle rect  = GetRect();
    float           total = 0.0f;
    for (const TableColumn& column : m_columns)
      total += std::max(column.m_width, 0.0f);
    m_edges.assign(1, rect.x);
    for (const TableColumn& column : m_columns)
      m_edges.push_back(m_edges.back() + (total > 0.0f ? rect.w * std::max(column.m_width, 0.0f) / total : 0.0f));

    m_placed.clear();
    const Font* font = m_text.GetFont();
    if (!font)
      return;
    const std::size_t rows = std::min(m_rows.size(), GetVisibleRows());
    m_placed.resize(rows + 1);
    for (std::size_t c = 0; c < m_columns.size(); ++c)
    {
      m_placed[0].push_back(Place(font, GetTitle(c), c));
      for (std::size_t r = 0; r < rows; ++r)
      {
        const auto& cells = m_rows[r].m_cells;
        m_placed[r + 1].push_back(Place(font, c < cells.size() ? cells[c].m_text : std::string(), c));
      }
    }
  }

  void Table::DrawContent(Batch& b) const
  {
    (void)b;
    const Rectangle header = GetRowRect(0);
    Drawer::DrawRectangle(header, StateTint(m_headerBackground));

    const std::size_t rows  = std::min(m_rows.size(), GetVisibleRows());
    const auto        hover = IsHover() && m_selectable && m_mouse ? RowAt(*m_mouse) : std::nullopt;
    for (std::size_t r = 0; r < rows; ++r)
    {
      const Rectangle rect = GetRowRect(r + 1);
      if (r % 2 == 1)
        Drawer::DrawRectangle(rect, StateTint(m_stripe));
      if (m_selected == m_rows[r].m_id)
        Drawer::DrawRectangle(rect, StateTint(m_selectedColor));
      else if (hover == r)
        Drawer::DrawRectangle(rect, StateTint(m_hoverColor));
      const auto& cells = m_rows[r].m_cells;
      for (std::size_t c = 0; c < cells.size() && c + 1 < m_edges.size(); ++c)
      {
        if (cells[c].m_fill)
          Drawer::DrawRectangle(Rectangle{m_edges[c], rect.y, m_edges[c + 1] - m_edges[c], rect.h}, StateTint(*cells[c].m_fill));
      }
    }

    for (std::size_t line = 0; line <= rows && m_rowLine.m_a > 0.0f; ++line)
    {
      const Rectangle rect = GetRowRect(line);
      Drawer::DrawRectangle(Rectangle{rect.x, rect.y + rect.h - GRID_LINE, rect.w, GRID_LINE}, StateTint(m_rowLine));
    }
    for (std::size_t c = 1; c + 1 < m_edges.size() && m_columnLine.m_a > 0.0f; ++c)
    {
      const float height = m_rowHeight * static_cast<float>(rows + 1);
      Drawer::DrawRectangle(Rectangle{m_edges[c] - GRID_LINE * 0.5f, header.y, GRID_LINE, height}, StateTint(m_columnLine));
    }

    const Font* font = m_text.GetFont();
    if (!font)
      return;
    const float size = m_text.GetFontSize();
    for (std::size_t line = 0; line < m_placed.size(); ++line)
    {
      const Rectangle rect     = GetRowRect(line);
      const float     baseline = TextAPI::GetCenteredBaseline(rect.y + rect.h * 0.5f, "", size);
      for (std::size_t c = 0; c < m_placed[line].size(); ++c)
      {
        const PlacedText& text = m_placed[line][c];
        if (text.m_text.empty())
          continue;
        Color color = line == 0 ? m_headerText : m_textColor;
        if (line > 0 && m_rows[line - 1].m_cells[c].m_color)
          color = *m_rows[line - 1].m_cells[c].m_color;
        TextAPI::Get().DrawTextEx(*font, {text.m_x, baseline}, text.m_text, size, StateTint(color));
      }
    }
  }

  // | ====================================================== |
  // | Own methods                                            |
  // | ====================================================== |
  std::optional<TooltipTarget> Table::FindTooltip(const Vector2& point) const
  {
    const Rectangle header = GetRowRect(0);
    for (std::size_t c = 0; c < m_columns.size() && c + 1 < m_edges.size() && point.y >= header.y && point.y < header.y + header.h; ++c)
    {
      if (point.x < m_edges[c] || point.x >= m_edges[c + 1] || m_columns[c].m_tooltip.empty())
        continue;
      return TooltipTarget{this, {m_edges[c], header.y, m_edges[c + 1] - m_edges[c], header.h}, m_columns[c].m_tooltip};
    }
    if (const auto row = RowAt(point); row && !m_rows[*row].m_tooltip.empty())
      return TooltipTarget{this, GetRowRect(*row + 1), m_rows[*row].m_tooltip};
    return Widget::FindTooltip(point);
  }

  Rectangle Table::GetRowRect(std::size_t place) const
  {
    const Rectangle rect = GetRect();
    return {rect.x, rect.y + m_rowHeight * static_cast<float>(place), rect.w, std::min(m_rowHeight, rect.h)};
  }

  std::size_t Table::GetVisibleRows(void) const
  {
    // The small margin: 330 / 30 must be 11 rows, not 10.999.
    const float rows = GetSize().y / m_rowHeight - 1.0f + 0.001f;
    return rows > 0.0f ? static_cast<std::size_t>(rows) : 0;
  }

  std::optional<std::size_t> Table::RowAt(const Vector2& point) const
  {
    const Rectangle rect = GetRect();
    const float     y    = point.y - rect.y - m_rowHeight;
    if (point.x < rect.x || point.x >= rect.x + rect.w || y < 0.0f)
      return std::nullopt;
    const auto row = static_cast<std::size_t>(y / m_rowHeight);
    return row < std::min(m_rows.size(), GetVisibleRows()) ? std::optional(row) : std::nullopt;
  }

  Table::PlacedText Table::Place(const Font* font, const std::string& text, std::size_t column) const
  {
    TextAPI&    api   = TextAPI::Get();
    const float size  = m_text.GetFontSize();
    const float left  = m_edges[column] + PADDING;
    const float space = m_edges[column + 1] - PADDING - left;

    PlacedText placed{text, left};
    float      width = text.empty() ? 0.0f : api.GetMeasureTextEx(font, text, size).x;
    if (width > space)
    {
      // Whole characters off the end until it fits with the dots.
      std::string shown = text;
      do
      {
        shown.resize(Utf8::Prev(shown, shown.size()));
        placed.m_text = shown + "...";
        width         = api.GetMeasureTextEx(font, placed.m_text, size).x;
      } while (width > space && !shown.empty());
      if (width > space)
        placed.m_text.clear();   // not even the dots fit
    }
    const TableColumn& c = m_columns[column];
    if (c.m_align == ColumnAlign::Center)
      placed.m_x += (space - width) * 0.5f;
    else if (c.m_align == ColumnAlign::Right)
      placed.m_x += space - width;
    return placed;
  }

  std::string Table::GetTitle(std::size_t column) const
  {
    // Characters every font of the engine has (32..255): no arrows.
    if (m_sortColumn != column)
      return m_columns[column].m_title;
    return m_columns[column].m_title + (m_sortDescending ? " -" : " +");
  }

  void Table::SetColumns(std::vector<TableColumn> columns)
  {
    m_columns = std::move(columns);
    if (m_sortColumn && *m_sortColumn >= m_columns.size())
      SortBy(std::nullopt);
    MarkLayoutDirty();
  }

  void Table::SetRows(std::vector<TableRow> rows)
  {
    m_rows = std::move(rows);
    m_given.clear();
    ApplySort();
    MarkLayoutDirty();
  }

  void Table::SortBy(std::optional<std::size_t> column, bool descending)
  {
    if (column && *column >= m_columns.size())
      column.reset();
    if (!m_given.empty())
      m_rows = std::exchange(m_given, {});   // from the order of the game, not from the last one
    m_sortColumn     = column;
    m_sortDescending = column && descending;
    ApplySort();
    MarkLayoutDirty();
  }

  void Table::ApplySort(void)
  {
    if (!m_sortColumn)
      return;
    m_given = m_rows;
    const auto text = [c = *m_sortColumn](const TableRow& row)
    { return c < row.m_cells.size() ? std::string_view(row.m_cells[c].m_text) : std::string_view(); };
    std::stable_sort(m_rows.begin(), m_rows.end(),
                     [&](const TableRow& a, const TableRow& b)
                     {
                       const int order = CompareCells(text(a), text(b));
                       return m_sortDescending ? order > 0 : order < 0;
                     });
  }

  void Table::SetFont(Font& font)
  {
    m_text.SetFont(font.GetName());
    MarkLayoutDirty();
  }

  void Table::SetFontSize(float size)
  {
    m_text.SetFontSize(size);
    MarkLayoutDirty();
  }

  void Table::SetRowHeight(float height)
  {
    m_rowHeight = std::max(height, 1.0f);
    MarkLayoutDirty();
  }

  void Table::SetHeaderColors(const Color& text, const Color& background)
  {
    m_headerText       = text;
    m_headerBackground = background;
  }

  void Table::SetGridColors(const Color& rows, const Color& columns)
  {
    m_rowLine    = rows;
    m_columnLine = columns;
  }
}
