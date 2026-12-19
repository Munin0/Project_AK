// | -------------------------------
#include "doctest/doctest.h"
// | -------------------------------
#include "Engine/Events/EventQueue.hpp"
// | -------------------------------
#include <string>
#include <vector>
// | -------------------------------

namespace
{
  struct Hit   { int m_value; };
  struct Death { int m_who; };
}

TEST_CASE("EventQueue: deferred, in publish order across types")
{
  ENG::EventQueue q;
  std::vector<std::string> log;
  auto a = q.Subscribe<Hit>([&](const Hit& e) { log.push_back("hit" + std::to_string(e.m_value)); });
  auto b = q.Subscribe<Death>([&](const Death& e) { log.push_back("death" + std::to_string(e.m_who)); });

  q.Publish(Hit{1});
  q.Publish(Death{7});
  q.Publish(Hit{2});
  CHECK(log.empty());                 // Publish only queues
  CHECK(q.GetPendingCount() == 3);
  q.Dispatch();
  CHECK(log == std::vector<std::string>{"hit1", "death7", "hit2"});
  CHECK(q.GetPendingCount() == 0);
}

TEST_CASE("EventQueue: Subscription is RAII and Reset works inside its own callback")
{
  ENG::EventQueue q;
  int count = 0;
  ENG::Subscription once;
  once = q.Subscribe<Hit>([&](const Hit&) { ++count; once.Reset(); });
  {
    auto scoped = q.Subscribe<Hit>([&](const Hit&) { count += 100; });
    q.Publish(Hit{0});
    q.Dispatch();
  }
  CHECK(count == 101);
  q.Publish(Hit{0});
  q.Dispatch();
  CHECK(count == 101);   // both gone
}

TEST_CASE("EventQueue: cascades are delivered in later passes, up to the limit")
{
  ENG::EventQueue q;
  int seen = 0;
  auto s = q.Subscribe<Hit>([&](const Hit& e) {
    ++seen;
    q.Publish(Hit{e.m_value + 1});   // endless chain
  });
  q.Publish(Hit{0});
  q.Dispatch();
  CHECK(seen == ENG::EventQueue::MAX_DISPATCH_PASSES);
  CHECK(q.GetStats().m_passes == ENG::EventQueue::MAX_DISPATCH_PASSES);
  CHECK(q.GetStats().m_carried == 1);
  q.Clear();
  CHECK(q.GetPendingCount() == 0);
}
