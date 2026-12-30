#pragma once

#include "AudioTypes.h"
#include "Core/CoreDefines.h"

#include <memory>

struct FSoundState;

// Represents basically any sort of audio from something as simple as a UI sound effect to a gameplay sound.
// Creating null instances isn't possible and sounds that fail to load will just be silent.
class AMETHYST_API CSound
{
public:
    static std::unique_ptr<CSound> CreateFromFile(const std::filesystem::path& Filepath, EAudioCategory Category = EAudioCategory::SoundEffects);
    static std::unique_ptr<CSound> CreateFromComponents(const std::vector<FSoundComponentFile>& ComponentFiles);

    // For audio that has already been decoded at the engine's sample rate.
    static std::unique_ptr<CSound> CreateFromData(FAudioDataRef AudioData, EAudioCategory Category = EAudioCategory::SoundEffects);
    static std::unique_ptr<CSound> CreateFromData(std::vector<FSoundComponent> Components);

    ~CSound();

    CSound(const CSound&) = delete;
    CSound& operator=(const CSound&) = delete;

    // Starts or resumes. Does nothing if already playing.
    void Play() const;
    void Pause() const;
    void Stop() const; // Also rewinds.
    void Seek(double Seconds) const;

    // Fire and forget: overlaps with itself and can't be controlled afterward.
    // This only works for sounds that are made up of a single component.
    void PlayOneShot(float Volume = 1.0f) const;

    void SetVolume(float Volume) const;
    void SetComponentVolume(uint32 ComponentIndex, float Volume);
    void SetLooping(bool bLooping) const; // Single-component sounds only.

    bool IsValid() const;
    bool IsLooping() const;
    bool IsPlaying() const { return GetState() == ESoundState::Playing; }

    ESoundState GetState() const;
    double GetDurationSeconds() const;

    // The position heard at a moment on the SDL_GetTicksNS() clock. Negative during a lead-in.
    // Judge inputs with their own timestamps. Scroll with the version that never goes backwards.
    double GetTimeSeconds(uint64 TimestampNanoseconds) const;
    double GetScrollTimeSeconds(uint64 TimestampNanoseconds) const;
private:
    CSound();
private:
    std::unique_ptr<FSoundState> m_State;
};
