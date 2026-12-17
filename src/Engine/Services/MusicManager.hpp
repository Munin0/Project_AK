// | -------------------------------
#pragma once
// | -------------------------------
#include "Engine/Services/KeyHash.hpp"
#include "SDL3/SDL_audio.h"
#include "SDL3/SDL_properties.h"
#include "SDL3_mixer/SDL_mixer.h"
// | -------------------------------
#include <cstddef>
#include <functional>
#include <stdlib.h>
#include <string>
#include <unordered_map>
// | -------------------------------

namespace ENG
{
  /**
   * @brief A loaded music track and its playback settings.
   *
   * Groups the SDL_mixer objects needed to play a piece of music, plus its
   * volume and play options.
   */
  struct MusicTrack
  {
    /// @brief Audio data loaded from the music file.
    MIX_Audio* audio;
    /// @brief SDL_mixer track used to play the audio.
    MIX_Track* track;
    /// @brief SDL_mixer gain of the track (0..1). 1.0 is the original volume.
    float volume = 1.0f;
    /// @brief SDL properties with the options used to play the track
    ///        (for example, looping). 0 means default options.
    SDL_PropertiesID options = 0;
  };

  /**
   * @brief Loads, plays and controls the music of the game.
   *
   * MusicManager creates an SDL_mixer mixer on the default playback device
   * and keeps every loaded music track under a string key, so it can be
   * played, stopped and adjusted by name.
   *
   * Usage:
   * @code
   * music.Init();
   * music.LoadMusic("theme.ogg", "theme");
   * music.PlayMusic("theme");
   * @endcode
   */
  class MusicManager
  {
    public:
      /**
       * @brief Plays a loaded music track.
       *
       * @param[in] key Key the music was loaded with.
       */
      void PlayMusic(const std::string& key);

      //Resume

      //Pause


      /**
       * @brief Stops a music track that is playing.
       *
       * @param[in] key Key the music was loaded with.
       */
      void StopMusic(const std::string& key);
      /**
       * @brief Loads a music file and stores it under a key.
       *
       * @param[in] path    Path of the music file to load.
       * @param[in] key     Key used to refer to this music in the other
       *                    functions of the manager.
       * @param[in] options SDL properties with the options used to play the
       *                    track (for example, looping). 0 means default
       *                    options.
       * @return true if the music was loaded; false if the key was already
       *         loaded or the audio or its track could not be created
       *         (nothing is stored then).
       */
      bool LoadMusic(const std::string& path, const std::string& key, SDL_PropertiesID options = 0);
      /**
       * @brief Sets the volume of a music track.
       *
       * @param[in] key    Key the music was loaded with.
       * @param[in] volume New volume in percent, clamped to 0..100.
       *                   100 is the original volume of the file.
       */
      void SetVolume(const std::string& key, float volume);
      /**
       * @brief Returns the volume of a music track.
       *
       * @param[in] key Key the music was loaded with.
       * @return The current volume in percent (0..100), or -1 if the key
       *         is not loaded.
       */
      float GetVolume(const std::string& key) const;
      /**
       * @brief Sets the master volume: scales every music track of this manager.
       *
       * Applied on the manager's mixer, so it multiplies the per-key volume
       * (SetVolume()) instead of replacing it. Kept in eng.json by the Engine.
       *
       * @param[in] volume Volume in percent, clamped to 0..100.
       */
      void SetMasterVolume(float volume);
      /**
       * @brief Returns the master volume.
       * @return The master volume in percent (0..100).
       */
      float GetMasterVolume(void) const { return m_masterVolume * 100.0f; }
      /**
       * @brief Tells whether a music track is loaded.
       *
       * @param[in] key Key to look for.
       * @return true if a music track was loaded with that key, false otherwise.
       */
      bool IsMusicLoaded(const std::string& key);
      /**
       * @brief Unloads one music track and frees its audio data.
       *
       * Stops the track if it is playing, destroys it and calls
       * MIX_DestroyAudio(). If it was the current music, GetCurrentMusic()
       * becomes empty. Use it to drop music that is no longer needed (e.g.
       * when leaving a level); load it again with LoadMusic() to play it.
       *
       * @param[in] key Key the music was loaded with.
       * @return true if the music was loaded and has been removed.
       */
      bool UnloadMusic(const std::string& key);
      /**
       * @brief Releases the loaded music.
       *
       * Any key loaded before this call must be loaded again with
       * LoadMusic() before it can be played.
       */
      void Clear();
      /**
       * @brief Creates the mixer on the default playback device.
       *
       * Must be called before loading or playing any music. The SDL audio
       * subsystem and SDL_mixer must be initialized beforehand.
       *
       * @warning The result is not checked: if the mixer cannot be created,
       *          the internal mixer stays as nullptr and no error is reported.
       */
      void Init(void)
      {
        m_mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
      }

      std::string GetCurrentMusic(void) const { return this->m_current;}
    private:
      /// @brief SDL_mixer mixer used to play the music. nullptr until Init() is called.
      MIX_Mixer* m_mixer = nullptr;
      float      m_masterVolume = 1.0f;   ///< Master volume (gain 0..1) of the mixer.
      /// @brief Loaded music tracks, indexed by key.
      std::unordered_map<std::string, MusicTrack, StringHash, std::equal_to<>> m_music;
      /// @brief Current music on play
      std::string m_current = "";
  };
}
