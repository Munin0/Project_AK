// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Utils/CrashReport.hpp"
// | -------------------------------
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <source_location>
#include <string>
#include <vector>
// | -------------------------------
// AK_ENABLE_LOG comes from CMake: Debug and RelWithDebInfo, never Release. Without it the
// macros write nothing and do not evaluate the message (the code is still compiled, so a
// variable only used in a message gives no warning). LOG_FATAL works in every build type: it
// shows the error to the player and closes the program (CrashReport.hpp).
#if defined(AK_ENABLE_LOG)
#define LOG_INFO(msg)  ENG::Logger::Get().Log(ENG::LogLevel::INFO,  msg, std::source_location::current())
#define LOG_DEBUG(msg) ENG::Logger::Get().Log(ENG::LogLevel::DEBUG, msg, std::source_location::current())
#define LOG_ERROR(msg) ENG::Logger::Get().Log(ENG::LogLevel::ERROR, msg, std::source_location::current())
#define LOG_FATAL(msg) ENG::Logger::Get().Log(ENG::LogLevel::FATAL, msg, std::source_location::current())
#else
#define AK_LOG_DISCARD(level, msg) if (false) ENG::Logger::Get().Log(level, msg)
#define LOG_INFO(msg)  do { AK_LOG_DISCARD(ENG::LogLevel::INFO,  msg); } while (false)
#define LOG_DEBUG(msg) do { AK_LOG_DISCARD(ENG::LogLevel::DEBUG, msg); } while (false)
#define LOG_ERROR(msg) do { AK_LOG_DISCARD(ENG::LogLevel::ERROR, msg); } while (false)
#define LOG_FATAL(msg) ENG::CrashReport::Fatal(msg)
#endif
// | -------------------------------

namespace ENG
{
  /**
   * @brief Severity levels supported by the Logger.
   */
  enum class LogLevel
  {
    INFO,   ///< General information about the normal flow of the engine.
    DEBUG,  ///< Diagnostic messages useful during development.
    ERROR,  ///< An error occurred, but the engine keeps running.
    FATAL   ///< Unrecoverable error. It is shown to the player and the engine is closed.
  };
  /**
   * @brief One message kept in the Logger history (see Logger::CopyEntriesSince()).
   */
  struct LogEntry
  {
    uint64_t    m_seq   = 0;                ///< Order of the message, from 1; never reused.
    LogLevel    m_level = LogLevel::INFO;   ///< Severity.
    std::string m_time;                     ///< Timestamp (HH:MM:SS).
    std::string m_message;                  ///< Text of the message.
    std::string m_file;                     ///< Short file name of the call site.
    int         m_line  = 0;                ///< Line of the call site.
  };

  /**
   * @brief Console logger of the engine.
   *
   * Logger is a singleton that prints colored messages to the console. Each
   * message is printed with a timestamp and a severity level. DEBUG, ERROR
   * and FATAL messages also include the source file and line of the call
   * site, and FATAL messages include the calling function name as well.
   *
   * The call site information is captured automatically through
   * std::source_location, so callers only need to pass the level and the
   * message.
   *
   * It also keeps the last HISTORY_SIZE messages in memory (from the start
   * of the program), so a reader such as the debug UI console can show them;
   * it asks for the new ones with CopyEntriesSince(). Log() can be called
   * from any thread. Messages are written bare (`LOG_ERROR("Shader not found")`):
   * the console adds PREFIX itself. Each one is flushed, so it is seen at once (and not
   * lost in a crash) also when the output goes to a file or a pipe.
   *
   * Release builds have no log: the LOG_* macros write nothing there (see AK_ENABLE_LOG
   * above), so use them and never Logger::Log() directly. LOG_FATAL still shows its message
   * to the player, so write it for them: what failed and, if possible, what to do.
   *
   * Usage:
   * @code
   * LOG_INFO("Engine started");
   * @endcode
   *
   * @note The class is not copyable or assignable.
   */
  class Logger
  {
    public:
      /**
       * @brief Returns the global Logger instance.
       * @return Reference to the singleton instance.
       */
      static Logger& Get();
      /// @brief Copying is not allowed: there is a single Logger instance.
      Logger(const Logger&)            = delete;
      /// @brief Assignment is not allowed: there is a single Logger instance.
      Logger& operator=(const Logger&) = delete;
      /**
       * @brief Prints a message with the given severity level.
       *
       * Main entry point of the Logger. It builds the timestamp and the
       * short file name, then redirects to the print function that matches
       * the level.
       *
       * @param[in] level   Severity of the message.
       * @param[in] message Text to print.
       * @param[in] loc     Source location of the call. Filled in
       *                    automatically with the call site; do not pass it
       *                    manually.
       *
       * @warning A message with LogLevel::FATAL closes the engine (CrashReport::Fatal()).
       */
      void Log(LogLevel level, const std::string& message, const std::source_location& loc = std::source_location::current());

      /**
       * @brief Put before every INFO / DEBUG / ERROR message on the console (callers do
       *        not write it). The history (CopyEntriesSince) keeps the bare message.
       */
      static constexpr const char* PREFIX = " | << ";

      /// @brief How many messages the history keeps; the oldest ones are dropped.
      static constexpr std::size_t HISTORY_SIZE = 2000;

      /**
       * @brief Appends to @p out the messages of the history from @p seq on.
       *
       * Messages already dropped from the history are skipped.
       *
       * @code
       * uint64_t next = 1;
       * std::vector<LogEntry> entries;
       * next = Logger::Get().CopyEntriesSince(next, entries);   // every frame: only the new ones
       * @endcode
       *
       * @param[in]     seq First sequence number wanted (1 = everything kept).
       * @param[in,out] out Where the messages are appended.
       * @return The sequence number to ask for next time.
       */
      uint64_t CopyEntriesSince(uint64_t seq, std::vector<LogEntry>& out) const;
    private:
      /// @brief Adds a message to the history (thread-safe).
      void Record(LogLevel level, const std::string& ts, const std::string& msg, const std::string& file, int line);

      /// @brief Default constructor. Private: the instance is managed through Get().
      Logger() = default;
      /**
       * @brief Returns the current local time of the machine as text.
       * @return The timestamp, formatted as a string.
       */
      std::string GetTimestamp();
      /**
       * @brief Shortens a full file path to its last section.
       *
       * Removes the directories from the path and keeps only the file name.
       *
       * @param[in] fullPath Full path, as given by std::source_location::file_name().
       * @return The file name without its directories.
       */
      std::string ShortPath(const char* fullPath);
      /**
       * @brief Prints an INFO message.
       *
       * @param[in] ts  Timestamp of the message.
       * @param[in] msg Text to print.
       */
      void PrintInfo(const std::string& ts, const std::string& msg) const;
      /**
       * @brief Prints a DEBUG message.
       *
       * @param[in] ts   Timestamp of the message.
       * @param[in] msg  Text to print.
       * @param[in] file Short name of the source file that emitted the message.
       * @param[in] line Line of the source file that emitted the message.
       */
      void PrintDebug(const std::string& ts, const std::string& msg, const std::string& file, int line) const;
      /**
       * @brief Prints an ERROR message.
       *
       * @param[in] ts   Timestamp of the message.
       * @param[in] msg  Text to print.
       * @param[in] file Short name of the source file that emitted the message.
       * @param[in] line Line of the source file that emitted the message.
       */
      void PrintError(const std::string& ts, const std::string& msg, const std::string& file, int line) const;
      /**
       * @brief Prints a FATAL message (Log() closes the engine after it).
       *
       * @param[in] ts   Timestamp of the message.
       * @param[in] msg  Text to print.
       * @param[in] file Short name of the source file that emitted the message.
       * @param[in] line Line of the source file that emitted the message.
       * @param[in] func Name of the function that emitted the message.
       */
      void PrintFatal(const std::string& ts, const std::string& msg, const std::string& file, int line, const std::string& func) const;
    private:
      /// @brief Pointer to the global Logger instance. nullptr while no instance exists.
      static Logger* m_instance;

      mutable std::mutex   m_historyMutex;  ///< Guards m_history and m_nextSeq.
      std::mutex           m_printMutex;    ///< Keeps the console lines of two threads from mixing.
      std::deque<LogEntry> m_history;       ///< Last HISTORY_SIZE messages, oldest first.
      uint64_t             m_nextSeq = 1;   ///< Sequence number of the next message.
    public:
      /// @name Text colors (ANSI escape codes)
      /// @{
      const char* RESET   = "\033[0m";   ///< Resets all colors and styles.
      const char* WHITE   = "\033[37m";  ///< White text.
      const char* CYAN    = "\033[36m";  ///< Cyan text.
      const char* YELLOW  = "\033[33m";  ///< Yellow text.
      const char* RED     = "\033[31m";  ///< Red text.
      const char* BOLD    = "\033[1m";   ///< Bold style.
      const char* DIM     = "\033[2m";   ///< Dimmed (faint) style.
      /// @}

      /// @name Background colors (ANSI escape codes)
      /// @{
      const char* RED_BG  = "\033[41;97;1m"; ///< Red background with bold bright white text.
      /// @}
  };
}
