// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/GUI/Table.hpp"
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include "SDL3/SDL.h"
// | -------------------------------
#include <optional>
#include <vector>
// | -------------------------------

using namespace ENG;

namespace
{
  // 3 columns of 100 and rows of 30: the header and 4 rows fit.
  struct TestedTable : Table
  {
    TestedTable() : Table("table", {300.0f, 150.0f})
    {
      SetPosition({10.0f, 20.0f});
      SetColumns({{"Pos"}, {"Name"}, {"Points"}});
      SetRows({{5, {"2", "Bob", "9"}}, {7, {"1", "Ann", "10"}}, {3, {"3", "Cid", "-"}}});
    }
  };

  std::vector<uint64_t> Ids(const Table& table)
  {
    std::vector<uint64_t> ids;
    for (const TableRow& row : table.GetRows())
      ids.push_back(row.m_id);
    return ids;
  }

  void Click(Table& table, const Vector2& point)
  {
    for (bool down : {true, false})
    {
      SDL_Event e{};
      e.type          = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
      e.button.button = SDL_BUTTON_LEFT;
      e.button.down   = down;
      e.button.clicks = 1;
      SDL_PushEvent(&e);
      PollEvent::Get().ResetPollEvent();
      PollEvent::Get().ProcessPollEvents();
      table.OnPointer(point, false);
    }
  }
}

TEST_CASE("Table: numbers are compared as numbers, and go before the texts")
{
  CHECK(CompareCells("9", "10") < 0);
  CHECK(CompareCells("+1.5", "-2") > 0);
  CHECK(CompareCells("3", "3.0") == 0);
  CHECK(CompareCells("Ann", "Bob") < 0);
  CHECK(CompareCells("9", "Ann") < 0);
  CHECK(CompareCells("Ann", "9") > 0);
  CHECK(CompareCells("1:23.4", "1:9.0") < 0);   // not a number: byte by byte
  CHECK(CompareCells("nan", "nan") == 0);
  CHECK(CompareCells("", "") == 0);
}

TEST_CASE("Table: sorting keeps the order of the game to go back to it")
{
  TestedTable table;
  CHECK(Ids(table) == std::vector<uint64_t>{5, 7, 3});
  table.SortBy(0);
  CHECK(Ids(table) == std::vector<uint64_t>{7, 5, 3});
  table.SortBy(2, true);
  CHECK(Ids(table) == std::vector<uint64_t>{3, 7, 5});
  // New rows come in the current order.
  table.SetRows({{1, {"1", "A", "5"}}, {2, {"2", "B", "8"}}, {4, {"3"}}});
  CHECK(Ids(table) == std::vector<uint64_t>{4, 2, 1});
  table.SortBy(std::nullopt);
  CHECK(Ids(table) == std::vector<uint64_t>{1, 2, 4});
  table.SortBy(99);
  CHECK_FALSE(table.GetSortColumn().has_value());
}

TEST_CASE("Table: which row is under a point")
{
  TestedTable table;
  CHECK(table.GetVisibleRows() == 4);
  CHECK_FALSE(table.RowAt({50.0f, 25.0f}).has_value());   // the header
  CHECK(table.RowAt({50.0f, 51.0f}) == 0u);
  CHECK(table.RowAt({50.0f, 125.0f}) == 2u);
  CHECK_FALSE(table.RowAt({50.0f, 145.0f}).has_value());   // it fits, but there is no row
  CHECK_FALSE(table.RowAt({5.0f, 51.0f}).has_value());
  CHECK_FALSE(table.RowAt({311.0f, 51.0f}).has_value());
  table.SetSize({300.0f, 70.0f});
  CHECK(table.GetVisibleRows() == 1);
  CHECK_FALSE(table.RowAt({50.0f, 81.0f}).has_value());   // this one is not drawn
  table.SetSize({300.0f, 10.0f});
  CHECK(table.GetVisibleRows() == 0);
}

TEST_CASE("Table: a click selects a row, and the selection follows it")
{
  SDL_Init(SDL_INIT_EVENTS);
  TestedTable table;
  int   calls = 0;
  table.SetOnSelect([&](uint64_t) { ++calls; });
  Click(table, {50.0f, 51.0f});
  CHECK_FALSE(table.GetSelected().has_value());   // not selectable by default

  table.SetSelectable(true);
  Click(table, {50.0f, 51.0f});
  CHECK(table.GetSelected() == 5u);
  CHECK(calls == 1);
  table.SortBy(0);
  CHECK(table.GetSelected() == 5u);
  Click(table, {50.0f, 51.0f});
  CHECK(table.GetSelected() == 7u);
  Click(table, {50.0f, 145.0f});
  CHECK(table.GetSelected() == 7u);   // empty area
  CHECK(calls == 2);

  // The callback may change the rows.
  table.SetOnSelect([&](uint64_t) { table.SetRows({}); });
  Click(table, {50.0f, 51.0f});
  CHECK(table.GetRows().empty());
}

TEST_CASE("Table: a click on a header sorts by it, another one reverses it")
{
  SDL_Init(SDL_INIT_EVENTS);
  TestedTable table;
  Click(table, {50.0f, 25.0f});
  CHECK_FALSE(table.GetSortColumn().has_value());   // not sortable by default
  table.SetSortable(true);
  Click(table, {50.0f, 25.0f});
  CHECK(table.GetSortColumn() == 0u);
  CHECK(Ids(table) == std::vector<uint64_t>{7, 5, 3});
  Click(table, {50.0f, 25.0f});
  CHECK(table.IsSortDescending());
  CHECK(Ids(table) == std::vector<uint64_t>{3, 5, 7});
  Click(table, {250.0f, 25.0f});
  CHECK(table.GetSortColumn() == 2u);
  CHECK_FALSE(table.IsSortDescending());
}
