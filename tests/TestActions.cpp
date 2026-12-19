// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Inputs/ActionPrefab.hpp"
#include "Engine/Inputs/InputActions.hpp"
#include "Engine/Inputs/PollEvent.hpp"
// | -------------------------------
#include "SDL3/SDL.h"
// | -------------------------------
#include <filesystem>
#include <fstream>
#include <string>
// | -------------------------------

using namespace ENG;

namespace
{
  /// @brief Queues a synthetic key event (no window needed, only SDL's event subsystem).
  void Key(SDL_Scancode k, bool down)
  {
    SDL_Event e{};
    e.type        = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    e.key.scancode = k;
    e.key.down    = down;
    SDL_PushEvent(&e);
  }

  void Mouse(int button, bool down)
  {
    SDL_Event e{};
    e.type          = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    e.button.button = static_cast<Uint8>(button);
    e.button.down   = down;
    e.button.clicks = 1;
    SDL_PushEvent(&e);
  }

  /// @brief One engine frame of input: poll, then InputActions::Update.
  void Frame(InputActions& a)
  {
    PollEvent::Get().ResetPollEvent();
    PollEvent::Get().ProcessPollEvents();
    a.Update();
  }

  /// @brief Releases everything and clears the frame state between tests.
  struct SdlEvents
  {
    SdlEvents()  { REQUIRE(SDL_Init(SDL_INIT_EVENTS)); }
    ~SdlEvents() { PollEvent::Get().ResetPollEvent(); PollEvent::Get().ProcessPollEvents(); PollEvent::Get().ResetPollEvent(); SDL_QuitSubSystem(SDL_INIT_EVENTS); }
  };

  std::filesystem::path TempFile(const std::string& name, const std::string& text = "")
  {
    const auto dir = std::filesystem::temp_directory_path() / "ak_tests";
    std::filesystem::create_directories(dir);
    const auto path = dir / name;
    if (!text.empty())
      std::ofstream(path) << text;
    return path;
  }

  InputBinding K(SDL_Scancode k) { return InputBinding::Key(k); }
}

TEST_CASE("InputActions: press, down, release and axis")
{
  SdlEvents sdl;
  InputActions a;
  a.Define("jump", {K(SDL_SCANCODE_SPACE), K(SDL_SCANCODE_W)});
  a.Define("left", {K(SDL_SCANCODE_A)});
  a.Define("right", {K(SDL_SCANCODE_D)});
  a.Define("fire", {InputBinding::Mouse(SDL_BUTTON_LEFT)});

  Key(SDL_SCANCODE_W, true);
  Frame(a);
  CHECK(a.IsPress("jump"));
  CHECK(a.IsDown("jump"));
  Frame(a);
  CHECK_FALSE(a.IsPress("jump"));
  CHECK(a.IsDown("jump"));

  Key(SDL_SCANCODE_SPACE, true);
  Key(SDL_SCANCODE_W, false);
  Frame(a);
  CHECK_FALSE(a.IsRelease("jump"));   // the other key is still down
  Key(SDL_SCANCODE_SPACE, false);
  Frame(a);
  CHECK(a.IsRelease("jump"));

  Key(SDL_SCANCODE_D, true);
  Frame(a);
  CHECK(a.GetAxis("left", "right") == 1.0f);
  Key(SDL_SCANCODE_A, true);
  Frame(a);
  CHECK(a.GetAxis("left", "right") == 0.0f);
  Key(SDL_SCANCODE_A, false);
  Key(SDL_SCANCODE_D, false);
  Frame(a);

  Mouse(SDL_BUTTON_LEFT, true);
  Frame(a);
  CHECK(a.IsPress("fire"));
  Mouse(SDL_BUTTON_LEFT, false);
  Frame(a);

  CHECK_FALSE(a.IsPress("unknown_action"));   // logged once, false
}

TEST_CASE("InputActions: rebinding takes the next key and blocks the game meanwhile")
{
  SdlEvents sdl;
  InputActions a;
  a.Define("jump", {K(SDL_SCANCODE_SPACE), K(SDL_SCANCODE_W)});
  a.Define("left", {K(SDL_SCANCODE_A)});

  REQUIRE(a.StartRebind("jump", 0));
  Frame(a);
  CHECK(a.IsRebinding());   // nothing pressed yet

  Key(SDL_SCANCODE_K, true);
  PollEvent::Get().ResetPollEvent();
  PollEvent::Get().ProcessPollEvents();
  CHECK_FALSE(a.IsPress("jump"));   // the game does not see it
  a.Update();
  CHECK_FALSE(a.IsRebinding());
  CHECK(a.IsCapturing());           // still blocked in the frame it ends
  CHECK(a.GetBindings("jump")[0] == K(SDL_SCANCODE_K));
  CHECK(a.GetBindings("jump")[1] == K(SDL_SCANCODE_W));
  CHECK(a.IsDirty());
  Key(SDL_SCANCODE_K, false);
  Frame(a);
  CHECK_FALSE(a.IsCapturing());

  SUBCASE("Escape cancels")
  {
    a.StartRebind("left", 0);
    Key(SDL_SCANCODE_ESCAPE, true);
    Frame(a);
    CHECK_FALSE(a.IsRebinding());
    CHECK(a.GetBindings("left")[0] == K(SDL_SCANCODE_A));
    Key(SDL_SCANCODE_ESCAPE, false);
    Frame(a);
  }
  SUBCASE("a consumed click is ignored, the next button is taken")
  {
    a.StartRebind("left", 1);
    Mouse(SDL_BUTTON_RIGHT, true);
    PollEvent::Get().ResetPollEvent();
    PollEvent::Get().ProcessPollEvents();
    PollEvent::Get().ConsumeMouseButtonPress(SDL_BUTTON_RIGHT);
    a.Update();
    CHECK(a.IsRebinding());
    Mouse(SDL_BUTTON_RIGHT, false);
    Frame(a);
    Mouse(SDL_BUTTON_X1, true);
    Frame(a);
    CHECK_FALSE(a.IsRebinding());
    REQUIRE(a.GetBindings("left").size() == 2);
    CHECK(a.GetBindings("left")[1] == InputBinding::Mouse(SDL_BUTTON_X1));
    Mouse(SDL_BUTTON_X1, false);
    Frame(a);
  }
}

TEST_CASE("InputBinding: text form round trip")
{
  for (const InputBinding b : {K(SDL_SCANCODE_SPACE), K(SDL_SCANCODE_LEFT), InputBinding::Mouse(SDL_BUTTON_RIGHT)})
  {
    const auto back = InputBinding::FromString(b.ToString());
    REQUIRE(back);
    CHECK(*back == b);
  }
  CHECK(K(SDL_SCANCODE_SPACE).ToString() == "Key:Space");
  CHECK(InputBinding::Mouse(SDL_BUTTON_LEFT).ToString() == "Mouse:Left");
  CHECK_FALSE(InputBinding::FromString("Key:NoSuchKey"));
  CHECK_FALSE(InputBinding::FromString("garbage"));
}

TEST_CASE("InputActions: player bindings are saved and loaded over the defaults")
{
  const auto path = TempFile("input.json");
  InputActions a;
  a.Define("jump", {K(SDL_SCANCODE_SPACE)});
  a.Define("left", {K(SDL_SCANCODE_A)});
  a.Bind("jump", 0, K(SDL_SCANCODE_K));
  a.Bind("left", 1, InputBinding::Mouse(SDL_BUTTON_X1));
  REQUIRE(a.Save(path));
  CHECK_FALSE(a.IsDirty());

  InputActions b;
  b.Define("jump", {K(SDL_SCANCODE_SPACE)});
  b.Define("left", {K(SDL_SCANCODE_A)});
  REQUIRE(b.Load(path));
  CHECK(b.GetBindings("jump")[0] == K(SDL_SCANCODE_K));
  CHECK(b.GetBindings("left")[1] == InputBinding::Mouse(SDL_BUTTON_X1));
  b.ResetToDefaults();
  CHECK(b.GetBindings("jump")[0] == K(SDL_SCANCODE_SPACE));
  CHECK_FALSE(b.Load(TempFile("missing_input.json")));
}

TEST_CASE("InputActions: the developer's actions.json goes over the prefab")
{
  InputActions a;
  ApplyActionPrefab(a);
  const auto path = TempFile("actions_ok.json", R"({"version":1,"actions":[
    {"name":"interact","label":"Interactuar","keys":["Key:F"]},
    {"name":"inventory","label":"Inventario","keys":["Key:E"]},
    {"name":"jump","keys":["Key:Space","Key:W"]},
    {"name":"fullscreen","keys":["Key:F10"]},
    {"name":"pause","keys":["Key:Fx"]},
    {"name":"cancel","keys":[]},
    {"name":"confirm","rebindable":true}]})");
  REQUIRE(a.LoadDefinitions(path));

  CHECK(a.GetBindings("interact")[0] == K(SDL_SCANCODE_F));
  CHECK(a.GetLabel("interact") == "Interactuar");
  CHECK(a.GetBindings("inventory")[0] == K(SDL_SCANCODE_E));   // new action
  CHECK(a.IsRebindable("inventory"));
  CHECK(a.GetBindings("jump").size() == 2);
  CHECK(a.GetBindings("fullscreen")[0] == K(SDL_SCANCODE_F10));
  CHECK_FALSE(a.IsRebindable("fullscreen"));                    // kept from the prefab
  CHECK(a.GetBindings("pause")[0] == K(SDL_SCANCODE_P));        // all keys bad: prefab kept
  CHECK(a.GetBindings("cancel").empty());                       // [] on purpose
  CHECK(a.IsRebindable("confirm"));
  CHECK(a.GetLabel("up") == "Up");                              // not listed: prefab

  const auto& order = a.GetActionNames();
  REQUIRE(order.size() == 11);
  CHECK(order[0] == "interact");
  CHECK(order[1] == "inventory");
  CHECK(order[2] == "jump");

  a.Bind("jump", 0, K(SDL_SCANCODE_K));   // the player's change
  a.ResetToDefaults();                     // back to the developer's keys, not the prefab's
  CHECK(a.GetBindings("jump")[0] == K(SDL_SCANCODE_SPACE));
  CHECK(a.GetBindings("jump").size() == 2);
}

TEST_CASE("InputActions: a broken actions.json applies nothing")
{
  InputActions a;
  ApplyActionPrefab(a);
  CHECK_FALSE(a.LoadDefinitions(TempFile("actions_bad.json", R"({"actions":[{"name":"jump","keys":["Key:K"]}, )")));
  CHECK_FALSE(a.LoadDefinitions(TempFile("actions_noname.json", R"({"actions":[{"name":"jump","keys":["Key:K"]},{"keys":["Key:L"]}]})")));
  CHECK_FALSE(a.LoadDefinitions(TempFile("actions_noarray.json", R"({"actions":{"jump":["Key:K"]}})")));
  CHECK_FALSE(a.LoadDefinitions(TempFile("actions_missing.json")));
  CHECK(a.GetBindings("jump")[0] == K(SDL_SCANCODE_SPACE));   // prefab untouched
}
