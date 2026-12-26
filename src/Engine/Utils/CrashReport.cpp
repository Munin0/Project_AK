// | -------------------------------
#include "CrashReport.hpp"
// | -------------------------------
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Path.hpp"
// | -------------------------------
#include "SDL3/SDL_init.h"
#include "SDL3/SDL_messagebox.h"
#include "SDL3/SDL_platform.h"
#include "SDL3/SDL_stdinc.h"
#include "SDL3/SDL_video.h"
// | -------------------------------
#include <cstddef>
#include <cstdlib>
#include <ctime>
#include <exception>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <system_error>
#include <vector>
// | -------------------------------

namespace
{
  // | Global state lives here, once (not in the header): with the engine as a shared
  // | library every module must see the same instance.
  ENG::CrashReport::Texts s_texts;
  std::mutex              s_fatalMutex;           // never released: Fatal() does not return
  thread_local bool       s_inFatal = false;      // this thread failed again while reporting

  std::string FormatNow(const char* format)
  {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), format, &local);
    return buf;
  }

  const char* LevelName(ENG::LogLevel level)
  {
    switch (level)
    {
      case ENG::LogLevel::INFO:  return "INFO";
      case ENG::LogLevel::DEBUG: return "DEBUG";
      case ENG::LogLevel::ERROR: return "ERROR";
      case ENG::LogLevel::FATAL: return "FATAL";
    }
    return "";
  }

  // SDL takes UTF-8; path::string() is not UTF-8 on Windows.
  std::string ToUtf8(const std::filesystem::path& path)
  {
    const std::u8string text = path.u8string();
    return std::string(text.begin(), text.end());
  }

  [[noreturn]] void OnTerminate()
  {
    std::string message = "Unhandled error";
    if (const std::exception_ptr error = std::current_exception())
    {
      try { std::rethrow_exception(error); }
      catch (const std::exception& e) { message = std::string("Unhandled exception: ") + e.what(); }
      catch (...)                     { message = "Unhandled exception of an unknown type"; }
    }
    LOG_ERROR(message);
    ENG::CrashReport::Fatal(message);
  }
}

namespace ENG::CrashReport
{
  Texts& GetTexts(void)
  {
    return s_texts;
  }

  std::string BuildReport(const std::string& message, const std::string& where)
  {
    std::string report = s_texts.m_title + "\n\n";
    report += "Date:   " + FormatNow("%Y-%m-%d %H:%M:%S") + "\n";
    report += std::string("System: ") + SDL_GetPlatform() + "\n";
    report += "Error:  " + message + "\n";
    if (!where.empty())
      report += "Where:  " + where + "\n";

    std::vector<LogEntry> entries;
    Logger::Get().CopyEntriesSince(1, entries);
    if (entries.empty())
      return report;

    report += "\nLast messages:\n";
    const std::size_t count = static_cast<std::size_t>(LOG_LINES);
    for (std::size_t i = entries.size() > count ? entries.size() - count : 0; i < entries.size(); ++i)
      report += "[" + entries[i].m_time + "] [" + LevelName(entries[i].m_level) + "] " + entries[i].m_message + "\n";
    return report;
  }

  std::filesystem::path WriteReport(const std::string& report)
  {
    // The error may be that Path itself could not be created: asking for it would fail again.
    if (!Path::IsCreated())
      return {};

    const std::filesystem::path dir = Path::Get().UserPath / DIR;
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    if (ec)
      return {};

    const std::string name = "crash_" + FormatNow("%Y-%m-%d_%H-%M-%S");
    std::filesystem::path file = dir / (name + ".txt");
    for (int i = 2; std::filesystem::exists(file, ec); ++i)
      file = dir / (name + "_" + std::to_string(i) + ".txt");

    std::ofstream out(file, std::ios::out | std::ios::binary);
    out << report;
    out.close();
    if (!out)
      return {};
    return file;
  }

  void Fatal(const std::string& message, const std::string& where)
  {
    if (s_inFatal)
      std::abort();
    s_inFatal = true;
    // Another thread that fails meanwhile waits here: the first one closes the program.
    s_fatalMutex.lock();

    const std::filesystem::path file = WriteReport(BuildReport(message, where));

    std::string text = s_texts.m_intro + "\n\n" + message;
    if (!file.empty())
      text += "\n\n" + s_texts.m_savedIn + "\n" + ToUtf8(file);

    // Over the game's window if there is one (it may be fullscreen); SDL only allows it
    // from the thread that created it. It works without SDL_Init, and blocks until accepted.
    SDL_Window* parent = nullptr;
    if (SDL_WasInit(SDL_INIT_VIDEO) && SDL_IsMainThread())
    {
      if (SDL_Window** windows = SDL_GetWindows(nullptr))
      {
        parent = windows[0];
        SDL_free(windows);
      }
    }
    const bool shown = SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, s_texts.m_title.c_str(), text.c_str(), parent);
    // With the video started SDL only tries its driver, and Wayland's needs zenity
    // installed. Without the video it tries them all (X11 draws its own window).
    if (!shown && SDL_WasInit(SDL_INIT_VIDEO) && SDL_IsMainThread())
    {
      SDL_QuitSubSystem(SDL_INIT_VIDEO);
      SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, s_texts.m_title.c_str(), text.c_str(), nullptr);
    }
    std::abort();
  }

  void InstallTerminateHandler(void)
  {
    std::set_terminate(OnTerminate);
  }
}
