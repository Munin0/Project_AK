// | -------------------------------
#include "TimerManager.hpp"
// | -------------------------------
#include "Engine/Services/TimeMode.hpp"
#include "Engine/Utils/Easing.hpp"
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Vector2.hpp"
// | -------------------------------
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>
// | -------------------------------

namespace ENG
{
  namespace // Private Methods for the TimerManager archive.
  {
    /// Shortest loop / delay used for "<= 0": ends on the next update.
    constexpr float MIN_DURATION = 1e-6f;
  }

  TimerID TimerManager::Add(Entry&& entry)
  {
    entry.m_id = m_nextId++;
    if (m_nextId == NULL_TIMER)   // wrapped around (4 billion timers): skip the null handle
      m_nextId = 1;
    const TimerID id = entry.m_id;
    (m_updating ? m_pending : m_entries).push_back(std::move(entry));
    return id;
  }

  TimerID TimerManager::After(float delay, Callback callback, const TimerOptions& options)
  {
    if (!callback)
    {
      LOG_ERROR(" | << TimerManager::After: no callback");
      return NULL_TIMER;
    }
    Entry e;
    e.m_time     = options.m_time;
    e.m_owner    = options.m_owner;
    e.m_duration = std::max(delay, MIN_DURATION);
    e.m_left     = 1;
    e.m_callback = std::move(callback);
    return Add(std::move(e));
  }

  TimerID TimerManager::Every(float interval, Callback callback, int count, const TimerOptions& options)
  {
    if (!callback || interval <= 0.0f)
    {
      LOG_ERROR(" | << TimerManager::Every: needs a callback and an interval > 0");
      return NULL_TIMER;
    }
    Entry e;
    e.m_time     = options.m_time;
    e.m_owner    = options.m_owner;
    e.m_duration = interval;
    e.m_left     = std::max(count, 0);
    e.m_callback = std::move(callback);
    return Add(std::move(e));
  }

  TimerID TimerManager::Tween(float duration, StepFn onStep, const TweenOptions& options)
  {
    if (!onStep)
    {
      LOG_ERROR(" | << TimerManager::Tween: no step function");
      return NULL_TIMER;
    }
    Entry e;
    e.m_tween    = true;
    e.m_time     = options.m_time;
    e.m_owner    = options.m_owner;
    e.m_delay    = std::max(options.m_delay, 0.0f);
    e.m_duration = std::max(duration, MIN_DURATION);
    e.m_left     = std::max(options.m_loops, 0);
    e.m_yoyo     = options.m_yoyo;
    e.m_ease     = options.m_ease;
    e.m_callback = options.m_onComplete;
    e.m_step     = std::move(onStep);
    // Start value at once, so the first frame does not show the old one.
    if (e.m_delay <= 0.0f)
      ApplyTween(e, 0.0f);
    return Add(std::move(e));
  }

  TimerID TimerManager::TweenFloat(float from, float to, float duration, StepFn onValue,
                                   const TweenOptions& options)
  {
    if (!onValue)
    {
      LOG_ERROR(" | << TimerManager::TweenFloat: no value function");
      return NULL_TIMER;
    }
    return Tween(duration,
                 [from, to, fn = std::move(onValue)](float t) { fn(from + (to - from) * t); },
                 options);
  }

  TimerID TimerManager::TweenVec2(const Vector2& from, const Vector2& to, float duration,
                                  Vec2Fn onValue, const TweenOptions& options)
  {
    if (!onValue)
    {
      LOG_ERROR(" | << TimerManager::TweenVec2: no value function");
      return NULL_TIMER;
    }
    return Tween(duration,
                 [from, to, fn = std::move(onValue)](float t)
                 { fn(Vector2{from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t}); },
                 options);
  }

  void TimerManager::ApplyTween(const Entry& e, float p)
  {
    // Yoyo: odd loops run backwards. The curve is applied to the direction's
    // progress, so a backward loop mirrors the forward one.
    const bool forward = !e.m_yoyo || (e.m_loop % 2 == 0);
    e.m_step(ApplyEase(e.m_ease, forward ? p : 1.0f - p));
  }

  void TimerManager::Advance(Entry& e, float dt)
  {
    if (e.m_tween && e.m_delay > 0.0f)
    {
      e.m_delay -= dt;
      if (e.m_delay > 0.0f)
        return;
      dt = -e.m_delay;   // what is left of the frame runs the tween
      e.m_delay = 0.0f;
    }

    e.m_elapsed += dt;
    int calls = 0;
    while (e.m_elapsed >= e.m_duration && !e.m_dead)
    {
      if (++calls > MAX_CALLS_PER_UPDATE)
      {
        e.m_elapsed = 0.0f;   // too far behind: drop the rest, like the fixed step
        break;
      }
      e.m_elapsed -= e.m_duration;
      const bool last = (e.m_left == 1);
      if (e.m_left > 1)
        --e.m_left;

      if (e.m_tween)
      {
        ApplyTween(e, 1.0f);   // the loop ends exactly on its target
        if (e.m_dead)
          return;              // the step cancelled it
        if (last)
        {
          e.m_dead = true;
          if (e.m_callback)
            e.m_callback();
          return;
        }
        ++e.m_loop;
      }
      else
      {
        if (last)
          e.m_dead = true;   // before the call: the callback may ask IsActive()
        e.m_callback();
      }
    }

    if (e.m_tween && !e.m_dead)
      ApplyTween(e, e.m_elapsed / e.m_duration);
  }

  void TimerManager::Update(float scaledDt, float unscaledDt)
  {
    m_updating = true;
    // By index: callbacks never touch m_entries' size (new timers go to m_pending).
    for (size_t i = 0; i < m_entries.size(); ++i)
    {
      Entry& e = m_entries[i];
      if (e.m_dead || e.m_paused)
        continue;
      const float dt = (e.m_time == TimeMode::Scaled) ? scaledDt : unscaledDt;
      if (dt <= 0.0f)
        continue;   // its clock is stopped (pause): nothing changes this frame
      Advance(e, dt);
    }
    m_updating = false;

    std::erase_if(m_entries, [](const Entry& e) { return e.m_dead; });
    for (Entry& e : m_pending)
      if (!e.m_dead)
        m_entries.push_back(std::move(e));
    m_pending.clear();
  }

  TimerManager::Entry* TimerManager::Find(TimerID id)
  {
    if (id == NULL_TIMER)
      return nullptr;
    for (Entry& e : m_entries)
      if (e.m_id == id && !e.m_dead)
        return &e;
    for (Entry& e : m_pending)
      if (e.m_id == id && !e.m_dead)
        return &e;
    return nullptr;
  }

  const TimerManager::Entry* TimerManager::Find(TimerID id) const
  {
    return const_cast<TimerManager*>(this)->Find(id);
  }

  bool TimerManager::Cancel(TimerID id)
  {
    Entry* e = Find(id);
    if (!e)
      return false;
    // Only marked: the entry may be the one running its callback right now.
    e->m_dead = true;
    if (!m_updating)
      std::erase_if(m_entries, [](const Entry& x) { return x.m_dead; });
    return true;
  }

  int TimerManager::CancelOwner(const void* owner)
  {
    if (!owner)
      return 0;
    int count = 0;
    for (auto* list : {&m_entries, &m_pending})
      for (Entry& e : *list)
        if (!e.m_dead && e.m_owner == owner)
        {
          e.m_dead = true;
          ++count;
        }
    if (!m_updating)
      std::erase_if(m_entries, [](const Entry& x) { return x.m_dead; });
    return count;
  }

  bool TimerManager::SetPaused(TimerID id, bool paused)
  {
    Entry* e = Find(id);
    if (!e)
      return false;
    e->m_paused = paused;
    return true;
  }

  bool TimerManager::IsActive(TimerID id) const
  {
    return Find(id) != nullptr;
  }

  float TimerManager::GetRemaining(TimerID id) const
  {
    const Entry* e = Find(id);
    if (!e)
      return 0.0f;
    return std::max(e->m_duration - e->m_elapsed, 0.0f) + std::max(e->m_delay, 0.0f);
  }

  size_t TimerManager::GetCount() const
  {
    size_t count = 0;
    for (auto* list : {&m_entries, &m_pending})
      for (const Entry& e : *list)
        if (!e.m_dead)
          ++count;
    return count;
  }

  void TimerManager::GetInfo(std::vector<Info>& out) const
  {
    out.clear();
    for (auto* list : {&m_entries, &m_pending})
      for (const Entry& e : *list)
        if (!e.m_dead)
          out.push_back({e.m_id, e.m_tween, e.m_time, e.m_paused,
                         std::max(e.m_duration - e.m_elapsed, 0.0f) + std::max(e.m_delay, 0.0f),
                         e.m_left, e.m_owner});
  }

  void TimerManager::Clear()
  {
    if (m_updating)
    {
      // Called from a callback: mark everything, Update() removes it at the end.
      for (Entry& e : m_entries)
        e.m_dead = true;
    }
    else
      m_entries.clear();
    m_pending.clear();
  }
}
