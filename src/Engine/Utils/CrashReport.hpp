// | -------------------------------
#pragma once
// | -------------------------------
#include <filesystem>
#include <string>
// | -------------------------------

/**
 * @brief What the player sees when the game cannot go on: a window with the error, and a
 *        file with the details in `<UserPath>/crash/`.
 *
 * LOG_FATAL ends here in every build type, and so does an exception nobody caught (after
 * InstallTerminateHandler(), which the Engine calls). The program is closed only when the
 * window is accepted.
 *
 * An invalid memory access (SIGSEGV) is not covered: nothing can be drawn safely from
 * there.
 */
namespace ENG::CrashReport
{
  /// @brief Folder of the reports, inside Path::UserPath. Created with the first report.
  inline constexpr const char* DIR = "crash";
  /// @brief How many of the last log messages a report includes (none in Release: no log).
  inline constexpr int LOG_LINES = 50;

  /// @brief Texts of the window, so a game can show them in its language.
  struct Texts
  {
    std::string m_title   = "Error";                                         ///< Title (the Engine sets the game's).
    std::string m_intro   = "The game found an error and has to close.";     ///< Before the error.
    std::string m_savedIn = "The details were saved in:";                    ///< Before the path of the report.
  };

  /// @brief The texts in use; change them before Engine::OnInit().
  Texts& GetTexts(void);

  /**
   * @brief Builds the text of a report: date, build, system, error and last log messages.
   *
   * @param[in] message What failed.
   * @param[in] where   Place in the code ("File.cpp:10, function"); empty = left out.
   */
  std::string BuildReport(const std::string& message, const std::string& where = {});

  /**
   * @brief Writes a report to `<UserPath>/crash/crash_<date>_<time>.txt`.
   *
   * Never replaces another report.
   *
   * @return Path of the file; empty if it could not be written.
   */
  std::filesystem::path WriteReport(const std::string& report);

  /**
   * @brief Writes the report, shows the window, waits until it is accepted and closes the
   *        program (std::abort).
   *
   * Use LOG_FATAL instead of calling it. It can be called from any thread; if two fail at
   * once only the first one is shown.
   */
  [[noreturn]] void Fatal(const std::string& message, const std::string& where = {});

  /// @brief Sends the exceptions nobody catches to Fatal().
  void InstallTerminateHandler(void);
}
