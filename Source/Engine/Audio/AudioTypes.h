#pragma once

#include "Core/CoreTypes.h"

#include <filesystem>
#include <memory>
#include <vector>

enum class EAudioCategory : uint8
{
    // Controls everything below it
    Master,

    // General sound effects like UI sounds
    SoundEffects,

    // Any and all in-game like main menu and gameplay songs
    Music,

    // The individual voices for each character in a given song
    Voices,

    // Not an actual category. This is for getting the amount of categories that we have.
    Count
};

enum class EAudioOutput : uint8
{
    Device,

    // Nothing is played. The owner pulls the mix with CAudioEngine::Render
    Manual
};

enum class ESoundState : uint8
{
    Playing,
    Paused,
    Stopped
};

// Fully decoded, interleaved 16-bit PCM.
struct FAudioData
{
    std::vector<int16> Samples;
    uint32 SampleRate = 0;
    uint32 Channels = 2;
    uint64 FrameCount = 0;

    bool IsValid() const { return FrameCount > 0; }
};

using FAudioDataRef = std::shared_ptr<const FAudioData>;

struct FAudioConfig
{
    EAudioOutput Output = EAudioOutput::Device;

    float AudioOffsetSeconds = 0.0f;

    uint32 RequestedPeriodFrames = 0; // 0 lets the backend choose.
    uint32 ManualSampleRate = 48000;

    bool bUseExclusiveMode = false;
};

// One audio track of a CSound. All components of a sound start, pause and seek together.
struct FSoundComponent
{
    FAudioDataRef AudioData;

    EAudioCategory Category = EAudioCategory::Master;

    float Volume = 1.0f;
};

// The same, for a component that still has to be loaded.
struct FSoundComponentFile
{
    std::filesystem::path Filepath;

    EAudioCategory Category = EAudioCategory::Master;

    float Volume = 1.0f;
};
