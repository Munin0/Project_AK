// | -------------------------------
#include "MusicManager.hpp"
// | -------------------------------
#include "Engine/Utils/Log.hpp"
#include "Engine/Utils/Path.hpp"
// | -------------------------------
#include "SDL3/SDL_error.h"
#include "SDL3/SDL_properties.h"
#include "SDL3_mixer/SDL_mixer.h"
// | -------------------------------
#include <algorithm>
#include <string>
// | -------------------------------

namespace ENG
{
  void MusicManager::PlayMusic(const std::string& key)
  {
    auto it = m_music.find(key);
    if (it == m_music.end())
    {
      LOG_ERROR( " | << Can't found music >PlayMusic(): " + key);
      return;
    }
    if (!m_current.empty())
      this->StopMusic(m_current);
    this->m_current = key;
    auto p = it->second;
    MIX_PlayTrack(p.track, p.options);
  }

  void MusicManager::StopMusic(const std::string& key)
  {
    auto it = m_music.find(key);
    if (it == m_music.end())
    {
      LOG_ERROR( " | << Can't find music >StopMusic(): " + key);
      return;
    }
    auto p = it->second; 
    MIX_StopTrack(p.track, 0);
  }

  bool MusicManager::LoadMusic(const std::string& path, const std::string& key, SDL_PropertiesID options)
  {
    if (m_music.contains(key))
    {
      // LOG_ERROR( " | << Can't load music, already loaded >LoadMusic(): " + key);
      return false;
    }

    auto pathComplete = Path::Get().AssetsPath / path;
    MusicTrack mT;
    mT.audio = MIX_LoadAudio(this->m_mixer, pathComplete.string().c_str(), false);
    if (!mT.audio)
    {
      LOG_ERROR(std::string(" | << MIX_LoadAudio failed: ") + SDL_GetError());
      return false;
    }
    mT.options = options;
    mT.track = MIX_CreateTrack(m_mixer);
    if (!mT.track)
    {
      LOG_ERROR(std::string(" | << MIX_CreateTrack failed: ") + SDL_GetError());
      MIX_DestroyAudio(mT.audio);
      return false;
    }
    MIX_SetTrackAudio(mT.track, mT.audio);

    m_music[key] = mT;
    LOG_INFO(" | <<    ->"+pathComplete.string());
    return true;
  }

  bool MusicManager::IsMusicLoaded(const std::string& key)
  {
    return m_music.contains(key);
  }

  bool MusicManager::UnloadMusic(const std::string& key)
  {
    auto it = m_music.find(key);
    if (it == m_music.end())
    {
      LOG_ERROR(" | << Can't find music >UnloadMusic(): " + key);
      return false;
    }

    // The track only points to the audio: destroy the track first, then the audio.
    auto& mT = it->second;
    MIX_StopTrack(mT.track, 0);
    MIX_DestroyTrack(mT.track);
    MIX_DestroyAudio(mT.audio);

    if (m_current == key)
      m_current.clear();
    m_music.erase(it);
    return true;
  }

  float MusicManager::GetVolume(const std::string& key) const
  {
    auto it = m_music.find(key);
    if (it == m_music.end())
    {
      LOG_ERROR(" | << Can't find music >GetVolume(): " + key);
      return -1.0f;
    }
    return it->second.volume * 100.0f;
  }

  void MusicManager::SetMasterVolume(float volume)
  {
    m_masterVolume = std::clamp(volume, 0.0f, 100.0f) * 0.01f;
    if (m_mixer && !MIX_SetMixerGain(m_mixer, m_masterVolume))
      LOG_ERROR(std::string(" | << MIX_SetMixerGain failed: ") + SDL_GetError());
  }

  void MusicManager::SetVolume(const std::string& key, float volume)
  {
    auto it = m_music.find(key);
    if (it == m_music.end())
    {
      LOG_ERROR(" | << Can't find music >SetVolume(): " + key);
      return;
    }

    // Percent (0..100) -> SDL_mixer gain (0..1): never louder than the file.
    auto& mT  = it->second;
    mT.volume = std::clamp(volume, 0.0f, 100.0f) * 0.01f;
    if (!MIX_SetTrackGain(mT.track, mT.volume))
      LOG_ERROR(std::string(" | << MIX_SetTrackGain failed: ") + SDL_GetError());
  }

  void MusicManager::Clear()
  {
    for (auto& [key, mT] : m_music)
    {
      MIX_DestroyTrack(mT.track);
    }
    MIX_DestroyMixer(m_mixer);
    m_music.clear();
  }
}

