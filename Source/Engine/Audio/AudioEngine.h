#pragma once

#include "AudioTypes.h"
#include "Core/CoreDefines.h"

#include <memory>
#include <span>

struct FAudioMixer; // Lets us keeps miniaudio out of this header.

class AMETHYST_API CAudioEngine
{
public:
    CAudioEngine();
    ~CAudioEngine();

    CAudioEngine(const CAudioEngine&) = delete;
    CAudioEngine& operator=(const CAudioEngine&) = delete;

    bool Initialize(const FAudioConfig& Config);
    void Tick() const;
    void Render(std::span<float> Output, uint64 TimestampNanoseconds) const; // Manual output only. Fills Output with interleaved stereo.
    void Shutdown();

    void SetCategoryVolume(EAudioCategory Category, float Volume) const;

    uint32 GetSampleRate() const;
private:
    std::unique_ptr<FAudioMixer> m_Mixer;
};
