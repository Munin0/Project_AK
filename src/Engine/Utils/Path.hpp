// | -------------------------------
#pragma once
// | -------------------------------
#include <filesystem>
#include <optional>
#include <sstream>
#include <string>
// | -------------------------------

namespace ENG
{
  /**
   * @brief Central access point for the engine's directories and file reading.
   *
   * Path is a singleton that resolves the location of the engine's resource
   * directories (assets, shaders, config and data) starting from the
   * directory of the executable, so resources can be found regardless of
   * the current working directory. It also provides helpers to read whole
   * files into memory.
   *
   * Usage:
   * @code
   * std::string src = ENG::Path::Get().ReadFileString(ENG::Path::Get().ShadersPath / "basic.vert");
   * @endcode
   *
   * @note The class is not copyable or assignable.
   */
  class Path
  {
    public:
      /**
       * @brief Returns the global Path instance.
       * @return Reference to the singleton instance.
       */
      static Path& Get();
      /// @brief Whether the instance exists. For code that must not create it (CrashReport).
      static bool IsCreated(void);
      /**
       * @brief Destroys the global Path instance.
       *
       * Optional: the engine never calls it. Any reference previously
       * obtained through Get() becomes invalid after this call.
       */
      static void Destroy();
      /**
       * @brief Reads a whole file and returns its content as a string.
       *
       * @param[in] path Path of the file to read.
       * @return The content of the file as a std::string, or std::nullopt
       *         (logged with LOG_ERROR) if it cannot be opened.
       *
       * @see ReadFile() to get the content as a std::stringstream.
       */
      std::optional<std::string> ReadFileString(const std::filesystem::path& path) const;
      /**
       * @brief Reads a whole file and returns its content as a stream.
       *
       * @param[in] path Path of the file to read.
       * @return The content of the file inside a std::stringstream, or
       *         std::nullopt (logged with LOG_ERROR) if it cannot be opened.
       *
       * @see ReadFileString() to get the content as a std::string.
       */
      std::optional<std::stringstream> ReadFile(const std::filesystem::path& path) const;
      /**
       * @brief Returns the base directory used to resolve the engine's paths.
       *
       * This directory is derived from the location of the executable.
       *
       * @return Reference to the executable's base directory.
       */
      const std::filesystem::path& ExecutableDir() const { return m_executableDir; }
      /// @brief Assets directory ("Assets/"), resolved from ExecutableDir().
      std::filesystem::path AssetsPath;
      /// @brief Shaders directory ("Shaders/"), resolved from ExecutableDir().
      std::filesystem::path ShadersPath;
      /// @brief Config directory ("config/"), resolved from ExecutableDir(). Read-only:
      ///        the game's defaults (eng.json, actions.json); nothing is written here.
      std::filesystem::path ConfigPath;
      /**
       * @brief Per-user writable folder: the player's eng.json and input.json, imgui.ini.
       *
       * Set by InitUserPath(): `SDL_GetPrefPath(org, app)` (Linux
       * `~/.local/share/<org>/<app>/`, Windows `%APPDATA%\<org>\<app>\`, macOS
       * `~/Library/Application Support/<app>/`), or `<executable>/userdata/` in portable
       * mode or if that fails. Before InitUserPath() it is `<executable>/userdata/`.
       */
      std::filesystem::path UserPath;
      /// @brief Save games: UserPath / "saves/" (WorldSaver resolves relative names here).
      std::filesystem::path SavesPath;

      /// @brief File next to the executable that turns on portable mode.
      static constexpr const char* PORTABLE_FILE = "portable.txt";
      /// @brief Folder next to the executable used in portable mode (and as fallback).
      static constexpr const char* PORTABLE_DIR  = "userdata";

      /**
       * @brief Resolves UserPath / SavesPath for this game and creates them.
       *
       * If `portable.txt` exists next to the executable, everything goes to
       * `<executable>/userdata/` (zips, USB sticks). Otherwise `SDL_GetPrefPath`
       * (no SDL_Init needed). If that fails it logs and falls back to the portable folder.
       * Call it once at start, before any user file is read (main.cpp does).
       *
       * @param[in] org Studio / brand folder (e.g. "AKEngine").
       * @param[in] app Game folder (e.g. "Project_AK").
       * @return false if no writable folder could be created (logged).
       */
      bool InitUserPath(const std::string& org, const std::string& app);
      /**
       * @brief Uses @p dir as UserPath (SavesPath = dir / "saves/") and creates both.
       * @return false if the folders could not be created (logged).
       */
      bool SetUserPath(const std::filesystem::path& dir);
      /// @brief Whether InitUserPath() chose portable mode.
      bool IsPortable(void) const { return m_portable; }
    private:
      /**
       * @brief Default constructor. Private: the instance is managed through Get().
       *
       * Locates the executable's directory and builds the resource paths
       * (AssetsPath, ShadersPath, ConfigPath; UserPath until InitUserPath()) from it.
       */
      Path();
      /// @brief Default destructor. Private: the instance is released through Destroy().
      ~Path() = default;
      /// @brief Copying is not allowed: there is a single Path instance.
      Path(const Path&) = delete;
      /// @brief Assignment is not allowed: there is a single Path instance.
      Path& operator=(const Path&) = delete;
      /**
       * @brief Finds the base directory of the running executable.
       *
       * Starts from the location of the executable and moves up to the
       * directory used as the root of the resource folders.
       *
       * @return The base directory.
       */
      std::filesystem::path GetExecutableDir() const;
    private:
      /// @brief Base directory derived from the executable's location.
      std::filesystem::path m_executableDir;
      /// @brief Whether UserPath is the portable folder (portable.txt found).
      bool                  m_portable = false;
      /// @brief Pointer to the global Path instance. nullptr while no instance exists.
      static Path* m_instance;
  };
}
