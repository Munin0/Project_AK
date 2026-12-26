// | -------------------------------
#include "Log.hpp"
// | -------------------------------
#include "Engine/Utils/CrashReport.hpp"
// | -------------------------------
#include <algorithm>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <source_location>
#include <mutex>
#include <string>
#include <vector>
// | -------------------------------

namespace ENG
{
  // | Global state lives here, once (not in the header): with the engine as a shared
  // | library every module must see the same instance.
  Logger* Logger::m_instance = nullptr;

  Logger& Logger::Get()
  {
    if(!m_instance)
    {
      m_instance = new Logger();
    }
    return *m_instance;
  }

  void Logger::Log(LogLevel level, const std::string& message, const std::source_location& loc)
  {
    const std::string timestamp = GetTimestamp();
    const std::string file      = ShortPath(loc.file_name());
    const int         line      = static_cast<int>(loc.line());
    const std::string func      = loc.function_name();
    Record(level, timestamp, message, file, line);

    {
      // One message at a time on the console (Record has its own mutex).
      std::lock_guard lock(m_printMutex);
      switch (level)
      {
        case LogLevel::INFO:
          PrintInfo(timestamp, message);
          break;
        case LogLevel::DEBUG:
          PrintDebug(timestamp, message, file, line);
          break;
        case LogLevel::ERROR:
          PrintError(timestamp, message, file, line);
          break;
        case LogLevel::FATAL:
          PrintFatal(timestamp, message, file, line, func);
          break;
      }
    }
    // Without the mutex: other threads can still log while the window waits.
    if (level == LogLevel::FATAL)
      CrashReport::Fatal(message, file + ":" + std::to_string(line) + ", " + func);
  }

  void Logger::Record(LogLevel level, const std::string& ts, const std::string& msg, const std::string& file, int line)
  {
    std::lock_guard lock(m_historyMutex);
    m_history.push_back(LogEntry{m_nextSeq++, level, ts, msg, file, line});
    if (m_history.size() > HISTORY_SIZE)
      m_history.pop_front();
  }

  uint64_t Logger::CopyEntriesSince(uint64_t seq, std::vector<LogEntry>& out) const
  {
    std::lock_guard lock(m_historyMutex);
    if (m_history.empty())
      return std::max(seq, m_nextSeq);
    // Sequence numbers are consecutive in the history, so the start is an index.
    const uint64_t first = m_history.front().m_seq;
    for (std::size_t i = seq > first ? static_cast<std::size_t>(seq - first) : 0; i < m_history.size(); ++i)
      out.push_back(m_history[i]);
    return m_nextSeq;
  }

  std::string Logger::GetTimestamp()
  {
    // std::localtime shares a static buffer between threads: use the reentrant versions.
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buf[10];
    std::strftime(buf, sizeof(buf), "%H:%M:%S", &local);
    return buf;
  }

  std::string Logger::ShortPath(const char* fullPath)
  {
    std::string path(fullPath);
    const auto pos = path.find_last_of("/\\");
    return (pos != std::string::npos) ? path.substr(pos + 1) : path;
  }

  void Logger::PrintInfo(const std::string& ts, const std::string& msg) const
  {
    std::cout << DIM << "[" << ts << "] " << RESET << CYAN   << "[INFO]  " << RESET << WHITE  << PREFIX << msg << RESET  << "\n" << std::flush;
  }

  void Logger::PrintDebug(const std::string& ts, const std::string& msg, const std::string& file, int line) const 
  {
    std::cout << DIM << "[" << ts << "] " << RESET << YELLOW << "[DEBUG] " << RESET << WHITE  << PREFIX << msg << DIM    << "  (" << file << ":" << line << ")" << RESET  << "\n" << std::flush;
  }

  void Logger::PrintError(const std::string& ts, const std::string& msg, const std::string& file, int line) const
  {
    std::cerr << DIM << "[" << ts << "] " << RESET << RED << BOLD << "[ERROR] " << RESET << RED << PREFIX << msg << DIM << "  (" << file << ":" << line << ")" << RESET  << "\n";
  }

  void Logger::PrintFatal(const std::string& ts, const std::string& msg, const std::string& file, int line, const std::string& func) const
  {
    std::cerr << "\n"
      << RED_BG
      << "══════════════════════════════════════════════════"
      << RESET  << "\n"
      << RED_BG << BOLD
      << "  [FATAL]  ERROR ENGINE STOPPING  "
      << RESET  << "\n"
      << RED_BG
      << "══════════════════════════════════════════════════"
      << RESET  << "\n"
      << RED    << BOLD
      << "  Message  : " << RESET << RED << msg  << "\n"
      << RED    << BOLD
      << "  File     : " << RESET << file << ":" << line    << "\n"
      << RED    << BOLD
      << "  Function : " << RESET << func                   << "\n"
      << RED    << BOLD
      << "  Timestamp: " << RESET << ts                     << "\n"
      << RED_BG
      << "══════════════════════════════════════════════════"
      << RESET  << "\n\n";
  }

}
