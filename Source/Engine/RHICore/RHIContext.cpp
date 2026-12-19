#include "AmethystPCH.h"
#include "RHIContext.h"

#ifdef AMETHYST_PLATFORM_WIN64
    #include "D3D12RHI/D3D12Context.h"
#endif

std::unique_ptr<IRHIContext> CreateRHIContext(ERHIBackend RHIBackend)
{
    switch (RHIBackend)
    {
        case ERHIBackend::Vulkan: verifyEnginef(false, "Failed to create a RHI context! Vulkan isn't supported!") break;

        #ifdef AMETHYST_PLATFORM_WIN64
            case ERHIBackend::Direct3D11: verifyEnginef(false, "Failed to create a RHI context! DirectX 11 isn't supported!") break;
            case ERHIBackend::Direct3D12: return std::make_unique<CD3D12Context>();
        #endif

        case ERHIBackend::Metal: verifyEnginef(false, "Failed to create a RHI context! Metal isn't supported!") break;
    }

    verifyEnginef(false, "Failed to create a RHI context! An unknown/unsupported RHI backend was requested!")
    return nullptr;
}

std::string_view GetRHIBackendName(ERHIBackend RHIBackend)
{
    switch (RHIBackend)
    {
        case ERHIBackend::Vulkan: return "Vulkan";
        case ERHIBackend::Direct3D11: return "DirectX 11";
        case ERHIBackend::Direct3D12: return "DirectX 12";
        case ERHIBackend::Metal: return "Metal";
    }

    verifyEnginef(false, "Failed to get string for unknown/unsupported RHI backend!")
    return "Unknown RHI Backend";
}
