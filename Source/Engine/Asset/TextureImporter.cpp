#include "AmethystPCH.h"
#include "TextureImporter.h"
#include "TextureCache.h"
#include "Core/Logging/Logging.h"
#include "Utils/FileUtils.h"

#include <stb_image.h>

namespace
{
    // TODO: (Ayydxn) Query this from the active graphics API and use whatever value it gives us. Currently, this is DirectX 12's limit for 2D textures.
    constexpr int32 MaxTextureDimension = 16384;

    // BC7 textures need dimensions that are multiples of 4.
    // Edge pixels are repeated into the padding so that linear filtering at the image's edge doesn't blend in anything else.
    void PadToBlockSize(FTextureData& TextureData)
    {
        const uint32 PaddedWidth = (TextureData.Width + 3) & ~3u;
        const uint32 PaddedHeight = (TextureData.Height + 3) & ~3u;

        if (PaddedWidth == TextureData.Width && PaddedHeight == TextureData.Height)
            return;

        std::vector<uint8> Padded(GetTextureDataSize(TextureData.Format, PaddedWidth, PaddedHeight));

        for (uint32 Y = 0; Y < PaddedHeight; Y++)
        {
            const uint32 SourceY = Y < TextureData.Height ? Y : TextureData.Height - 1;
            const uint8* SourceRow = TextureData.Pixels.data() + static_cast<size_t>(SourceY) * TextureData.Width * 4;
            uint8* DestinationRow = Padded.data() + static_cast<size_t>(Y) * PaddedWidth * 4;

            std::memcpy(DestinationRow, SourceRow, static_cast<size_t>(TextureData.Width) * 4);

            for (uint32 X = TextureData.Width; X < PaddedWidth; X++)
                std::memcpy(DestinationRow + static_cast<size_t>(X) * 4, SourceRow + static_cast<size_t>(TextureData.Width - 1) * 4, 4);
        }

        TextureData.Width = PaddedWidth;
        TextureData.Height = PaddedHeight;
        TextureData.Pixels = std::move(Padded);
    }
}

FTextureData CTextureImporter::ImportFromFile(const std::filesystem::path& Filepath, const FTextureImportSettings& ImportSettings)
{
    const std::string DebugName = CFileUtils::RedactUserFolderFromFilepath(Filepath);

    const std::vector<uint8> FileContents = CFileUtils::ReadBinaryFile(Filepath);
    if (FileContents.empty())
    {
        ENGINE_LOG_ERROR_TAG("Asset Manager", "Failed to read texture file '{}'!", DebugName);
        return {};
    }

    FTextureData Result;

    if (!ImportSettings.bShouldCompress || ImportSettings.Filter == ETextureFilter::Nearest)
    {
        Result = ImportFromMemory(FileContents, DebugName);
        Result.Filter = ImportSettings.Filter;

        if (Result.IsValid())
            ENGINE_LOG_DEBUG_TAG("Asset Manager", "Loaded texture '{}' uncompressed ({}x{})", DebugName, Result.Width, Result.Height);

        return Result;
    }

    // The source file is hashed on every load, so an edited image rebuilds its cache.
    const uint64 SourceHash = CTextureCache::ComputeSourceHash(FileContents);
    const std::filesystem::path CacheFilepath = CTextureCache::GetCacheFilepath(Filepath);

    if (CTextureCache::TryLoad(CacheFilepath, SourceHash, Result))
        return Result;

    Result = ImportFromMemory(FileContents, DebugName);
    if (!Result.IsValid())
        return Result;

    ENGINE_LOG_INFO_TAG("Asset Manager", "Compressing texture '{}' ({}x{})...", DebugName, Result.Width, Result.Height);

    const std::chrono::time_point<std::chrono::steady_clock> CompressionStartTime = std::chrono::steady_clock::now();

    FTextureData PaddedTextureData = Result;
    PadToBlockSize(PaddedTextureData);

    FTextureData CompressedTextureData;
    const std::vector<uint8> KTX2Contents = CTextureCache::Encode(PaddedTextureData, SourceHash);

    if (KTX2Contents.empty() || !CTextureCache::Decode(KTX2Contents, SourceHash, CompressedTextureData))
    {
        ENGINE_LOG_WARN_TAG("Asset Manager", "Failed to compress texture '{}'! Using it uncompressed...", DebugName);
        return Result;
    }

    const std::chrono::milliseconds CompressionTime = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - CompressionStartTime);

    ENGINE_LOG_INFO_TAG("Asset Manager", "Compressed texture '{}' in {} ms ({} KiB -> {} KiB in memory)", DebugName, CompressionTime.count(),
        Result.Pixels.size() / 1024, CompressedTextureData.Pixels.size() / 1024);

    CTextureCache::Write(CacheFilepath, KTX2Contents);
    Result = std::move(CompressedTextureData);

    return Result;
}

FTextureData CTextureImporter::ImportFromMemory(const std::span<const uint8> FileContents, const std::string_view DebugName)
{
    if (FileContents.empty() || FileContents.size() > static_cast<size_t>(std::numeric_limits<int32>::max()))
    {
        ENGINE_LOG_ERROR_TAG("Asset Manager", "Texture '{}' is empty or too large to decode!", DebugName);
        return {};
    }

    const int32 FileSize = static_cast<int32>(FileContents.size());
    int32 Width = 0;
    int32 Height = 0;

    // Check the dimensions from the header before paying for a full decode.
    if (!stbi_info_from_memory(FileContents.data(), FileSize, &Width, &Height, nullptr))
    {
        ENGINE_LOG_ERROR_TAG("Asset Manager", "Failed to decode texture '{}': {}", DebugName, stbi_failure_reason());
        return {};
    }

    if (Width > MaxTextureDimension || Height > MaxTextureDimension)
    {
        ENGINE_LOG_ERROR_TAG("Asset Manager", "Texture '{}' is {}x{}, the limit is {}!", DebugName, Width, Height, MaxTextureDimension);
        return {};
    }

    const std::unique_ptr<stbi_uc, void(*)(void*)> PixelData(stbi_load_from_memory(FileContents.data(), FileSize, &Width, &Height, nullptr,
        STBI_rgb_alpha), stbi_image_free);

    if (!PixelData)
    {
        ENGINE_LOG_ERROR_TAG("Asset Manager", "Failed to decode texture '{}': {}", DebugName, stbi_failure_reason());
        return {};
    }

    FTextureData TextureData;
    TextureData.Width = TextureData.ContentWidth = static_cast<uint32>(Width);
    TextureData.Height = TextureData.ContentHeight = static_cast<uint32>(Height);
    TextureData.Format = ETextureFormat::RGBA8;
    TextureData.Pixels.assign(PixelData.get(), PixelData.get() + GetTextureDataSize(TextureData.Format, TextureData.Width, TextureData.Height));

    return TextureData;
}
