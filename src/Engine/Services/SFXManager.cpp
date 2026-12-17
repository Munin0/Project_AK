// | -------------------------------
#include "SFXManager.hpp"
// | -------------------------------
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Path.hpp"
// | -------------------------------
#include "SDL3/SDL_error.h"
#include "SDL3_mixer/SDL_mixer.h"
// | -------------------------------
#include <algorithm>
#include <cstddef>
#include <string>
// | -------------------------------

namespace ENG
{
  void SFXManager::PlaySFX(const std::string& key)
  {
    auto it = m_sfx.find(key);
    if (it == m_sfx.end())
    {
      LOG_ERROR(" | << SFX not found >PlaySFX(): " + key);
      return;
    }
    auto& p = it->second;

    auto track = GetTrackFreeOrNew(p);

    if(!track)
      return;

    MIX_PlayTrack(track, 0);
  }

  bool SFXManager::LoadSFX(const std::string& path, const std::string& key, size_t maxTracksMemory)
  {
    if (m_sfx.contains(key))
    {
      // LOG_ERROR(" | << SFX cant load a sfx >LoadSFX(): " + key);
      return false;
    }
    auto pathComplete = Path::Get().AssetsPath / path;
    
    auto audio = MIX_LoadAudio(this->m_mixer, pathComplete.string().c_str(), false);
    if (!audio)
    {
      LOG_ERROR(std::string(" | << MIX_LoadAudio failed: ") + SDL_GetError());
      return false;
    }
    
    SFXPool p;
    p.m_audio = audio;
    p.m_maxTracksMemory = maxTracksMemory;
    m_sfx[key] = p;
    LOG_INFO(" | <<    ->"+pathComplete.string());
    return true;
  }

  float SFXManager::GetVolume(const std::string& key) const
  {
    auto it = m_sfx.find(key);
    if (it == m_sfx.end())
    {
      LOG_ERROR(" | << SFX not found >GetVolume(): " + key);
      return -1.0f;
    }
    return it->second.m_volume * 100.0f;
  }

  void SFXManager::SetMasterVolume(float volume)
  {
    m_masterVolume = std::clamp(volume, 0.0f, 100.0f) * 0.01f;
    if (m_mixer && !MIX_SetMixerGain(m_mixer, m_masterVolume))
      LOG_ERROR(std::string(" | << MIX_SetMixerGain failed: ") + SDL_GetError());
  }

  void SFXManager::SetVolume(const std::string& key, float volume)
  {
    auto it = m_sfx.find(key);
    if (it == m_sfx.end())
    {
      LOG_ERROR(" | << SFX not found >SetVolume(): " + key);
      return;
    }

    // Percent (0..100) -> SDL_mixer gain (0..1): never louder than the file.
    auto& pool    = it->second;
    pool.m_volume = std::clamp(volume, 0.0f, 100.0f) * 0.01f;

    // Tracks already in the pool (playing or idle) take the new volume too.
    for (auto* track : pool.m_tracksPool)
    {
      if (!MIX_SetTrackGain(track, pool.m_volume))
        LOG_ERROR(std::string(" | << MIX_SetTrackGain failed: ") + SDL_GetError());
    }
  }

  bool SFXManager::IsSFXLoaded(const std::string& key)
  {
    return m_sfx.contains(key);
  }

  bool SFXManager::UnloadSFX(const std::string& key)
  {
    auto it = m_sfx.find(key);
    if (it == m_sfx.end())
    {
      LOG_ERROR(" | << SFX not found >UnloadSFX(): " + key);
      return false;
    }

    // The tracks only point to the audio: destroy them first, then the audio.
    auto& pool = it->second;
    for (auto* track : pool.m_tracksPool)
    {
      MIX_StopTrack(track, 0);
      MIX_DestroyTrack(track);
    }
    MIX_DestroyAudio(pool.m_audio);

    m_sfx.erase(it);
    return true;
  }

  void SFXManager::Clear()
  {
    for (auto& [key, pool] : m_sfx)
    {
      for(auto* track : pool.m_tracksPool)
      {
        MIX_DestroyTrack(track);
      }
    }
    MIX_DestroyMixer(m_mixer);
    m_sfx.clear();
  }

  MIX_Track* SFXManager::GetTrackFreeOrNew(SFXPool& p)
  {
    for (auto* track : p.m_tracksPool)
    {
      if (!MIX_TrackPlaying(track))
        return track; 
    }

    if(p.m_tracksPool.size() < p.m_maxTracksMemory)
    {
      auto track = MIX_CreateTrack(this->m_mixer);
      if (!track)
      {
        LOG_ERROR(std::string(" | << MIX_CreateTrack failed: ") + SDL_GetError());
        return nullptr;
      }
      MIX_SetTrackAudio(track, p.m_audio);
      MIX_SetTrackGain(track,p.m_volume);
      p.m_tracksPool.push_back(track);
      return track;
    }

    auto* stolen = p.m_tracksPool[p.m_nextIndex];
    p.m_nextIndex = (p.m_nextIndex + 1) % p.m_tracksPool.size();

    MIX_StopTrack(stolen, 0);
    return stolen;  
  }

}

