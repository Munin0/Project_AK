// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Utils/Log.hpp"
// | -------------------------------
#include <cstdint>
#include <string>
#include <vector>
// | -------------------------------

TEST_CASE("Log: the macros write in Debug and do nothing in Release")
{
  std::vector<ENG::LogEntry> entries;
  const uint64_t next = ENG::Logger::Get().CopyEntriesSince(1, entries);
  entries.clear();

  int built = 0;
  auto message = [&built]() { ++built; return std::string("TestLog"); };
  LOG_INFO(message());
  LOG_DEBUG(message());
  LOG_ERROR(message());
  ENG::Logger::Get().CopyEntriesSince(next, entries);

#if defined(AK_ENABLE_LOG)
  CHECK(built == 3);
  REQUIRE(entries.size() == 3);
  CHECK(entries[0].m_message == "TestLog");
  CHECK(entries[2].m_level == ENG::LogLevel::ERROR);
#else
  CHECK(built == 0);   // the message is not even built
  CHECK(entries.empty());
#endif
}
