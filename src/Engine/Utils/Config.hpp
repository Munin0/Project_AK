// | -------------------------------
#pragma once
// | -------------------------------
#include "nlohmann/json_fwd.hpp"
#include "nlohmann/json.hpp"
// | -------------------------------
#include <string>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Basic engine/window configuration that can be saved to and loaded from JSON.
   *
   * EngineConfig holds the settings needed to create the application window:
   * title, resolution, fullscreen mode, the size of the UI canvas (the reference
   * resolution of RenderSpace::Screen, see Render::GetCanvasSize()), the audio volumes
   * and the folder names of the user data (Path::InitUserPath()).
   *
   * Two files, like the controls (main.cpp):
   * - The game's `config/eng.json` (read-only, next to the executable): Load() reads
   *   every key.
   * - The player's `<UserPath>/eng.json`: LoadUser() reads only what the player
   *   owns (window, fullscreen, audio) and Save() writes only that, so a player file
   *   never overrides the title, the canvas or the folder names of a newer game version.
   *
   * @code
   * {
   *   "name": "My Game",
   *   "app": { "org": "AKEngine", "name": "MyGame" },
   *   "screen": { "w": 1280, "h": 720 },
   *   "canvas": { "w": 1920, "h": 1080 },
   *   "fullscreen": false,
   *   "audio": { "music": 80, "sfx": 80 }
   * }
   * @endcode
   */

  class EngineConfig
  {
    public:
      /// @brief Default constructor.
      EngineConfig() = default;

      /// @brief Default destructor.
      ~EngineConfig() = default;

      /**
       * @brief Serializes the player's part of this configuration (the user eng.json).
       *
       * @return A JSON object with "screen" ("w", "h"), "fullscreen" and "audio"
       *         ("music", "sfx").
       */
      nlohmann::json Save() const
      {
        return {
          { "screen",{{ "w", m_viewWidth  },{ "h", m_viewHeight } } },
          { "fullscreen",  m_eFullscreen },
          { "audio",{{ "music", m_musicVolume },{ "sfx", m_sfxVolume } } }
        };
      }

      /**
       * @brief Reads the player's part (the user eng.json) over the current values.
       *
       * Only "screen", "fullscreen" and "audio"; anything else in @p j is ignored.
       * Missing keys keep their value.
       */
      void LoadUser(const nlohmann::json& j)
      {
        if (auto it = j.find("screen"); it != j.end() && it->is_object())
        {
          m_viewWidth  = it->value("w", m_viewWidth);
          m_viewHeight = it->value("h", m_viewHeight);
        }
        m_eFullscreen = j.value("fullscreen", m_eFullscreen);
        if (auto it = j.find("audio"); it != j.end() && it->is_object())
        {
          m_musicVolume = it->value("music", m_musicVolume);
          m_sfxVolume   = it->value("sfx", m_sfxVolume);
        }
      }

      /// @brief Folder name of the game under the org folder ("app"."name", else the title).
      const std::string& GetAppName(void) const { return m_appName.empty() ? m_title : m_appName; }

      /**
       * @brief Loads the game's configuration (config/eng.json): every key.
       *
       * Missing keys are not an error: any value that is not present in the
       * JSON keeps its current value. Objects ("screen", "canvas", "app", "audio")
       * are only read if they are JSON objects.
       *
       * @param[in] j JSON object with the configuration (layout in the class docs).
       */
      void Load(const nlohmann::json& j)
      {
        m_title = j.value("name", m_title);
        if (auto it = j.find("app"); it != j.end() && it->is_object())
        {
          m_orgName = it->value("org", m_orgName);
          m_appName = it->value("name", m_appName);
        }
        if (auto it = j.find("canvas"); it != j.end() && it->is_object())
        {
          m_canvasWidth  = it->value("w", m_canvasWidth);
          m_canvasHeight = it->value("h", m_canvasHeight);
        }
        LoadUser(j);   // the game file also gives the player's defaults
      }

    public:
      /// @brief Title of the window.
      std::string   m_title      = "";
      /// @brief Studio / brand folder of the user data (Path::InitUserPath()).
      std::string   m_orgName    = "AKEngine";
      /// @brief Game folder of the user data ("" = the title; see GetAppName()).
      std::string   m_appName    = "";
      /// @brief Width of the window in windowed mode, in pixels.
      unsigned int  m_viewWidth  = 0;
      /// @brief Height of the window in windowed mode, in pixels.
      unsigned int  m_viewHeight = 0;
      /// @brief Width of the UI canvas (reference resolution of Screen space).
      unsigned int  m_canvasWidth  = 1920;
      /// @brief Height of the UI canvas (reference resolution of Screen space).
      unsigned int  m_canvasHeight = 1080;
      /// @brief Whether the window runs in fullscreen mode.
      bool m_eFullscreen = false;
      /// @brief Master volume of the music, in percent (0..100).
      float m_musicVolume = 80.0f;
      /// @brief Master volume of the sound effects, in percent (0..100).
      float m_sfxVolume = 80.0f;
  };
}
