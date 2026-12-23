#pragma once

#include "RHICore/Texture.h"

#include <filesystem>
#include <span>
#include <string_view>

struct FTextureImportSettings
{
    // Compress to BC7 and cache the result as KTX2. Turn off for anything that must stay lossless.
    bool bShouldCompress = true;

    // Nearest textures are never compressed, whatever bShouldCompress says, so pixel art stays exact.
    ETextureFilter Filter = ETextureFilter::Linear;
};

class AMETHYST_API CTextureImporter
{
public:
    static FTextureData ImportFromFile(const std::filesystem::path& Filepath, const FTextureImportSettings& ImportSettings = {});
    static FTextureData ImportFromMemory(std::span<const uint8> FileContents, std::string_view DebugName);
};
