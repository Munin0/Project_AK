// | -------------------------------
#include "EventQueue.hpp"
// | -------------------------------
#include "Engine/Utils/Log.hpp"
// | -------------------------------
#include <cstddef>
#include <memory>
#include <string>
#include <utility>
// | -------------------------------

namespace ENG
{
  // | --------------------- Subscription
  Subscription::Subscription(Subscription&& other) noexcept
    : m_alive{std::move(other.m_alive)}, m_channel{other.m_channel}, m_id{other.m_id}
  {
    other.m_channel = nullptr;
    other.m_id      = 0;
  }

  Subscription& Subscription::operator=(Subscription&& other) noexcept
  {
    if (this != &other)
    {
      Reset();
      m_alive         = std::move(other.m_alive);
      m_channel       = other.m_channel;
      m_id            = other.m_id;
      other.m_channel = nullptr;
      other.m_id      = 0;
    }
    return *this;
  }

  void Subscription::Reset(void)
  {
    // The channel only exists while its queue does.
    if (m_channel && !m_alive.expired())
      m_channel->Unsubscribe(m_id);
    m_alive.reset();
    m_channel = nullptr;
    m_id      = 0;
  }

  // | --------------------- EventQueue
  EventQueue::EventQueue()
    : m_alive{std::make_shared<char>(0)}
  {}

  // Subscriptions still alive see m_alive expire and do nothing.
  EventQueue::~EventQueue() = default;

  void EventQueue::Dispatch(void)
  {
    if (m_dispatching)
      return;   // called from a callback: the outer Dispatch() delivers them
    m_dispatching = true;
    m_stats       = {};

    while (!m_order.empty() && m_stats.m_passes < MAX_DISPATCH_PASSES)
    {
      ++m_stats.m_passes;

      // Take this pass's events; what callbacks publish goes to the next pass.
      m_orderInFlight.clear();
      std::swap(m_order, m_orderInFlight);
      for (auto& [type, channel] : m_channels)
        channel->BeginPass();

      for (Detail::EventChannelBase* channel : m_orderInFlight)
      {
        channel->DeliverNext();
        ++m_stats.m_delivered;
      }
    }

    // Cascade limit: the rest waits for the next frame (nothing is lost).
    m_stats.m_carried = m_order.size();
    if (m_stats.m_carried > 0 && !m_reportedCascade)
    {
      LOG_ERROR(" | << EventQueue: events still being published after " +
                std::to_string(MAX_DISPATCH_PASSES) + " passes (" +
                std::to_string(m_stats.m_carried) +
                " left for the next frame). A cycle of events? Logged once.");
      m_reportedCascade = true;
    }

    m_dispatching = false;
  }

  void EventQueue::Clear(void)
  {
    for (auto& [type, channel] : m_channels)
      channel->ClearPending();
    m_order.clear();
  }

  size_t EventQueue::GetSubscriberCount(void) const
  {
    size_t count = 0;
    for (const auto& [type, channel] : m_channels)
      count += channel->SubscriberCount();
    return count;
  }
}
