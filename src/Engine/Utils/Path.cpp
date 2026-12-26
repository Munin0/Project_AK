// | -------------------------------
#include "Path.hpp"
// | -------------------------------
#include "Engine/Utils/Log.hpp"
// | -------------------------------
#include "SDL3/SDL_filesystem.h"
#include "SDL3/SDL_error.h"
#include "SDL3/SDL_stdinc.h"
// | -------------------------------
#include <filesystem>
#include <fstream>
#include <ios>
#include <optional>
#include <sstream>
#include <string>
#include <cstddef>
// | -------------------------------
#if defined(_WIN32)
// NOGDI: wingdi.h defines ERROR as a macro, which breaks LogLevel::ERROR (LOG_ERROR).
#ifndef NOGDI
#define NOGDI
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#elif defined(__linux__)
#include <linux/limits.h>
#include <sys/types.h>
#include <limits.h>
#include <unistd.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#include <sys/syslimits.h>
#include <cstdlib>
#endif
// | -------------------------------

namespace ENG
{
  // | Global state lives here, once (not in the header): with the engine as a shared
  // | library every module must see the same instance.
  Path* Path::m_instance = nullptr;

  std::filesystem::path Path::GetExecutableDir() const
  {
#if defined(_WIN32)
    // Wide version (UTF-16, non-ASCII folders) with a buffer that grows: when the
    // path does not fit, GetModuleFileNameW truncates it and returns the buffer size.
    std::wstring result(MAX_PATH, L'\0');
    DWORD count = 0;
    while (true)
    {
      count = GetModuleFileNameW(nullptr, result.data(), static_cast<DWORD>(result.size()));
      if (count == 0)
      {
        // Without it no asset, shader or config can be found: nothing to recover.
        LOG_FATAL("Path: failed to resolve executable path (Win32)");
      }
      if (count < result.size())
        break;
      if (result.size() >= 32768)   // longest path Windows allows
        LOG_FATAL("Path: executable path too long (Win32)");
      result.resize(result.size() * 2);
    }
    result.resize(count);
    return std::filesystem::path(result).parent_path();

#elif defined(__linux__)
    char result[PATH_MAX];
    ssize_t count = readlink("/proc/self/exe", result, PATH_MAX);
    if(count == -1)
    {
      // Without it no asset, shader or config can be found: nothing to recover.
      LOG_FATAL("Path: failed to resolve executable path (/proc/self/exe)");
    }
    return std::filesystem::path(std::string(result, static_cast<size_t>(count))).parent_path();

#elif defined(__APPLE__)
    char rawPath[PATH_MAX];
    uint32_t size = sizeof(rawPath);
    if(_NSGetExecutablePath(rawPath, &size) != 0)
    {
      // Without it no asset, shader or config can be found: nothing to recover.
      LOG_FATAL("Path: failed to resolve executable path (_NSGetExecutablePath)");
    }

    // _NSGetExecutablePath may return a path containing symlinks (e.g. via a relative
    // component); resolve it to the real, absolute path like Linux's /proc/self/exe does.
    char resolvedPath[PATH_MAX];
    if(!realpath(rawPath, resolvedPath))
    {
      // Without it no asset, shader or config can be found: nothing to recover.
      LOG_FATAL("Path: failed to resolve executable path (realpath)");
    }
    return std::filesystem::path(resolvedPath).parent_path();

#else
  #error "Path::GetExecutableDir: platform not supported"
#endif
  }

  Path::Path()
  {
    m_executableDir = GetExecutableDir();
    // Adjust the directories to the Executable path.
    AssetsPath  = m_executableDir / "assets/";
    ShadersPath = m_executableDir / "shaders/";
    ConfigPath  = m_executableDir / "config/";
    UserPath    = m_executableDir / PORTABLE_DIR / "";
    SavesPath   = UserPath / "saves/";
  }

  bool Path::SetUserPath(const std::filesystem::path& dir)
  {
    std::error_code ec;
    std::filesystem::create_directories(dir / "saves", ec);
    if (ec)
    {
      LOG_ERROR("Path: cannot create the user folder " + dir.string() + " (" + ec.message() + ")");
      return false;
    }
    UserPath  = dir / "";
    SavesPath = UserPath / "saves/";
    return true;
  }

  bool Path::InitUserPath(const std::string& org, const std::string& app)
  {
    std::error_code ec;
    m_portable = std::filesystem::exists(m_executableDir / PORTABLE_FILE, ec);
    if (!m_portable)
    {
      if (char* pref = SDL_GetPrefPath(org.c_str(), app.c_str()))
      {
        const std::filesystem::path dir = std::filesystem::path(reinterpret_cast<const char8_t*>(pref));
        SDL_free(pref);
        if (SetUserPath(dir))
        {
          LOG_INFO("Path: user folder " + UserPath.string());
          return true;
        }
      }
      else
        LOG_ERROR(std::string("Path: SDL_GetPrefPath failed (") + SDL_GetError() + "), using the folder next to the executable");
    }
    const bool ok = SetUserPath(m_executableDir / PORTABLE_DIR);
    if (ok)
      LOG_INFO("Path: user folder " + UserPath.string() + (m_portable ? " (portable)" : ""));
    return ok;
  }

  Path& Path::Get()
  {
    if(!m_instance)
    {
      m_instance = new Path();
    }
    return *m_instance;
  }

  bool Path::IsCreated(void)
  {
    return m_instance != nullptr;
  }

  void Path::Destroy()
  {
    delete m_instance;
    m_instance = nullptr;
  }

  std::optional<std::string> Path::ReadFileString(const std::filesystem::path& path) const
  {
    std::ifstream file(path, std::ios::in | std::ios::binary);
    if(!file.is_open())
    {
      LOG_ERROR("Path::ReadFileString: could not open file: " + path.string());
      return std::nullopt;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
  }

  std::optional<std::stringstream> Path::ReadFile(const std::filesystem::path& path) const
  {
    std::ifstream file(path, std::ios::in | std::ios::binary);
    if(!file.is_open())
    {
      LOG_ERROR("Path::ReadFile: could not open file: " + path.string());
      return std::nullopt;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer;
  }
}
