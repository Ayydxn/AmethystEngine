#include "AmethystPCH.h"
#include "TextureCache.h"
#include "Core/Logging/Logging.h"
#include "Core/Misc/Hash.h"
#include "Core/Misc/Paths.h"
#include "Utils/FileUtils.h"

#include <ktx.h>

namespace
{
    // TODO: (Ayydxn) Once we actually have Vulkan, use the named VkFormat enum constant.
    constexpr uint32 VulkanFormatRGBA8 = 37; // VK_FORMAT_R8G8B8A8_UNORM
    constexpr uint32 ZStandardLevel = 9;
    constexpr const char* MetadataKey = "AmethystCache";

    using FKtxTexturePointer = std::unique_ptr<ktxTexture2, void(*)(ktxTexture2*)>;

    void DestroyKTXTexture(ktxTexture2* Texture)
    {
        ktxTexture_Destroy(ktxTexture(Texture));
    }
}

uint64 CTextureCache::ComputeSourceHash(const std::span<const uint8> SourceContents)
{
    return HashBytesFNV1a(SourceContents);
}

std::filesystem::path CTextureCache::GetCacheFilepath(const std::filesystem::path& SourceFilepath)
{
    // We add the path to part of the filename so that two textures files with the same name, but located in different folders, don't share the same cache file.
    // It's also relative to the assets directory so that the cache doesn't get invalidated regardless of where the game is installed.
    std::filesystem::path RelativePath = SourceFilepath.lexically_normal().lexically_relative(CPaths::GetAssetsDirectory());
    if (RelativePath.empty())
        RelativePath = SourceFilepath.lexically_normal();

    const std::u8string PathString = RelativePath.generic_u8string();
    const uint64 PathHash = HashBytesFNV1a({ reinterpret_cast<const uint8*>(PathString.data()), PathString.size() });

    std::filesystem::path Filename = SourceFilepath.stem();
    Filename += "-" + std::to_string(PathHash) + "." + TEXTURE_CACHE_FILE_EXTENSION;

    return CPaths::GetTextureCacheDirectory() / Filename;
}

bool CTextureCache::TryLoad(const std::filesystem::path& CacheFilepath, const uint64 SourceHash, FTextureData& OutputTextureData)
{
    const std::vector<uint8> Contents = CFileUtils::ReadBinaryFile(CacheFilepath);

    const std::string RedactedCacheFilepath = CFileUtils::RedactUserFolderFromFilepath(CacheFilepath);

    if (Contents.empty())
    {
        ENGINE_LOG_DEBUG_TAG("Asset Manager", "No texture cache file found at '{}'", RedactedCacheFilepath);
        return false;
    }

    if (!Decode(Contents, SourceHash, OutputTextureData))
    {
        ENGINE_LOG_INFO_TAG("Asset Manager", "Texture cache file '{}' is out of date or unreadable! Rebuilding it...", RedactedCacheFilepath);
        return false;
    }

    ENGINE_LOG_DEBUG_TAG("Asset Manager", "Loaded texture from cache '{}' ({}x{})", RedactedCacheFilepath, OutputTextureData.Width, OutputTextureData.Height);
    return true;
}

void CTextureCache::Write(const std::filesystem::path& CacheFilepath, const std::span<const uint8> KTX2Contents)
{
    const std::string RedactedCacheFilepath = CFileUtils::RedactUserFolderFromFilepath(CacheFilepath);

    std::error_code Error;
    std::filesystem::create_directories(CacheFilepath.parent_path(), Error);

    // Write to a temporary file and rename it, so a crash part way through can't leave a truncated cache file behind.
    std::filesystem::path TemporaryFilepath = CacheFilepath;
    TemporaryFilepath += "." + std::to_string(std::hash<std::thread::id>{}(std::this_thread::get_id())) + ".tmp";

    std::ofstream FileWriter(TemporaryFilepath, std::ios::out | std::ios::binary);
    FileWriter.write(reinterpret_cast<const char*>(KTX2Contents.data()), static_cast<std::streamsize>(KTX2Contents.size()));
    FileWriter.close();

    if (!FileWriter.fail())
        std::filesystem::rename(TemporaryFilepath, CacheFilepath, Error);

    if (FileWriter.fail() || Error)
    {
        ENGINE_LOG_ERROR_TAG("Asset Manager", "Failed to write texture cache file '{}'!", RedactedCacheFilepath);

        std::filesystem::remove(TemporaryFilepath, Error);
    }

    ENGINE_LOG_DEBUG_TAG("Asset Manager", "Wrote texture cache file '{}' ({} KiB)", RedactedCacheFilepath, KTX2Contents.size() / 1024);
}

std::vector<uint8> CTextureCache::Encode(const FTextureData& PaddedTextureData, const uint64 SourceHash)
{
    ktxTextureCreateInfo KTXTextureCreateInfo = {};
    KTXTextureCreateInfo.vkFormat = VulkanFormatRGBA8;
    KTXTextureCreateInfo.baseWidth = PaddedTextureData.Width;
    KTXTextureCreateInfo.baseHeight = PaddedTextureData.Height;
    KTXTextureCreateInfo.baseDepth = 1;
    KTXTextureCreateInfo.numDimensions = 2;
    KTXTextureCreateInfo.numLevels = 1;
    KTXTextureCreateInfo.numLayers = 1;
    KTXTextureCreateInfo.numFaces = 1;

    ktxTexture2* RawTexture = nullptr;
    if (ktxTexture2_Create(&KTXTextureCreateInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &RawTexture) != KTX_SUCCESS)
        return {};

    const FKtxTexturePointer Texture(RawTexture, DestroyKTXTexture);

    if (ktxTexture_SetImageFromMemory(ktxTexture(RawTexture), 0, 0, 0, PaddedTextureData.Pixels.data(), PaddedTextureData.Pixels.size()) != KTX_SUCCESS)
        return {};

    ktxBasisParams BasisParameters = {};
    BasisParameters.structSize = sizeof(BasisParameters);
    BasisParameters.uastc = KTX_TRUE;
    BasisParameters.uastcFlags = KTX_PACK_UASTC_LEVEL_FASTEST;
    BasisParameters.threadCount = std::thread::hardware_concurrency() > 0 ? std::thread::hardware_concurrency() : 1;

    const FTextureCacheMetadata Metadata = { .SourceHash = SourceHash ^ CURRENT_TEXTURE_CACHE_VERSION,
        .ContentWidth = PaddedTextureData.ContentWidth,
        .ContentHeight = PaddedTextureData.ContentHeight
    };

    KTX_error_code ErrorCode = ktxTexture2_CompressBasisEx(RawTexture, &BasisParameters);
    if (ErrorCode == KTX_SUCCESS)
        ErrorCode = ktxTexture2_DeflateZstd(RawTexture, ZStandardLevel);

    if (ErrorCode == KTX_SUCCESS)
        ErrorCode = ktxHashList_AddKVPair(&RawTexture->kvDataHead, MetadataKey, sizeof(Metadata), &Metadata);

    if (ErrorCode != KTX_SUCCESS)
    {
        ENGINE_LOG_WARN_TAG("Asset Manager", "libktx failed to encode a texture: {}", ktxErrorString(ErrorCode));
        return {};
    }

    // libktx writes the file itself, so none of its memory or callbacks touch our code.
    std::error_code Error;
    const std::filesystem::path ScratchFilepath = std::filesystem::temp_directory_path(Error)
        / ("Amethyst-" + std::to_string(SourceHash) + "-" + std::to_string(std::hash<std::thread::id>{}(std::this_thread::get_id())) + "." +
            TEXTURE_CACHE_FILE_EXTENSION);

    const std::u8string ScratchPathUTF8 = ScratchFilepath.u8string(); // libktx expects UTF-8 paths

    std::vector<uint8> Result;
    if (ktxTexture2_WriteToNamedFile(RawTexture, reinterpret_cast<const char*>(ScratchPathUTF8.c_str())) == KTX_SUCCESS)
        Result = CFileUtils::ReadBinaryFile(ScratchFilepath);

    std::filesystem::remove(ScratchFilepath, Error);

    return Result;
}

bool CTextureCache::Decode(const std::span<const uint8> KTX2Contents, const uint64 SourceHash, FTextureData& OutputTextureData)
{
    ktxTexture2* RawTexture = nullptr;
    if (ktxTexture2_CreateFromMemory(KTX2Contents.data(), KTX2Contents.size(), KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &RawTexture) != KTX_SUCCESS)
        return false;

    const FKtxTexturePointer Texture(RawTexture, DestroyKTXTexture);

    unsigned int MetadataSize = 0;
    void* MetadataValue = nullptr;
    FTextureCacheMetadata TextureCacheMetadata;

    if (ktxHashList_FindValue(&RawTexture->kvDataHead, MetadataKey, &MetadataSize, &MetadataValue) != KTX_SUCCESS || MetadataSize != sizeof(TextureCacheMetadata))
        return false;

    std::memcpy(&TextureCacheMetadata, MetadataValue, sizeof(TextureCacheMetadata));

    if (TextureCacheMetadata.SourceHash != (SourceHash ^ CURRENT_TEXTURE_CACHE_VERSION))
        return false;

    if (!ktxTexture2_NeedsTranscoding(RawTexture) || ktxTexture2_TranscodeBasis(RawTexture, KTX_TTF_BC7_RGBA, 0) != KTX_SUCCESS)
        return false;

    ktx_size_t Offset = 0;
    if (ktxTexture_GetImageOffset(ktxTexture(RawTexture), 0, 0, 0, &Offset) != KTX_SUCCESS)
        return false;

    FTextureData TextureData;
    TextureData.Width = RawTexture->baseWidth;
    TextureData.Height = RawTexture->baseHeight;
    TextureData.ContentWidth = TextureCacheMetadata.ContentWidth;
    TextureData.ContentHeight = TextureCacheMetadata.ContentHeight;
    TextureData.Format = ETextureFormat::BC7;

    const ktx_uint8_t* ImageData = ktxTexture_GetData(ktxTexture(RawTexture)) + Offset;
    TextureData.Pixels.assign(ImageData, ImageData + ktxTexture_GetImageSize(ktxTexture(RawTexture), 0));

    if (!TextureData.IsValid() || TextureData.ContentWidth > TextureData.Width || TextureData.ContentHeight > TextureData.Height)
        return false;

    OutputTextureData = std::move(TextureData);

    return true;
}
