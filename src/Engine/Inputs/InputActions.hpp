// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Inputs/PollEvent.hpp"   // ENG::SDL_MouseButton
#include "Engine/Services/KeyHash.hpp"
// | -------------------------------
#include "SDL3/SDL_scancode.h"
// | -------------------------------
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>
// | -------------------------------

namespace ENG
{
  /**
   * @brief One physical control an action can be bound to: a key or a mouse button.
   *
   * Stored in text as "Key:Space" (SDL scancode name) or "Mouse:Left"
   * (ToString() / FromString()), so the bindings file can be read and edited.
   */
  struct InputBinding
  {
    /// @brief What kind of control it is.
    enum class Device : uint8_t
    {
      None,    ///< Empty slot.
      Key,     ///< Keyboard key (SDL_Scancode, the physical position: WASD stays WASD on AZERTY).
      Mouse    ///< Mouse button (SDL_MouseButton).
    };

    Device m_device = Device::None;   ///< Kind of control.
    int    m_code   = 0;              ///< SDL_Scancode or SDL_MouseButton.

    /// @brief A keyboard key.
    static InputBinding Key(SDL_Scancode key)
    {
      return {
        Device::Key,
        static_cast<int>(key)
      };
    }
    /// @brief A mouse button (SDL_BUTTON_LEFT...).
    static InputBinding Mouse(SDL_MouseButton button)
    {
      return {
        Device::Mouse,
        static_cast<int>(button)
      };
    }

    /// @brief Whether it is bound to something.
    bool IsValid(void) const
    {
      return m_device != Device::None;
    }

    bool operator==(const InputBinding&) const = default;

    /// @brief Text form for files: "Key:Space", "Mouse:Left"; "" for an empty slot.
    std::string ToString(void) const;
    /// @brief Parses ToString(); std::nullopt if the text is not a binding.
    static std::optional<InputBinding> FromString(std::string_view text);
    /// @brief Name for menus: "Space", "A", "Mouse Left"; "-" for an empty slot.
    std::string GetDisplayName(void) const;
  };

  /**
   * @brief Action map: the game asks for actions ("jump"), not for keys.
   *
   * Each action has one or more bindings (keys / mouse buttons, at most MAX_BINDINGS),
   * the defaults it was defined with, a label for menus and whether the player may
   * rebind it. Three layers, each one over the previous:
   * 1. **Prefab** (code, always there): the Engine applies ENG::ApplyActionPrefab() at
   *    start; the game may Define() its own extra actions in code too.
   * 2. **Game definitions** (`config/actions.json`, written by the developer, shipped
   *    with the game): LoadDefinitions() replaces the keys / label / rebindable of the
   *    actions it lists, adds new ones and gives the menu order. If the file is missing
   *    or malformed nothing of it is applied (the prefab stays).
   * 3. **Player bindings** (`<Path::UserPath>/input.json`, written by the options menu): Load()
   *    applies them over the defaults. ResetToDefaults() goes back to layer 1 + 2.
   * Queries go through PollEvent, so its rules still hold: keyboard queries are false
   * while a TextBox has the text input, captured input (debug UI) is not seen, and a
   * consumed mouse click is not a press.
   *
   * Rebinding: StartRebind(action, slot) makes the next key or mouse button pressed the
   * new binding of that slot (Escape cancels). While it waits, and in the frame it ends,
   * every action query returns false and IsCapturing() is true, so the key pressed to
   * rebind does not also jump / close a menu. Changes are saved by the Engine on exit
   * (Save() when IsDirty()).
   *
   * @code
   * // Game::OnInit
   * auto& actions = ENG::Services::Actions();
   * actions.Define("jump",  {ENG::InputBinding::Key(SDL_SCANCODE_SPACE), ENG::InputBinding::Key(SDL_SCANCODE_W)});
   * actions.Define("left",  {ENG::InputBinding::Key(SDL_SCANCODE_A), ENG::InputBinding::Key(SDL_SCANCODE_LEFT)});
   * actions.Define("right", {ENG::InputBinding::Key(SDL_SCANCODE_D), ENG::InputBinding::Key(SDL_SCANCODE_RIGHT)});
   * actions.Load();   // <UserPath>/input.json, if the player changed something
   *
   * // A scene
   * if (actions.IsPress("jump")) ...
   * float moveX = actions.GetAxis("left", "right");   // -1, 0 or 1
   * @endcode
   */
  class InputActions
  {
    public:
      /// @brief Most bindings per action.
      static constexpr int MAX_BINDINGS = 4;
      /// @brief File used by Load() / Save() without a path, inside Path::UserPath.
      static constexpr const char* FILE_NAME = "input.json";
      /// @brief File used by LoadDefinitions() without a path, inside Path::ConfigPath.
      static constexpr const char* DEFINITIONS_FILE = "actions.json";

      // | Definition
      /**
       * @brief Defines (or redefines) an action with its default bindings.
       *
       * Its current bindings become the defaults. Invalid bindings are dropped and only
       * the first MAX_BINDINGS are kept. A new action goes last in GetActionNames().
       *
       * @param[in] action     Name used by the game ("jump").
       * @param[in] defaults   Default bindings, in slot order.
       * @param[in] label      Text for menus ("" = the name).
       * @param[in] rebindable Whether the player may change it (options menu).
       */
      void Define(const std::string& action, std::vector<InputBinding> defaults, const std::string& label = "", bool rebindable = true);
      /// @brief Text for menus of @p action (its name if it has no label).
      std::string GetLabel(std::string_view action) const;
      /// @brief Whether the player may rebind @p action (false for an unknown one).
      bool IsRebindable(std::string_view action) const;
      /// @brief Whether @p action was defined.
      bool HasAction(std::string_view action) const;
      /// @brief Every action, in definition order (for an options menu).
      const std::vector<std::string>& GetActionNames(void) const { return m_order; }
      /// @brief Removes every action, the rebind and the dirty flag.
      void Clear(void);

      // | Queries (false for an unknown action: logged once)
      /// @brief Whether a binding of @p action went down this frame.
      bool IsPress(std::string_view action) const;
      /// @brief Whether a binding of @p action is held down.
      bool IsDown(std::string_view action) const;
      /// @brief Whether a binding went up this frame and none is still down.
      bool IsRelease(std::string_view action) const;
      /**
       * @brief -1, 0 or 1 from two held actions (both held: 0).
       *
       * @param[in] negative Action towards -1 ("left", "up").
       * @param[in] positive Action towards +1 ("right", "down").
       */
      float GetAxis(std::string_view negative, std::string_view positive) const;

      // | Bindings
      /// @brief The bindings of @p action, in slot order (empty for an unknown one).
      const std::vector<InputBinding>& GetBindings(std::string_view action) const;
      /**
       * @brief Sets slot @p slot of @p action (a slot past the end is appended).
       *
       * @return false for an unknown action, an invalid binding or a slot >= MAX_BINDINGS.
       */
      bool Bind(std::string_view action, int slot, const InputBinding& binding);
      /// @brief Empties slot @p slot of @p action (the slot stays, as Device::None).
      bool ClearBinding(std::string_view action, int slot);
      /// @brief Back to the defaults of every action.
      void ResetToDefaults(void);
      /// @brief Back to the defaults of @p action.
      void ResetToDefaults(std::string_view action);
      /// @brief Actions that have @p binding in some slot (to warn about duplicates).
      std::vector<std::string> FindActionsUsing(const InputBinding& binding) const;

      // | Rebinding
      /**
       * @brief Waits for the next key / mouse button to put in slot @p slot of @p action.
       *
       * @return false for an unknown action or a slot >= MAX_BINDINGS.
       */
      bool StartRebind(std::string_view action, int slot);
      /// @brief Stops waiting without changing anything.
      void CancelRebind(void);
      /// @brief Whether StartRebind() is waiting for a key.
      bool IsRebinding(void) const { return m_rebindSlot >= 0; }
      /// @brief Action being rebound ("" when not rebinding).
      const std::string& GetRebindAction(void) const { return m_rebindAction; }
      /// @brief Slot being rebound (-1 when not rebinding).
      int GetRebindSlot(void) const { return m_rebindSlot; }
      /// @brief Rebinding now or it ended this frame: the game should ignore its own keys.
      bool IsCapturing(void) const { return IsRebinding() || m_rebindEndedThisFrame; }

      /// @brief Called by the Engine once per frame after GameLayer::OnInputs (finishes a
      ///        rebind with what nobody consumed: a click on a button is not taken).
      void Update(void);

      // | Persistence
      /**
       * @brief Applies the bindings saved in @p path to the defined actions.
       *
       * Actions in the file that are not defined, and entries that are not bindings,
       * are skipped (logged). A missing file is not an error (nothing changed yet).
       *
       * @return true if the file was read.
       */
      bool Load(const std::filesystem::path& path);
      /// @brief Load() from Path::UserPath / FILE_NAME.
      bool Load(void);
      /**
       * @brief Applies the game's action definitions (layer 2) from @p path.
       *
       * @code
       * { "version": 1, "actions": [
       *     { "name": "jump", "label": "Saltar", "keys": ["Key:Space", "Key:W"] },
       *     { "name": "slow_motion", "keys": ["Key:T"], "rebindable": false } ] }
       * @endcode
       * Each entry needs "name"; "label", "keys" and "rebindable" are optional (what is
       * missing keeps its value). A known action gets these as its new defaults; an
       * unknown one is defined. The order of the array becomes the order of
       * GetActionNames() (the rest go after, as they were). A key that is not a binding
       * is skipped (logged); if every key of an entry is bad, the action keeps the keys
       * it had; "keys": [] leaves it unbound. A missing file or a malformed one (not
       * JSON, no "actions" array, an entry without "name") is logged and nothing of it
       * is applied.
       *
       * @return true if the file was applied.
       */
      bool LoadDefinitions(const std::filesystem::path& path);
      /// @brief LoadDefinitions() from Path::ConfigPath / DEFINITIONS_FILE.
      bool LoadDefinitions(void);
      /// @brief Writes every action and its bindings to @p path. Clears IsDirty() on success.
      bool Save(const std::filesystem::path& path);
      /// @brief Save() to Path::UserPath / FILE_NAME.
      bool Save(void);
      /// @brief Whether the bindings changed since the last Load() / Save().
      bool IsDirty(void) const { return m_dirty; }

    private:
      struct Action
      {
        std::vector<InputBinding> m_bindings;
        std::vector<InputBinding> m_defaults;
        std::string               m_label;              ///< "" = the name.
        bool                      m_rebindable = true;
      };
      using ActionMap = std::unordered_map<std::string, Action, StringHash, std::equal_to<>>;

      /// @brief The action, or nullptr (logs an unknown name once).
      const Action* Find(std::string_view action) const;
      Action*       Find(std::string_view action);

      ActionMap                m_actions;
      std::vector<std::string> m_order;          ///< Definition order.
      mutable std::unordered_set<std::string, StringHash, std::equal_to<>> m_warned;   ///< Unknown names already logged.
      std::string              m_rebindAction;
      int                      m_rebindSlot = -1;
      bool                     m_rebindEndedThisFrame = false;
      bool                     m_dirty = false;
  };
}
