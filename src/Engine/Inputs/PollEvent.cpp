// | -------------------------------
#include "PollEvent.hpp"
// | -------------------------------
#include "Engine/Render/Render.hpp"
// | -------------------------------
#include "SDL3/SDL_events.h"
#include "SDL3/SDL_keyboard.h"
#include "SDL3/SDL_mouse.h"
#include "SDL3/SDL_scancode.h"
#include "SDL3/SDL_stdinc.h"
// | -------------------------------
#include <cassert>
#include <string>
#include <utility>
#include <vector>
// | -------------------------------

namespace ENG
{
  // | Global state lives here, once (not in the header): with the engine as a shared
  // | library every module must see the same instance.
  bool       PollEvent::s_statusApp = false;
  PollEvent* PollEvent::m_pollEvent = nullptr;

  // | --------------------- PollEvent static class
  PollEvent& PollEvent::Get()
  {
    if(!m_pollEvent)
        m_pollEvent = new PollEvent();
    return *m_pollEvent;
  }

  void PollEvent::DestroyPollEvent(void)
  {
    delete m_pollEvent;
    m_pollEvent = nullptr;
  }

  // | --------------------- Keyboard Part
  bool PollEvent::IsKeyPress(SDL_Scancode key)
  {
    return !IsTextInputActive() && m_keys.IsPress(key);
  }

  std::vector<SDL_Scancode> PollEvent::GetPressedKeys(void) const
  {
    if (IsTextInputActive())
      return {};
    const auto& pressed = m_keys.GetPressed();
    return {pressed.begin(), pressed.end()};
  }

  std::vector<SDL_MouseButton> PollEvent::GetPressedMouseButtons(void) const
  {
    std::vector<SDL_MouseButton> out;
    for (SDL_MouseButton b : m_mouse.GetPressed())
      if (!m_consumedPress.contains(b))
        out.push_back(b);
    return out;
  }

  bool PollEvent::IsKeyDown(SDL_Scancode key)
  {
    return !IsTextInputActive() && m_keys.IsDown(key);
  }

  bool PollEvent::IsKeyRelease(SDL_Scancode key)
  {
    return !IsTextInputActive() && m_keys.IsRelease(key);
  }

  // | --------------------- Text input Part
  void PollEvent::StartTextInput(const void* owner)
  {
    if (!owner)
      return;
    if (!m_textOwner)
      SDL_StartTextInput(Render::Get().GetWindow());
    m_textOwner = owner;
  }

  void PollEvent::StopTextInput(const void* owner)
  {
    // another box took it: leave it on
    if (!owner || m_textOwner != owner)
      return;   
    SDL_StopTextInput(Render::Get().GetWindow());
    m_textOwner = nullptr;
    m_textInput.clear();
  }

  // | --------------------- Mouse Part
  bool PollEvent::IsMouseButtonPress(SDL_MouseButton button)
  {
    return m_mouse.IsPress(button) && !m_consumedPress.contains(button);
  }

  bool PollEvent::IsMouseButtonDown(SDL_MouseButton button)
  {
    return m_mouse.IsDown(button);
  }

  bool PollEvent::IsMouseButtonRepeat(SDL_MouseButton button, int times)
  {
    // Pressed counts too: a quick click may already be up in the frame it went down.
    if (!(m_mouse.IsDown(button) || m_mouse.IsPress(button)) || m_claimedClick.contains(button))
      return false;
    const auto it = m_mouseClicks.find(button);
    return it != m_mouseClicks.end() && it->second == times;
  }

  bool PollEvent::IsMouseButtonRelease(SDL_MouseButton button)
  {
    return m_mouse.IsRelease(button) &&
           !m_claimedClick.contains(button) &&
           !m_consumedRelease.contains(button);
  }

  bool PollEvent::ConsumeMouseButtonPress(SDL_MouseButton button)
  {
    // no new press, or someone already took it
    if (!IsMouseButtonPress(button))
      return false;
    m_consumedPress.insert(button);

    // hide the rest of this click from the others
    m_claimedClick.insert(button);
    return true;
  }

  bool PollEvent::ConsumeMouseButtonRelease(SDL_MouseButton button)
  {
    // The claim is ignored on purpose: the owner of the click takes its release here.
    if (!m_mouse.IsRelease(button) || m_consumedRelease.contains(button))
      return false;
    m_consumedRelease.insert(button);
    return true;
  }

  bool PollEvent::IsMouseButtonClaimed(SDL_MouseButton button) const
  {
    return m_claimedClick.contains(button);
  }

  bool PollEvent::IsMouseButtonPressRaw(SDL_MouseButton button) const
  {
    // A press taken by an external layer (debug UI) counts too: it is still a click elsewhere.
    return m_mouse.IsPress(button) || m_capturedPress.contains(button);
  }

  // | --------------------- External capture Part
  void PollEvent::SetInputCapture(bool mouse, bool keyboard)
  {
    m_mouseCaptured    = mouse;
    m_keyboardCaptured = keyboard;
  }


  // | --------------------- GamePad Part
  /// Need implementation right now is empty and return false.
  bool PollEvent::IsGamepadButtonPress(Uint8 button)
  {
    (void)button;
    return false;
  }

  bool PollEvent::IsGamepadButtonDown(Uint8 button)
  {
    (void)button;
    return false;
  }

  bool PollEvent::IsGamepadAxisMove(Uint8 axis)
  {
    (void)axis;
    return false;
  }

  // | --------------------- Process PollEvent Part
  void PollEvent::ClearPollEvent(void)
  {
    m_keys.Clear();
    m_mouse.Clear();
    m_mouseClicks.clear();
    m_consumedPress.clear();
    m_consumedRelease.clear();
    m_claimedClick.clear();
    m_capturedPress.clear();
    m_textInput.clear();
    m_typedKeys.clear();
  }

  void PollEvent::ResetPollEvent(void)
  {
    m_keys.EndFrame();
    m_mouse.EndFrame();

    // Consumed presses/releases only last one frame. A claimed click lasts
    // until its button is up: this frame was its release, so the claim ends.
    m_consumedPress.clear();
    m_consumedRelease.clear();
    m_capturedPress.clear();
    std::erase_if(m_claimedClick, [this](SDL_MouseButton b) { return !m_mouse.IsDown(b); });

    // Typed text and keys only belong to the frame they were typed in.
    m_textInput.clear();
    m_typedKeys.clear();
  }

  void PollEvent::ProcessPollEvents()
  {
    // Wheel motion is a one-shot delta, not a held state -- only valid for the frame it fires in.
    m_wheel = 0.0f;

    const bool keyboardCaptured = IsKeyboardCaptured();
    const bool mouseCaptured    = IsMouseCaptured();

    SDL_Event event;
    while(SDL_PollEvent(&event))
    {
      // The external layer (debug UI) sees everything, even what the capture hides.
      if (m_listener)
        m_listener(event);

      // Presses go to the game only if nobody outside it owns that device;
      // releases always do, so nothing stays held when the capture changes.
      switch(event.type)
      {
        case SDL_EVENT_QUIT:
          s_statusApp = true;
          break;
        case SDL_EVENT_KEY_DOWN:
          if (keyboardCaptured)
            break;
          m_keys.OnDown(event.key.scancode);
          m_typedKeys.push_back({event.key.scancode, event.key.mod});   // repeats too (holding Backspace)
          break;
        case SDL_EVENT_TEXT_INPUT:
          if (m_textOwner && !keyboardCaptured)
            m_textInput += event.text.text;            // UTF-8, already composed by SDL
          break;
        case SDL_EVENT_KEY_UP:
          m_keys.OnUp(event.key.scancode);
          break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
          if (mouseCaptured)
            m_capturedPress.insert(event.button.button);
          else
          {
            m_mouse.OnDown(event.button.button);
            m_mouseClicks[event.button.button] = event.button.clicks;
          }
          break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
          m_mouse.OnUp(event.button.button);
          break;
        case SDL_EVENT_MOUSE_WHEEL:
          if (!mouseCaptured)
            m_wheel += (event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED) ? -event.wheel.y : event.wheel.y;
          break;
      }
    }
  }

}


