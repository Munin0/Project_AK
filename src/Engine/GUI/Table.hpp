// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Component/Component.hpp"
#include "Engine/GUI/Widget.hpp"
#include "Engine/Render/Batching/Batch.hpp"
#include "Engine/Render/Color/Color.hpp"
#include "Engine/Text/Font/Font.hpp"
#include "Engine/Utils/RawGeometry.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// | -------------------------------

namespace ENG
{
  /// @brief Where the text goes inside the cells of a column.
  enum class ColumnAlign { Left, Center, Right };

  struct TableColumn
  {
    std::string m_title;                       ///< Text of the header.
    float       m_width = 100.0f;              ///< Share of the table: the columns are scaled to fill it.
    ColumnAlign m_align = ColumnAlign::Left;
    std::string m_tooltip = {};                ///< Help of the header (see Widget::SetTooltip()).
  };

  struct TableCell
  {
    // Not explicit: a row can be written {id, {"1", "Name"}}.
    TableCell(const char* text) : m_text(text) {}
    TableCell(std::string text) : m_text(std::move(text)) {}
    TableCell(std::string text, const Color& color) : m_text(std::move(text)), m_color(color) {}

    std::string          m_text;
    std::optional<Color> m_color;   ///< Color of the text; without it, the one of the table.
    std::optional<Color> m_fill;    ///< Background of the cell.
  };

  struct TableRow
  {
    uint64_t               m_id = 0;   ///< Chosen by the game: the selection follows it when the rows move.
    std::vector<TableCell> m_cells;    ///< In column order; the ones missing are empty.
    std::string            m_tooltip = {};   ///< Help of the row (see Widget::SetTooltip()).
  };

  /**
   * @brief Order of two texts of a column: < 0, 0 or > 0.
   *
   * Two numbers ("9", "-2.5", "+10") are compared as numbers and go before any text; two texts,
   * byte by byte (so an accented letter goes after the z).
   */
  int CompareCells(std::string_view a, std::string_view b);

  /**
   * @brief UI table: a header and rows of text, with an optional selected row.
   *
   * The game gives all the rows with SetRows() whenever they change (it may be every frame, for
   * a live ranking). The selection is kept by TableRow::m_id, so it follows its row. With
   * SetSortable(true), a click on a header sorts by that column and another one reverses it.
   *
   * It does not scroll: rows that do not fit below are not drawn, nor clicked. A text wider
   * than its cell is cut with "...". The background, outline and size come from Widget.
   *
   * @code
   * auto table = std::make_unique<ENG::Table>("ranking", ENG::Vector2{400.0f, 600.0f});
   * table->SetFont(*font);
   * table->SetColumns({{"Pos", 1.0f, ENG::ColumnAlign::Right}, {"Name", 4.0f}});
   * table->SetRows({{7, {"1", "Ann"}}, {3, {"2", "Bob"}}});
   * table->SetOnSelect([](uint64_t id) { ... });
   * @endcode
   */
  class Table : public Widget
  {
    public:
      using SelectCallback = std::function<void(uint64_t id)>;

      /**
       * @param[in] name Name of the table.
       * @param[in] size Size: { width, height }, header included.
       */
      Table(const std::string& name, const Vector2& size);

      /// @name Content
      /// @{
      void SetColumns(std::vector<TableColumn> columns);
      void SetRows(std::vector<TableRow> rows);

      /// @brief The rows in the order they are shown.
      const std::vector<TableRow>& GetRows(void) const { return m_rows; }

      /// @brief Rows that fit in the current size.
      std::size_t GetVisibleRows(void) const;
      /// @}

      /// @name Selection
      /// @{

      /// @brief Whether a click on a row selects it. Off by default.
      void SetSelectable(bool selectable) { m_selectable = selectable; }

      /// @brief Selects by ID (std::nullopt = none). Does not call the callback.
      void SetSelected(std::optional<uint64_t> id) { m_selected = id; }

      /// @brief ID of the selected row. It stays even if the row is not there now.
      std::optional<uint64_t> GetSelected(void) const { return m_selected; }

      /// @brief Called when the player clicks a row, also the one already selected.
      void SetOnSelect(SelectCallback callback) { m_onSelect = std::move(callback); }
      /// @}

      /// @name Order
      /// @{

      /// @brief Whether a click on a header sorts by its column. Off by default.
      void SetSortable(bool sortable) { m_sortable = sortable; }

      /// @brief Sorts by a column (see CompareCells()), also the rows given from now on.
      ///        std::nullopt = the order of SetRows().
      void SortBy(std::optional<std::size_t> column, bool descending = false);

      std::optional<std::size_t> GetSortColumn(void) const { return m_sortColumn; }
      bool                       IsSortDescending(void) const { return m_sortDescending; }
      /// @}

      /// @name Look
      /// @{
      void SetFont(Font& font);
      void SetFontSize(float size);
      /// @brief Height of each row and of the header. 30 by default.
      void SetRowHeight(float height);
      void SetTextColor(const Color& color) { m_textColor = color; }
      void SetHeaderColors(const Color& text, const Color& background);
      /// @brief Drawn over every second row; a transparent color works.
      void SetStripeColor(const Color& color) { m_stripe = color; }
      void SetHoverColor(const Color& color) { m_hoverColor = color; }
      /// @brief Lines under each row and between the columns, down to the last row. Transparent (none) by default.
      void SetGridColors(const Color& rows, const Color& columns);
      void SetSelectedColor(const Color& color) { m_selectedColor = color; }
      /// @}

      /// @brief Row (its position in GetRows()) at a height of the screen, if there is one.
      std::optional<std::size_t> RowAt(const Vector2& point) const;

      /// @brief The help of a header (TableColumn) or of a row (TableRow); the one of the table in the rest.
      std::optional<TooltipTarget> FindTooltip(const Vector2& point) const override;

    protected:
      void OnPointerWidget(const Vector2& mouse) override;
      void DrawContent(Batch& b) const override;
      void OnLayoutChanged(void) override;

    private:
      /// @brief A text ready to draw: cut to its cell and placed in it.
      struct PlacedText
      {
        std::string m_text;
        float       m_x = 0.0f;
      };

      void       ApplySort(void);
      Rectangle  GetRowRect(std::size_t place) const;   ///< 0 = the header, 1 = the first row...
      PlacedText Place(const Font* font, const std::string& text, std::size_t column) const;
      std::string GetTitle(std::size_t column) const;   ///< With the mark of the order.

      std::vector<TableColumn> m_columns;
      std::vector<TableRow>    m_rows;       ///< As shown.
      std::vector<TableRow>    m_given;      ///< As given by SetRows(); empty while there is no order.
      std::vector<float>       m_edges;      ///< x of each column, plus the end of the last one.
      std::vector<std::vector<PlacedText>> m_placed;   ///< The header, then the rows that fit.

      IText                      m_text;     ///< Font and size.
      float                      m_rowHeight = 30.0f;
      Color                      m_textColor       = Color::Black;
      Color                      m_headerText      = Color::White;
      Color                      m_headerBackground = Color(0.25f, 0.25f, 0.25f);
      Color                      m_stripe          = Color(0.0f, 0.0f, 0.0f, 0.05f);
      Color                      m_hoverColor      = Color(0.0f, 0.0f, 0.0f, 0.10f);
      Color                      m_selectedColor   = Color(0.2f, 0.5f, 1.0f, 0.35f);
      Color                      m_rowLine         = Color(0.0f, 0.0f, 0.0f, 0.0f);
      Color                      m_columnLine      = Color(0.0f, 0.0f, 0.0f, 0.0f);
      SelectCallback             m_onSelect;
      std::optional<uint64_t>    m_selected;
      std::optional<std::size_t> m_sortColumn;
      std::optional<Vector2>     m_mouse;    ///< Last position of the mouse; only used while IsHover().
      bool                       m_sortDescending = false;
      bool                       m_selectable     = false;
      bool                       m_sortable       = false;
  };
}
