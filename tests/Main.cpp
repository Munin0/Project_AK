// | -------------------------------
// Entry point of the unit tests (doctest).
// | -------------------------------
#define DOCTEST_CONFIG_IMPLEMENT
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Services/ClockManager.hpp"
#include "Engine/Services/Services.hpp"
// | -------------------------------

int main(int argc, char** argv)
{
  // Object::GetRenderPosition reads the clock: give the tests one (no window needed).
  static ENG::ClockManager clock;
  ENG::Services::ProvideClock(&clock);

  doctest::Context context;
  context.applyCommandLine(argc, argv);
  return context.run();
}
