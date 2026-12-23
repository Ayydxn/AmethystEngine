#pragma once

#include "RHICore/Texture.h"

#include <filesystem>
#include <span>

#define TEXTURE_CACHE_FILE_EXTENSION "aetc" // aetc -> Amethyst Engine Texture Cache

// Bump this whenever padding, encoder settings or the stored metadata change.
#define CURRENT_TEXTURE_CACHE_VERSION 1

struct FTextureCacheMetadata
{
    uint64 SourceHash = 0;
    uint32 ContentWidth = 0;
    uint32 ContentHeight = 0;
};

class CTextureCache
{
public:
    static uint64 ComputeSourceHash(std::span<const uint8> SourceContents);
    static std::filesystem::path GetCacheFilepath(const std::filesystem::path& SourceFilepath);

    static bool TryLoad(const std::filesystem::path& CacheFilepath, uint64 SourceHash, FTextureData& OutputTextureData);
    static void Write(const std::filesystem::path& CacheFilepath, std::span<const uint8> KTX2Contents);

    static std::vector<uint8> Encode(const FTextureData& PaddedTextureData, uint64 SourceHash);
    static bool Decode(std::span<const uint8> KTX2Contents, uint64 SourceHash, FTextureData& OutputTextureData);
};
