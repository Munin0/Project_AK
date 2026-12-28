// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/GUI/Button.hpp"
#include "Engine/GUI/Panel.hpp"
#include "Engine/GUI/Table.hpp"
#include "Engine/GUI/Tooltip.hpp"
#include "Engine/Object/ObjectPool.hpp"
#include "Engine/Render/Layers.hpp"
// | -------------------------------
#include <memory>
#include <optional>
#include <string>
#include <utility>
// | -------------------------------

using namespace ENG;

namespace
{
  const Rectangle VIEW{0.0f, 0.0f, 1920.0f, 1080.0f};

  /// Panel at (100, 100) of 200x100 with a button in its corner (100x40) and room on its right.
  struct Screen
  {
    ObjectPool m_pool;
    Panel*     m_panel  = nullptr;
    Button*    m_button = nullptr;

    Screen()
    {
      auto panel = std::make_unique<Panel>("panel", Vector2{200.0f, 100.0f});
      panel->SetPosition({100.0f, 100.0f});
      m_button = panel->AddChild(std::make_unique<Button>("button", Vector2{100.0f, 40.0f}));
      m_panel  = static_cast<Panel*>(m_pool.Get(m_pool.Add(std::move(panel))));
      m_pool.PushObjects();
      m_panel->Update(0.0f);   // places the button
    }

    std::string At(const Vector2& point)
    {
      const auto target = FindTooltip(m_pool, point);
      return target ? target->m_text : "";
    }
  };
}

TEST_CASE("Tooltip: the text of the top widget under the mouse, or the one of its panel")
{
  Screen screen;
  CHECK(screen.At({110.0f, 110.0f}).empty());
  screen.m_panel->SetTooltip("panel");
  CHECK(screen.At({110.0f, 110.0f}) == "panel");   // the button has none
  screen.m_button->SetTooltip("button");
  CHECK(screen.At({110.0f, 110.0f}) == "button");
  CHECK(screen.At({250.0f, 110.0f}) == "panel");
  CHECK(screen.At({50.0f, 110.0f}).empty());

  screen.m_button->SetEnabled(false);
  CHECK(screen.At({110.0f, 110.0f}) == "button");   // why it cannot be pressed
  screen.m_button->SetVisible(false);
  CHECK(screen.At({110.0f, 110.0f}) == "panel");
  screen.m_panel->SetVisible(false);
  CHECK(screen.At({110.0f, 110.0f}).empty());
}

TEST_CASE("Tooltip: what is under a dialog has no help, but a text that lets the pointer through hides nothing")
{
  Screen screen;
  screen.m_button->SetTooltip("button");
  auto over = std::make_unique<Panel>("over", Vector2{400.0f, 400.0f});
  over->SetLayer(LAYER_UI + 10);
  over->SetBlocksPointer(false);
  auto* above = static_cast<Panel*>(screen.m_pool.Get(screen.m_pool.Add(std::move(over))));
  screen.m_pool.PushObjects();
  CHECK(screen.At({110.0f, 110.0f}) == "button");
  above->SetBlocksPointer(true);
  CHECK(screen.At({110.0f, 110.0f}).empty());
}

TEST_CASE("Tooltip: each column and each row of a table has its own")
{
  Table table("table", {300.0f, 150.0f});
  table.SetColumns({{"Pos"}, {"Name", 100.0f, ColumnAlign::Left, "who"}, {"Points"}});
  table.SetTooltip("table");
  table.Update(0.0f);
  REQUIRE(table.FindTooltip({150.0f, 10.0f}));
  CHECK(table.FindTooltip({150.0f, 10.0f})->m_text == "who");
  CHECK(table.FindTooltip({150.0f, 10.0f})->m_area.x == doctest::Approx(100.0f));
  CHECK(table.FindTooltip({50.0f, 10.0f})->m_text == "table");
  CHECK(table.FindTooltip({150.0f, 50.0f})->m_text == "table");
  CHECK_FALSE(table.FindTooltip({150.0f, 200.0f}));

  table.SetRows({{0, {"1"}}, {1, {"2"}, "second"}});
  constexpr float row = 30.0f;
  table.SetRowHeight(row);
  CHECK(table.FindTooltip({150.0f, row * 1.5f})->m_text == "table");
  CHECK(table.FindTooltip({150.0f, row * 2.5f})->m_text == "second");
}

TEST_CASE("Tooltip: it opens after a while over the same widget, and a click closes it")
{
  Button  first("first", {100.0f, 40.0f}), second("second", {100.0f, 40.0f});
  Tooltip tooltip("tooltip");
  second.SetPosition({200.0f, 0.0f});
  first.SetTooltip("one");
  second.SetTooltip("two");
  const auto over = [&](const Widget& widget, const Vector2& mouse, float dt, bool press = false)
  {
    tooltip.Step(widget.FindTooltip(mouse), mouse, press, VIEW, dt);
    return tooltip.GetShownText();
  };
  const Vector2 at{10.0f, 10.0f}, there{210.0f, 10.0f};
  CHECK_FALSE(tooltip.IsVisible());
  CHECK(over(first, at, 0.6f).empty());
  CHECK(over(second, there, 0.6f).empty());           // another one: from zero
  CHECK(over(first, at, 0.6f).empty());
  CHECK(over(first, {40.0f, 20.0f}, 0.6f) == "one");  // moving inside it counts
  CHECK(tooltip.IsVisible());
  CHECK(over(first, at, 0.1f) == "one");              // still on the same widget
  first.SetTooltip("uno");
  CHECK(over(first, at, 0.1f) == "uno");

  CHECK(over(second, there, 0.6f).empty());
  CHECK(over(second, there, 0.6f) == "two");
  CHECK(over(second, there, 0.1f, true).empty());
  CHECK(over(second, there, 5.0f).empty());           // the player already knows what it does
  CHECK(over(first, at, 1.0f) == "uno");
  tooltip.Step(std::nullopt, {500.0f, 500.0f}, false, VIEW, 0.1f);
  CHECK_FALSE(tooltip.IsVisible());
  tooltip.SetDelay(0.2f);
  CHECK(over(second, there, 0.2f) == "two");
}

TEST_CASE("Tooltip: it always fits in the window")
{
  const Vector2 size{300.0f, 80.0f};
  CHECK(Tooltip::Place({500.0f, 500.0f}, size, VIEW).x == 500.0f);
  CHECK(Tooltip::Place({500.0f, 500.0f}, size, VIEW).y > 500.0f);
  for (const Vector2& mouse : {Vector2{0.0f, 0.0f}, Vector2{1919.0f, 0.0f}, Vector2{0.0f, 1079.0f}, Vector2{1919.0f, 1079.0f}})
  {
    const Vector2 place = Tooltip::Place(mouse, size, VIEW);
    CHECK(place.x >= 0.0f);
    CHECK(place.y >= 0.0f);
    CHECK(place.x + size.x <= 1920.0f);
    CHECK(place.y + size.y <= 1080.0f);
    CHECK((mouse.y < place.y || mouse.y > place.y + size.y));   // never under the cursor
  }
}
