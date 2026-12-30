#pragma once

// This header is private to the audio subsystem.
// It only contains whatever both CAudioEngine and CSound share.

#include "AudioClock.h"
#include "AudioDevice.h"
#include "AudioTypes.h"

#include <miniaudio.h>

#include <array>

inline constexpr uint32 AudioChannelCount = 2;
inline constexpr uint32 MaxOneShotVoices = 64;
inline constexpr uint32 AudioCategoryCount = static_cast<uint32>(EAudioCategory::Count);

struct FAudioMixer;
struct FSoundState;

struct FVoice
{
    FAudioDataRef AudioData;

    ma_audio_buffer_ref Buffer;
    ma_sound Sound;

    uint64 StartOrder = 0;

    bool bIsActive = false;

    FVoice() = default;
    FVoice(const FVoice&) = delete;
    FVoice& operator=(const FVoice&) = delete;

    void Release();

    bool IsFinished() const { return bIsActive && ma_sound_at_end(&Sound); }
};

struct FAudioMixer
{
    static inline FAudioMixer* Active = nullptr; // The running engine, which new sounds attach to.

    std::array<ma_sound_group, AudioCategoryCount> Categories;
    std::array<FVoice, MaxOneShotVoices> OneShotVoices;
    std::vector<FSoundState*> Sounds; // Every live CSound.

    std::unique_ptr<CAudioDevice> Device;

    FAudioConfig Config;
    CAudioTimeline Timeline;
    ma_log Logger;
    ma_engine Engine;

    uint64 NextStartOrder = 0;
    uint64 LastOpenMilliseconds = 0;

    static void RenderDevice(void* UserData, float* Output, uint32 FrameCount);

    void Mix(float* Output, uint64 FrameCount, uint64 TimestampNanoseconds);

    uint64 GetTimeFrames() const { return ma_engine_get_time_in_pcm_frames(&Engine); }
    uint32 GetSampleRate() const { return ma_engine_get_sample_rate(&Engine); }
    uint64 GetLatencyFrames() const { return static_cast<uint64>(Timeline.GetLatencySeconds() * GetSampleRate()); }

    bool CanPlay(const FAudioDataRef& AudioData) const;

    // Sets up a stopped voice through AudioData. The voice must be free.
    bool CreateVoice(FVoice& Voice, FAudioDataRef AudioData, EAudioCategory Category, uint64 StartFrame);
    void PlayOneShot(const FAudioDataRef& AudioData, EAudioCategory Category, float Volume);
};

struct FSoundState
{
    FSoundState(FAudioMixer* Mixer, std::vector<FSoundComponent> Components);
    ~FSoundState();

    std::vector<FSoundComponent> Components;
    std::vector<FVoice> Voices;

    std::unique_ptr<CAudioClock> Clock;

    FAudioMixer* Mixer; // Null if the sound couldn't be loaded, or the engine has shut down.

    ESoundState State = ESoundState::Stopped;

    float Volume = 1.0f;

    uint64 LengthFrames = 0;
    uint64 PositionFrames = 0; // Where playback started from, or where it's held while not playing.
    uint64 AnchorFrame = 0;    // The engine frame at which PositionFrames is heard.

    bool bIsLooping = false;

    uint64 GetLeadFrames() const;
    uint64 GetFrameAt(uint64 EngineFrame) const;
    double ToSeconds(uint64 Frames) const;
    double Wrap(double Seconds) const;

    void Start(uint64 FromFrame);
    void StartClock() const;
    void ReleaseVoices();
    void Stop();
    void Refresh(); // Marks a sound that has played out as stopped.
    void Detach();
};
