#pragma once

#include "Audio/AudioTypes.h"
#include "Core/CoreDefines.h"

#include <filesystem>
#include <span>
#include <string_view>

class AMETHYST_API CAudioImporter
{
public:
    // Decodes a WAV, FLAC, MP3 or Ogg Vorbis file to stereo at TargetSampleRate. Returns invalid data on failure.
    static FAudioData ImportFromFile(const std::filesystem::path& Filepath, uint32 TargetSampleRate);

    static FAudioData ImportFromMemory(std::span<const uint8> FileContents, uint32 TargetSampleRate, std::string_view DebugName);
};
