#include "AmethystPCH.h"
#include "AudioImporter.h"
#include "Core/Logging/Logging.h"
#include "Core/Misc/Paths.h"
#include "Utils/FileUtils.h"

#include <miniaudio.h>
#include <extras/decoders/libvorbis/miniaudio_libvorbis.h>

namespace
{
    constexpr uint32 ChannelCount = 2;
    constexpr uint64 ChunkFrames = 16384;

    // Mods can supply their own audio, so both the file and what it decodes to are capped.
    constexpr uint64 MaxDurationSeconds = 20 * 60;
    constexpr uintmax_t MaxFileSize = 512ull * 1024 * 1024;
}

FAudioData CAudioImporter::ImportFromFile(const std::filesystem::path& Filepath, const uint32 TargetSampleRate)
{
    // Only the filename, as UTF-8. path::string() can throw on Windows for names outside the system code page.
    const std::string DebugName = CPaths::ToUTF8(Filepath.filename());

    std::error_code ErrorCode;
    const uintmax_t FileSize = std::filesystem::file_size(Filepath, ErrorCode);
    if (ErrorCode || FileSize > MaxFileSize)
    {
        ENGINE_LOG_ERROR_TAG("Audio", "Audio file '{}' either doesn't exist or is too large!", DebugName);
        return {};
    }

    const std::vector<uint8> FileContents = CFileUtils::ReadBinaryFile(Filepath);

    return ImportFromMemory(FileContents, TargetSampleRate, DebugName);
}

FAudioData CAudioImporter::ImportFromMemory(const std::span<const uint8> FileContents, const uint32 TargetSampleRate, const std::string_view DebugName)
{
    if (FileContents.empty() || TargetSampleRate == 0)
    {
        ENGINE_LOG_ERROR_TAG("Audio", "Audio '{}' is empty, unreadable or has no target sample rate!", DebugName);
        return {};
    }

    ma_decoding_backend_vtable* CustomBackends[] = { ma_decoding_backend_libvorbis };

    ma_decoder_config DecoderConfig = ma_decoder_config_init(ma_format_s16, ChannelCount, TargetSampleRate);
    DecoderConfig.ppCustomBackendVTables = CustomBackends;
    DecoderConfig.customBackendCount = 1;

    ma_decoder Decoder;

    ma_result Result = ma_decoder_init_memory(FileContents.data(), FileContents.size(), &DecoderConfig, &Decoder);
    if (Result != MA_SUCCESS)
    {
        ENGINE_LOG_ERROR_TAG("Audio", "Failed to decode audio '{}': {}", DebugName, ma_result_description(Result));
        return {};
    }

    // Read in chunks rather than trusting the length the file reports.
    const uint64 MaxFrames = MaxDurationSeconds * TargetSampleRate;

    FAudioData AudioData = {};
    AudioData.SampleRate = TargetSampleRate;
    AudioData.Channels = ChannelCount;

    std::vector<int16> Chunk(ChunkFrames * ChannelCount);
    ma_uint64 FramesRead = 0;

    do
    {
        Result = ma_decoder_read_pcm_frames(&Decoder, Chunk.data(), ChunkFrames, &FramesRead);

        AudioData.Samples.insert(AudioData.Samples.end(), Chunk.begin(), Chunk.begin() + static_cast<size_t>(FramesRead * ChannelCount));
        AudioData.FrameCount += FramesRead;
    }
    while (Result == MA_SUCCESS && FramesRead > 0 && AudioData.FrameCount <= MaxFrames);

    ma_decoder_uninit(&Decoder);

    if (AudioData.FrameCount > MaxFrames)
    {
        ENGINE_LOG_ERROR_TAG("Audio", "Audio '{}' is longer than the {} second limit!", DebugName, MaxDurationSeconds);
        return AudioData;
    }

    if ((Result != MA_SUCCESS && Result != MA_AT_END) || AudioData.FrameCount == 0)
    {
        ENGINE_LOG_ERROR_TAG("Audio", "Failed to decode audio '{}': {}", DebugName, ma_result_description(Result));
        return AudioData;
    }

    return AudioData;
}
