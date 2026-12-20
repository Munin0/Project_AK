// | -------------------------------
#include "InputActions.hpp"
// | -------------------------------
#include "Engine/Inputs/PollEvent.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Path.hpp"
// | -------------------------------
#include "nlohmann/json.hpp"
// | -------------------------------
#include "SDL3/SDL_keyboard.h"
#include <SDL3/SDL_scancode.h>
#include "SDL3/SDL_mouse.h"
// | -------------------------------
#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>
// | -------------------------------

namespace
{
  struct MouseName
  {
    int         m_button;   // SDL_BUTTON_*
    const char* m_name;
  };
  constexpr std::array<MouseName, 5> MOUSE_NAMES = {{
    {SDL_BUTTON_LEFT, "Left"}, {SDL_BUTTON_MIDDLE, "Middle"}, {SDL_BUTTON_RIGHT, "Right"},
    {SDL_BUTTON_X1, "X1"},     {SDL_BUTTON_X2, "X2"},
  }};

  constexpr std::string_view KEY_PREFIX   = "Key:";
  constexpr std::string_view MOUSE_PREFIX = "Mouse:";

  /// "#123" -> 123 (fallback for codes without a name).
  std::optional<int> ParseNumber(std::string_view text)
  {
    if (text.size() < 2 || text[0] != '#')
      return std::nullopt;
    int value = 0;
    const auto [ptr, ec] = std::from_chars(text.data() + 1, text.data() + text.size(), value);
    if (ec != std::errc{} || ptr != text.data() + text.size())
      return std::nullopt;
    return value;
  }

  const std::vector<ENG::InputBinding> NO_BINDINGS;
}

namespace ENG
{
  // | ---- InputBinding

  std::string InputBinding::ToString(void) const
  {
    switch (m_device)
    {
      case Device::Key:
      {
        const char* name = SDL_GetScancodeName(static_cast<SDL_Scancode>(m_code));
        return std::string(KEY_PREFIX) + (name && *name ? std::string(name) : "#" + std::to_string(m_code));
      }
      case Device::Mouse:
        for (const MouseName& m : MOUSE_NAMES)
          if (m.m_button == m_code)
            return std::string(MOUSE_PREFIX) + m.m_name;
        return std::string(MOUSE_PREFIX) + "#" + std::to_string(m_code);
      case Device::None:
        break;
    }
    return "";
  }

  std::optional<InputBinding> InputBinding::FromString(std::string_view text)
  {
    if (text.starts_with(KEY_PREFIX))
    {
      const std::string_view name = text.substr(KEY_PREFIX.size());
      if (const auto n = ParseNumber(name))
        return Key(static_cast<SDL_Scancode>(*n));
      const SDL_Scancode key = SDL_GetScancodeFromName(std::string(name).c_str());
      if (key == SDL_SCANCODE_UNKNOWN)
        return std::nullopt;
      return Key(key);
    }
    if (text.starts_with(MOUSE_PREFIX))
    {
      const std::string_view name = text.substr(MOUSE_PREFIX.size());
      if (const auto n = ParseNumber(name))
        return Mouse(static_cast<SDL_MouseButton>(*n));
      for (const MouseName& m : MOUSE_NAMES)
        if (name == m.m_name)
          return Mouse(m.m_button);
    }
    return std::nullopt;
  }

  std::string InputBinding::GetDisplayName(void) const
  {
    if (m_device == Device::Key)
    {
      const char* name = SDL_GetScancodeName(static_cast<SDL_Scancode>(m_code));
      return name && *name ? name : "Key " + std::to_string(m_code);
    }
    if (m_device == Device::Mouse)
    {
      for (const MouseName& m : MOUSE_NAMES)
        if (m.m_button == m_code)
          return std::string("Mouse ") + m.m_name;
      return "Mouse " + std::to_string(m_code);
    }
    return "-";
  }

  // | ---- Definition

  void InputActions::Define(const std::string& action, std::vector<InputBinding> defaults, const std::string& label, bool rebindable)
  {
    std::erase_if(defaults, [](const InputBinding& b) { return !b.IsValid(); });
    if (defaults.size() > static_cast<std::size_t>(MAX_BINDINGS))
      defaults.resize(MAX_BINDINGS);

    auto [it, added] = m_actions.try_emplace(action);
    it->second.m_defaults = defaults;
    it->second.m_bindings   = std::move(defaults);
    it->second.m_label      = label;
    it->second.m_rebindable = rebindable;
    if (added)
      m_order.push_back(action);
  }

  std::string InputActions::GetLabel(std::string_view action) const
  {
    const Action* a = Find(action);
    if (!a)
      return std::string(action);
    return a->m_label.empty() ? std::string(action) : a->m_label;
  }

  bool InputActions::IsRebindable(std::string_view action) const
  {
    const Action* a = Find(action);
    return a && a->m_rebindable;
  }

  bool InputActions::HasAction(std::string_view action) const
  {
    return m_actions.find(action) != m_actions.end();
  }

  void InputActions::Clear(void)
  {
    m_actions.clear();
    m_order.clear();
    m_warned.clear();
    m_rebindAction.clear();
    m_rebindSlot           = -1;
    m_rebindEndedThisFrame = false;
    m_dirty                = false;
  }

  const InputActions::Action* InputActions::Find(std::string_view action) const
  {
    const auto it = m_actions.find(action);
    if (it != m_actions.end())
      return &it->second;
    if (m_warned.insert(std::string(action)).second)
      LOG_ERROR("InputActions: unknown action '" + std::string(action) + "'");
    return nullptr;
  }

  InputActions::Action* InputActions::Find(std::string_view action)
  {
    return const_cast<Action*>(std::as_const(*this).Find(action));
  }

  // | ---- Queries

  bool InputActions::IsPress(std::string_view action) const
  {
    const Action* a = Find(action);
    if (!a || IsCapturing())
      return false;
    auto& in = PollEvent::Get();
    for (const InputBinding& b : a->m_bindings)
    {
      if (b.m_device == InputBinding::Device::Key && in.IsKeyPress(static_cast<SDL_Scancode>(b.m_code)))
        return true;
      if (b.m_device == InputBinding::Device::Mouse && in.IsMouseButtonPress(static_cast<SDL_MouseButton>(b.m_code)))
        return true;
    }
    return false;
  }

  bool InputActions::IsDown(std::string_view action) const
  {
    const Action* a = Find(action);
    if (!a || IsCapturing())
      return false;
    auto& in = PollEvent::Get();
    for (const InputBinding& b : a->m_bindings)
    {
      if (b.m_device == InputBinding::Device::Key && in.IsKeyDown(static_cast<SDL_Scancode>(b.m_code)))
        return true;
      if (b.m_device == InputBinding::Device::Mouse && in.IsMouseButtonDown(static_cast<SDL_MouseButton>(b.m_code)))
        return true;
    }
    return false;
  }

  bool InputActions::IsRelease(std::string_view action) const
  {
    const Action* a = Find(action);
    if (!a || IsCapturing() || IsDown(action))
      return false;
    auto& in = PollEvent::Get();
    for (const InputBinding& b : a->m_bindings)
    {
      if (b.m_device == InputBinding::Device::Key && in.IsKeyRelease(static_cast<SDL_Scancode>(b.m_code)))
        return true;
      if (b.m_device == InputBinding::Device::Mouse && in.IsMouseButtonRelease(static_cast<SDL_MouseButton>(b.m_code)))
        return true;
    }
    return false;
  }

  float InputActions::GetAxis(std::string_view negative, std::string_view positive) const
  {
    return (IsDown(positive) ? 1.0f : 0.0f) - (IsDown(negative) ? 1.0f : 0.0f);
  }

  // | ---- Bindings

  const std::vector<InputBinding>& InputActions::GetBindings(std::string_view action) const
  {
    const Action* a = Find(action);
    return a ? a->m_bindings : NO_BINDINGS;
  }

  bool InputActions::Bind(std::string_view action, int slot, const InputBinding& binding)
  {
    Action* a = Find(action);
    if (!a || !binding.IsValid() || slot < 0 || slot >= MAX_BINDINGS)
      return false;
    if (static_cast<std::size_t>(slot) >= a->m_bindings.size())
      a->m_bindings.resize(static_cast<std::size_t>(slot) + 1);   // gaps stay empty
    a->m_bindings[static_cast<std::size_t>(slot)] = binding;
    m_dirty = true;
    return true;
  }

  bool InputActions::ClearBinding(std::string_view action, int slot)
  {
    Action* a = Find(action);
    if (!a || slot < 0 || static_cast<std::size_t>(slot) >= a->m_bindings.size())
      return false;
    a->m_bindings[static_cast<std::size_t>(slot)] = {};
    m_dirty = true;
    return true;
  }

  void InputActions::ResetToDefaults(void)
  {
    for (auto& [name, a] : m_actions)
      a.m_bindings = a.m_defaults;
    m_dirty = true;
  }

  void InputActions::ResetToDefaults(std::string_view action)
  {
    if (Action* a = Find(action))
    {
      a->m_bindings = a->m_defaults;
      m_dirty       = true;
    }
  }

  std::vector<std::string> InputActions::FindActionsUsing(const InputBinding& binding) const
  {
    std::vector<std::string> out;
    for (const std::string& name : m_order)
    {
      const auto& bindings = m_actions.find(name)->second.m_bindings;
      if (std::find(bindings.begin(), bindings.end(), binding) != bindings.end())
        out.push_back(name);
    }
    return out;
  }

  // | ---- Rebinding

  bool InputActions::StartRebind(std::string_view action, int slot)
  {
    if (!Find(action) || slot < 0 || slot >= MAX_BINDINGS)
      return false;
    m_rebindAction = std::string(action);
    m_rebindSlot   = slot;
    return true;
  }

  void InputActions::CancelRebind(void)
  {
    if (!IsRebinding())
      return;
    m_rebindAction.clear();
    m_rebindSlot           = -1;
    m_rebindEndedThisFrame = true;
  }

  void InputActions::Update(void)
  {
    m_rebindEndedThisFrame = false;
    if (!IsRebinding())
      return;

    auto& in = PollEvent::Get();
    const std::vector<SDL_Scancode> keys = in.GetPressedKeys();
    if (std::find(keys.begin(), keys.end(), SDL_SCANCODE_ESCAPE) != keys.end())
    {
      CancelRebind();
      return;
    }

    std::optional<InputBinding> pressed;
    if (!keys.empty())
      pressed = InputBinding::Key(*std::min_element(keys.begin(), keys.end()));   // several at once: a stable pick
    else if (const auto buttons = in.GetPressedMouseButtons(); !buttons.empty())
      pressed = InputBinding::Mouse(*std::min_element(buttons.begin(), buttons.end()));
    if (!pressed)
      return;

    Bind(m_rebindAction, m_rebindSlot, *pressed);
    LOG_INFO("InputActions: '" + m_rebindAction + "' slot " + std::to_string(m_rebindSlot) + " = " + pressed->ToString());
    m_rebindAction.clear();
    m_rebindSlot           = -1;
    m_rebindEndedThisFrame = true;
  }

  // | ---- Persistence

  bool InputActions::Load(const std::filesystem::path& path)
  {
    std::error_code ec;
    if (!std::filesystem::exists(path, ec))
      return false;   // nothing saved yet: the defaults stay

    const auto text = Path::Get().ReadFileString(path);
    if (!text)
      return false;   // already logged

    try
    {
      const nlohmann::json root = nlohmann::json::parse(*text);
      const nlohmann::json& actions = root.at("actions");
      for (auto it = actions.begin(); it != actions.end(); ++it)
      {
        auto found = m_actions.find(it.key());
        if (found == m_actions.end())
        {
          LOG_INFO("InputActions: '" + it.key() + "' in " + path.string() + " is not defined, skipped");
          continue;
        }
        std::vector<InputBinding> bindings;
        for (const auto& entry : it.value())
        {
          if (bindings.size() >= static_cast<std::size_t>(MAX_BINDINGS))
            break;
          const std::string s = entry.get<std::string>();
          if (s.empty())
          {
            bindings.push_back({});   // empty slot
            continue;
          }
          if (const auto b = InputBinding::FromString(s))
            bindings.push_back(*b);
          else
            LOG_ERROR("InputActions: '" + s + "' is not a binding (" + it.key() + ")");
        }
        found->second.m_bindings = std::move(bindings);
      }
    }
    catch (const nlohmann::json::exception& e)
    {
      LOG_ERROR("InputActions: invalid " + path.string() + ": " + e.what());
      return false;
    }
    m_dirty = false;
    return true;
  }

  bool InputActions::Load(void)
  {
    return Load(Path::Get().UserPath / FILE_NAME);
  }

  bool InputActions::LoadDefinitions(const std::filesystem::path& path)
  {
    std::error_code ec;
    if (!std::filesystem::exists(path, ec))
    {
      LOG_ERROR("InputActions: " + path.string() + " not found, using the prefab keys");
      return false;
    }
    const auto text = Path::Get().ReadFileString(path);
    if (!text)
      return false;   // already logged

    // | Read everything first: a malformed file applies nothing.
    struct Entry
    {
      std::string                name;
      std::optional<std::string> label;
      std::optional<bool>        rebindable;
      bool                       hasKeys = false;
      int                        badKeys = 0;
      std::vector<InputBinding>  keys;
    };
    std::vector<Entry> entries;
    try
    {
      const nlohmann::json root = nlohmann::json::parse(*text);
      const nlohmann::json& list = root.at("actions");
      if (!list.is_array())
        throw std::runtime_error("\"actions\" is not an array");
      for (const nlohmann::json& item : list)
      {
        Entry e;
        e.name = item.at("name").get<std::string>();
        if (e.name.empty())
          throw std::runtime_error("an action has an empty \"name\"");
        if (item.contains("label"))
          e.label = item.at("label").get<std::string>();
        if (item.contains("rebindable"))
          e.rebindable = item.at("rebindable").get<bool>();
        if (item.contains("keys"))
        {
          e.hasKeys = true;
          for (const nlohmann::json& k : item.at("keys"))
          {
            const std::string s = k.get<std::string>();
            if (const auto b = InputBinding::FromString(s))
              e.keys.push_back(*b);
            else
            {
              ++e.badKeys;
              LOG_ERROR("InputActions: '" + s + "' is not a binding (" + e.name + ", " + path.string() + ")");
            }
          }
        }
        entries.push_back(std::move(e));
      }
    }
    catch (const std::exception& e)   // nlohmann::json::exception and the checks above
    {
      LOG_ERROR("InputActions: invalid " + path.string() + " (" + e.what() + "), using the prefab keys");
      return false;
    }

    // | Apply.
    std::vector<std::string> order;
    for (Entry& e : entries)
    {
      auto it = m_actions.find(e.name);
      const bool known = it != m_actions.end();
      if (!known)
      {
        Define(e.name, e.keys, e.label.value_or(""), e.rebindable.value_or(true));
      }
      else
      {
        Action& a = it->second;
        // Every key bad: keep the ones it had ("keys": [] on purpose does unbind it).
        if (e.hasKeys && !(e.keys.empty() && e.badKeys > 0))
        {
          if (e.keys.size() > static_cast<std::size_t>(MAX_BINDINGS))
            e.keys.resize(MAX_BINDINGS);
          a.m_defaults = e.keys;
          a.m_bindings = e.keys;
        }
        else if (e.badKeys > 0)
          LOG_ERROR("InputActions: no valid key for '" + e.name + "', it keeps its prefab keys");
        if (e.label)      a.m_label      = *e.label;
        if (e.rebindable) a.m_rebindable = *e.rebindable;
      }
      if (std::find(order.begin(), order.end(), e.name) == order.end())
        order.push_back(e.name);
    }

    // | Menu order: the file's, then the rest as they were.
    for (const std::string& name : m_order)
      if (std::find(order.begin(), order.end(), name) == order.end())
        order.push_back(name);
    m_order = std::move(order);
    return true;
  }

  bool InputActions::LoadDefinitions(void)
  {
    return LoadDefinitions(Path::Get().ConfigPath / DEFINITIONS_FILE);
  }

  bool InputActions::Save(const std::filesystem::path& path)
  {
    nlohmann::json actions = nlohmann::json::object();
    for (const std::string& name : m_order)
    {
      nlohmann::json list = nlohmann::json::array();
      for (const InputBinding& b : m_actions.find(name)->second.m_bindings)
        list.push_back(b.ToString());
      actions[name] = std::move(list);
    }
    const nlohmann::json root = {{"version", 1}, {"actions", std::move(actions)}};

    std::ofstream file(path);
    if (!file || !(file << root.dump(2) << '\n'))
    {
      LOG_ERROR("InputActions: cannot write " + path.string());
      return false;
    }
    m_dirty = false;
    return true;
  }

  bool InputActions::Save(void)
  {
    return Save(Path::Get().UserPath / FILE_NAME);
  }
}
