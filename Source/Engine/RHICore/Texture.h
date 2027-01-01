#pragma once

#include "Core/CoreDefines.h"
#include "Core/CoreTypes.h"
#include "RHICore/RHIContext.h"

#include <memory>
#include <span>
#include <string_view>
#include <vector>
#include <glm/vec4.hpp>

enum class ETextureFormat : uint8
{
    None = 0,

    RGBA8,
    BC7, // 4x4 blocks of 16 bytes (1 byte per pixel)
    RGBA16Float
};

enum class ETextureFilter : uint8
{
    // Works fine with most kinds of art. Especially used with vector art like what FNF primarily uses.
    Linear,

    // Pixel art (like what makes up the entirety of Week 6) should use this exclusively.
    Nearest
};

std::string_view GetTextureFormatString(ETextureFormat Format);
uint64 GetTextureRowPitch(ETextureFormat Format, uint32 Width);
uint32 GetTextureRowCount(ETextureFormat Format, uint32 Height);
uint64 GetTextureDataSize(ETextureFormat Format, uint32 Width, uint32 Height);

struct FTextureDescription
{
    // Size of the GPU texture. Divide pixel coordinates by this to get UVs.
    uint32 Width = 1;
    uint32 Height = 1;

    // Size of the image within the texture. It's smaller than the texture if the import had to pad it.
    uint32 ContentWidth = 1;
    uint32 ContentHeight = 1;

    ETextureFormat Format = ETextureFormat::RGBA8;
    ETextureFilter Filter = ETextureFilter::Linear;

    // Only matters for render targets
    glm::vec4 ClearColor = { 0.0f, 0.0f, 0.0f, 1.0f };

    bool bIsRenderTarget = false;

    std::string_view DebugName = "Texture";
};

struct FTextureData
{
    uint32 Width = 0;
    uint32 Height = 0;
    uint32 ContentWidth = 0;
    uint32 ContentHeight = 0;
    ETextureFormat Format = ETextureFormat::None;
    ETextureFilter Filter = ETextureFilter::Linear;
    std::vector<uint8> Pixels;

    bool IsValid() const { return !Pixels.empty() && Pixels.size() == GetTextureDataSize(Format, Width, Height); }

    FTextureDescription GetDescription(std::string_view DebugName = "Texture") const
    {
        return {
            .Width = Width,
            .Height = Height,
            .ContentWidth = ContentWidth,
            .ContentHeight = ContentHeight,
            .Format = Format,
            .Filter = Filter,
            .DebugName = DebugName
        };
    }
};

class ITexture
{
public:
    virtual ~ITexture() = default;

    ITexture(const ITexture&) = delete;
    ITexture& operator=(const ITexture&) = delete;

    virtual void SetData(std::span<const uint8> Data) = 0;

    virtual uint32 GetDescriptorIndex() const = 0;

    uint32 GetWidth() const { return m_Width; }
    uint32 GetHeight() const { return m_Height; }
    uint32 GetContentWidth() const { return m_ContentWidth; }
    uint32 GetContentHeight() const { return m_ContentHeight; }
    ETextureFormat GetFormat() const { return m_Format; }
    ETextureFilter GetFilter() const { return m_Filter; }
    bool IsRenderTarget() const { return bIsRenderTarget; }
protected:
    ITexture() = default;
protected:
    ETextureFormat m_Format = ETextureFormat::None;
    ETextureFilter m_Filter = ETextureFilter::Linear;

    uint32 m_Width = 0;
    uint32 m_Height = 0;
    uint32 m_ContentWidth = 0;
    uint32 m_ContentHeight = 0;

    bool bIsRenderTarget = false;
};

std::shared_ptr<ITexture> CreateTexture(ERHIBackend RHIBackend, IRHIContext& RHIContext, const FTextureDescription& Description, std::span<const uint8> InitialData = {});
