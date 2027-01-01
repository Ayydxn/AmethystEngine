#include "AmethystPCH.h"
#include "Texture.h"

#ifdef AMETHYST_PLATFORM_WIN64
    #include "D3D12RHI/D3D12Texture.h"
#endif

std::string_view GetTextureFormatString(ETextureFormat Format)
{
    switch (Format)
    {
        case ETextureFormat::None:  return "None";
        case ETextureFormat::RGBA8: return "RGBA8";
        case ETextureFormat::BC7:   return "BC7";
        case ETextureFormat::RGBA16Float: return "RGBA16Float";
    }

    verifyEnginef(false, "Failed to get string for unknown/undefined texture format!")
    return {};
}

uint64 GetTextureRowPitch(const ETextureFormat Format, const uint32 Width)
{
    switch (Format)
    {
        case ETextureFormat::None:  break;
        case ETextureFormat::RGBA8: return static_cast<uint64>(Width) * 4;
        case ETextureFormat::BC7:   return static_cast<uint64>((Width + 3) / 4) * 16;
        case ETextureFormat::RGBA16Float: return static_cast<uint64>(Width) * 8;
    }

    verifyEnginef(false, "Failed to get the row pitch of an unknown/undefined texture format!")
    return 0;
}

uint32 GetTextureRowCount(const ETextureFormat Format, const uint32 Height)
{
    return Format == ETextureFormat::BC7 ? (Height + 3) / 4 : Height;
}

uint64 GetTextureDataSize(const ETextureFormat Format, const uint32 Width, const uint32 Height)
{
    return GetTextureRowPitch(Format, Width) * GetTextureRowCount(Format, Height);
}

std::shared_ptr<ITexture> CreateTexture(ERHIBackend RHIBackend, IRHIContext& RHIContext, const FTextureDescription& Description, std::span<const uint8> InitialData)
{
    switch (RHIBackend)
    {
        case ERHIBackend::Vulkan: verifyEnginef(false, "Failed to create a texture! Vulkan isn't supported!") break;

        #ifdef AMETHYST_PLATFORM_WIN64
            case ERHIBackend::Direct3D11: verifyEnginef(false, "Failed to create a texture! DirectX 11 isn't supported!") break;

            case ERHIBackend::Direct3D12:
            {
                auto& D3D12Context = dynamic_cast<CD3D12Context&>(RHIContext);

                return std::make_shared<CD3D12Texture>(D3D12Context, Description, InitialData);
            }
        #endif
        case ERHIBackend::Metal: verifyEnginef(false, "Failed to create a texture! Metal isn't supported!") break;
    }

    verifyEnginef(false, "Failed to create a texture! An unknown/unsupported RHI backend was requested!")
    return nullptr;
}
