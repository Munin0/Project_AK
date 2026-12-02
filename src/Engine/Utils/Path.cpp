// | -------------------------------
#include "Path.hpp"
// | -------------------------------
#include "Engine/Utils/Log.hpp"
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
  std::filesystem::path Path::GetExecutableDir() const
  {
#if defined(_WIN32)
    char result[MAX_PATH];
    DWORD count = GetModuleFileNameA(nullptr, result, MAX_PATH);
    if(count == 0)
    {
      // Without it no asset, shader or config can be found: nothing to recover.
      LOG_FATAL(" | << Path: failed to resolve executable path (Win32)");
    }
    return std::filesystem::path(std::string(result, count)).parent_path();

#elif defined(__linux__)
    char result[PATH_MAX];
    ssize_t count = readlink("/proc/self/exe", result, PATH_MAX);
    if(count == -1)
    {
      // Without it no asset, shader or config can be found: nothing to recover.
      LOG_FATAL(" | << Path: failed to resolve executable path (/proc/self/exe)");
    }
    return std::filesystem::path(std::string(result, static_cast<size_t>(count))).parent_path();

#elif defined(__APPLE__)
    char rawPath[PATH_MAX];
    uint32_t size = sizeof(rawPath);
    if(_NSGetExecutablePath(rawPath, &size) != 0)
    {
      // Without it no asset, shader or config can be found: nothing to recover.
      LOG_FATAL(" | << Path: failed to resolve executable path (_NSGetExecutablePath)");
    }

    // _NSGetExecutablePath may return a path containing symlinks (e.g. via a relative
    // component); resolve it to the real, absolute path like Linux's /proc/self/exe does.
    char resolvedPath[PATH_MAX];
    if(!realpath(rawPath, resolvedPath))
    {
      // Without it no asset, shader or config can be found: nothing to recover.
      LOG_FATAL(" | << Path: failed to resolve executable path (realpath)");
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
    DataPath    = m_executableDir / "data/";
  }

  Path& Path::Get()
  {
    if(!m_instance)
    {
      m_instance = new Path();
    }
    return *m_instance;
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
      LOG_ERROR(" | << Path::ReadFileString: could not open file: " + path.string());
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
      LOG_ERROR(" | << Path::ReadFile: could not open file: " + path.string());
      return std::nullopt;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer;
  }
}
