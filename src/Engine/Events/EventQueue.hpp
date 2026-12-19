// | -------------------------------
#pragma once
// | -------------------------------
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <type_traits>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>
// | -------------------------------

namespace ENG
{
  class EventQueue;

  namespace Detail
  {
    /**
     * @brief Events and subscribers of one event type (type-erased part).
     *
     * Internal to EventQueue; one per event type, created on its first
     * Subscribe() / Publish() and kept until the queue is destroyed.
     */
    class EventChannelBase
    {
      public:
        virtual ~EventChannelBase() = default;

        /// @brief Moves the pending events to the delivering buffer (start of a pass).
        virtual void BeginPass(void) = 0;
        /// @brief Delivers the next event of the delivering buffer to every subscriber.
        virtual void DeliverNext(void) = 0;
        /// @brief Drops the pending events (not the subscribers).
        virtual void ClearPending(void) = 0;
        /// @brief Removes the subscriber @p id (safe while delivering).
        virtual void Unsubscribe(uint32_t id) = 0;
        /// @brief Number of active subscribers.
        virtual size_t SubscriberCount(void) const = 0;
    };
  }

  // | --------------------------------------------------------------------

  /**
   * @brief Handle of a subscription to an EventQueue (RAII).
   *
   * EventQueue::Subscribe() returns it. The subscription lasts while the
   * handle lives: when it is destroyed (or Reset()), the callback is not
   * called again. Keep it as a member of whoever listens, so the queue never
   * calls into an object that no longer exists.
   *
   * Move-only, like std::unique_ptr. If the queue is destroyed first, the
   * handle notices it and does nothing.
   *
   * @code
   * class Hud
   * {
   *   ENG::Subscription m_onCoin;
   *   void Listen(ENG::EventQueue& events)
   *   {
   *     m_onCoin = events.Subscribe<CoinPicked>([this](const CoinPicked& e) { m_coins += e.m_amount; });
   *   }
   * };
   * @endcode
   */
  class Subscription
  {
    public:
      /// @brief Empty handle (subscribed to nothing).
      Subscription() = default;
      /// @brief Unsubscribes.
      ~Subscription() { Reset(); }

      Subscription(const Subscription&)            = delete;
      Subscription& operator=(const Subscription&) = delete;

      /// @brief Takes over the subscription of @p other (which becomes empty).
      Subscription(Subscription&& other) noexcept;
      /// @brief Unsubscribes this one and takes over the one of @p other.
      Subscription& operator=(Subscription&& other) noexcept;

      /**
       * @brief Unsubscribes now (the callback is not called again).
       *
       * Safe from inside the callback itself. Does nothing on an empty handle.
       */
      void Reset(void);

      /// @brief Whether it is subscribed (not empty, and its queue still exists).
      bool IsActive(void) const { return m_channel && !m_alive.expired(); }

    private:
      friend class EventQueue;

      Subscription(std::weak_ptr<void> alive, Detail::EventChannelBase* channel, uint32_t id)
        : m_alive{std::move(alive)}, m_channel{channel}, m_id{id}
      {}

      std::weak_ptr<void>       m_alive;              ///< Expires when the queue is destroyed.
      Detail::EventChannelBase* m_channel = nullptr;  ///< Channel of the event type. Owned by the queue.
      uint32_t                  m_id      = 0;        ///< Subscriber ID inside the channel.
  };

  // | --------------------------------------------------------------------

  /**
   * @brief Deferred, typed event queue (observer pattern).
   *
   * Whoever causes something publishes an event (a plain struct) and does not
   * need to know who reacts; whoever is interested subscribes to that type.
   * Meant for what "happened" in the game (died, entered, finished, picked
   * up), not for the core logic of a system or for every state change.
   *
   * Deferred: Publish() only stores a copy of the event; Dispatch() delivers
   * them all, outside any pool loop, so a callback may add / remove pool
   * objects, create timers or request a scene change. Every Scene has one
   * (Scene::m_events, reached from an object with Object::GetEvents()) and
   * the Engine dispatches the current scene's once per frame, after
   * OnUpdate and before the pool push.
   *
   * Order is always the same: events in publish order (whatever their type),
   * and each one to its subscribers in subscribe order. An event published
   * by a callback is delivered in the same Dispatch(), in a later pass (at
   * most MAX_DISPATCH_PASSES; what is left waits for the next Dispatch() and
   * an error is logged once). Events carry ObjectIDs, never pool pointers:
   * the object may be gone when the event is delivered.
   *
   * Cost: per event type, the pending events live in their own vector that
   * keeps its memory between frames, so a steady stream of events does not
   * allocate. Fine for hundreds of events per frame; for per-object,
   * per-frame data (particles, bullets) use a system that walks an array.
   *
   * @code
   * struct CoinPicked { ENG::ObjectID m_who; int m_amount; };
   *
   * // Listener (keep the Subscription as a member):
   * m_onCoin = events.Subscribe<CoinPicked>([this](const CoinPicked& e) { m_coins += e.m_amount; });
   *
   * // Publisher (from a scene or from an object of its pool):
   * if (auto* events = GetEvents())
   *   events->Publish(CoinPicked{other, 1});
   * @endcode
   */
  class EventQueue
  {
    public:
      /// @brief Numbers of the last Dispatch() (debug UI).
      struct Stats
      {
        size_t m_delivered = 0;   ///< Events delivered (with or without subscribers).
        int    m_passes    = 0;   ///< Passes it took (more than 1 = events published by callbacks).
        size_t m_carried   = 0;   ///< Events left for the next Dispatch() (cascade limit hit).
      };

      /// @brief Most passes of one Dispatch() (callbacks may publish more events).
      static constexpr int MAX_DISPATCH_PASSES = 8;

      EventQueue();
      ~EventQueue();

      // Subscriptions point to the queue: it never moves.
      EventQueue(const EventQueue&)            = delete;
      EventQueue& operator=(const EventQueue&) = delete;
      EventQueue(EventQueue&&)                 = delete;
      EventQueue& operator=(EventQueue&&)      = delete;

      /**
       * @brief Subscribes @p callback to the events of type @p E.
       *
       * Subscribing while the queue dispatches is allowed: the callback gets
       * the events delivered after the current one.
       *
       * @tparam E Event type (a plain struct).
       * @param[in] callback Called with each event of type E, from Dispatch().
       * @return The subscription: it lasts while the handle lives (discarding
       *         it unsubscribes at once).
       */
      template <typename E, typename F>
      [[nodiscard]] Subscription Subscribe(F&& callback)
      {
        Channel<E>& channel = GetChannel<E>();
        const uint32_t id   = ++m_nextSubscriberId;
        channel.Add(id, std::function<void(const E&)>(std::forward<F>(callback)));
        return Subscription{m_alive, &channel, id};
      }

      /**
       * @brief Queues an event (delivered by the next Dispatch()).
       *
       * @tparam E Event type (deduced).
       * @param[in] event Event; stored by copy / move.
       */
      template <typename E>
      void Publish(E event)
      {
        using T = std::decay_t<E>;
        Channel<T>& channel = GetChannel<T>();
        channel.m_pending.push_back(std::move(event));
        m_order.push_back(&channel);
      }

      /**
       * @brief Delivers every pending event to its subscribers.
       *
       * The Engine calls it on the current scene's queue once per frame
       * (ScenesManager::DispatchCurrentEvents()). Not re-entrant: a call from
       * inside a callback is ignored (the events are delivered anyway, in the
       * next pass).
       */
      void Dispatch(void);

      /**
       * @brief Drops every pending event (subscribers stay).
       *
       * ScenesManager calls it on the scene that is left, so its events are
       * not delivered after its Destroy().
       */
      void Clear(void);

      /// @brief Number of events waiting for Dispatch().
      size_t GetPendingCount(void) const { return m_order.size(); }

      /// @brief Number of active subscribers, all types together.
      size_t GetSubscriberCount(void) const;

      /// @brief Number of event types seen (subscribed to or published).
      size_t GetTypeCount(void) const { return m_channels.size(); }

      /// @brief Numbers of the last Dispatch().
      const Stats& GetStats(void) const { return m_stats; }

    private:
      /// @brief Events and subscribers of the type E.
      template <typename E>
      class Channel final : public Detail::EventChannelBase
      {
        public:
          struct Subscriber
          {
            uint32_t                      m_id = 0;
            std::function<void(const E&)> m_callback;
            bool                          m_active = true;
          };

          void Add(uint32_t id, std::function<void(const E&)> callback)
          {
            // While delivering, m_subscribers is being walked: a push_back there
            // could move the callback that is running.
            auto& target = m_delivering ? m_added : m_subscribers;
            target.push_back({id, std::move(callback), true});
          }

          void BeginPass(void) override
          {
            m_inFlight.clear();
            std::swap(m_pending, m_inFlight);   // both keep their memory
            m_cursor = 0;
          }

          void DeliverNext(void) override
          {
            // Events published meanwhile go to m_pending, so this reference stays valid.
            const E& event = m_inFlight[m_cursor++];
            m_delivering   = true;
            // By index: a callback may subscribe (goes to m_added) or unsubscribe
            // (only marks it) while this runs.
            for (size_t i = 0; i < m_subscribers.size(); ++i)
              if (m_subscribers[i].m_active)
                m_subscribers[i].m_callback(event);
            m_delivering = false;

            if (m_removedWhileDelivering)
            {
              std::erase_if(m_subscribers, [](const Subscriber& s) { return !s.m_active; });
              m_removedWhileDelivering = false;
            }
            for (auto& s : m_added)
              m_subscribers.push_back(std::move(s));
            m_added.clear();
          }

          void ClearPending(void) override { m_pending.clear(); }

          void Unsubscribe(uint32_t id) override
          {
            for (auto& s : m_subscribers)
            {
              if (s.m_id != id)
                continue;
              if (m_delivering)
              {
                // It may be the running callback: destroy it after the delivery.
                s.m_active               = false;
                m_removedWhileDelivering = true;
              }
              else
              {
                std::erase_if(m_subscribers, [id](const Subscriber& sub) { return sub.m_id == id; });
              }
              return;
            }
            std::erase_if(m_added, [id](const Subscriber& sub) { return sub.m_id == id; });
          }

          size_t SubscriberCount(void) const override
          {
            size_t count = m_added.size();
            for (const auto& s : m_subscribers)
              count += s.m_active ? 1 : 0;
            return count;
          }

          std::vector<E> m_pending;   ///< Published, waiting for the next pass.

        private:
          std::vector<E>          m_inFlight;      ///< Being delivered in the current pass.
          size_t                  m_cursor = 0;    ///< Next event of m_inFlight to deliver.
          std::vector<Subscriber> m_subscribers;   ///< In subscribe order.
          std::vector<Subscriber> m_added;         ///< Subscribed while delivering.
          bool m_delivering             = false;
          bool m_removedWhileDelivering = false;
      };

      /// @brief The channel of type E, created on first use.
      template <typename E>
      Channel<E>& GetChannel(void)
      {
        auto& slot = m_channels[std::type_index(typeid(E))];
        if (!slot)
          slot = std::make_unique<Channel<E>>();
        return static_cast<Channel<E>&>(*slot);
      }

      /// @brief One channel per event type (stable addresses: subscriptions point to them).
      std::unordered_map<std::type_index, std::unique_ptr<Detail::EventChannelBase>> m_channels;

      /// @brief Channel of each pending event, in publish order (the event is the
      ///        next one of that channel).
      std::vector<Detail::EventChannelBase*> m_order;

      /// @brief The order being delivered in the current pass (keeps its memory).
      ///        Each entry stands for the next event of its channel's in-flight buffer.
      std::vector<Detail::EventChannelBase*> m_orderInFlight;

      /// @brief Subscriptions watch it to know whether the queue still exists.
      std::shared_ptr<void> m_alive;

      uint32_t m_nextSubscriberId = 0;       ///< Last subscriber ID given.
      Stats    m_stats;                      ///< Numbers of the last Dispatch().
      bool     m_dispatching        = false; ///< Dispatch() is running.
      bool     m_reportedCascade    = false; ///< The cascade limit was already logged.
  };
}
