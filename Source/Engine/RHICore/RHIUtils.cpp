#include "AmethystPCH.h"
#include "RHIUtils.h"

namespace
{
    #ifdef AMETHYST_PLATFORM_WIN64
        constexpr ERHIBackend PlatformDefault = ERHIBackend::Direct3D12;
        constexpr bool bIsWindows = true, bIsLinux = false, bIsMac = false;
    #elif defined(AMETHYST_PLATFORM_LINUX)
        constexpr ERHIBackend PlatformDefault = ERHIBackend::Vulkan;
        constexpr bool bIsWindows = false, bIsLinux = true, bIsMac = false;
    #elif defined(AMETHYST_PLATFORM_MAC)
        constexpr ERHIBackend PlatformDefault = ERHIBackend::Metal;
        constexpr bool bIsWindows = false, bIsLinux = false, bIsMac = true;
    #else
        #error "No default RHI backend for the current platform!"
    #endif

    // If several of these command line flags are passed, the first usable row wins.
    constexpr FRHIBackendInfo RHIBackends[] =
    {
        // Backend                  Flag      Implemented  Supported
        { ERHIBackend::Vulkan,     "vulkan", false,      bIsWindows || bIsLinux },
        { ERHIBackend::Direct3D11, "d3d11",  false,      bIsWindows },
        { ERHIBackend::Direct3D12, "d3d12",  true,       bIsWindows },
        { ERHIBackend::Metal,      "metal",  false,      bIsMac }
    };

    const FRHIBackendInfo* FindRHIBackend(ERHIBackend RHIBackend)
    {
        for (const FRHIBackendInfo& RHIBackendInfo : RHIBackends)
        {
            if (RHIBackendInfo.Backend == RHIBackend)
                return &RHIBackendInfo;
        }

        verifyEnginef(false, "Unknown RHI backend!")
        return nullptr;
    }
}

std::span<const FRHIBackendInfo> CRHIUtils::GetRHIBackends()
{
    return RHIBackends;
}

ERHIBackend CRHIUtils::GetPlatformDefaultRHIBackend()
{
    return PlatformDefault;
}

bool CRHIUtils::IsRHIBackendImplemented(ERHIBackend RHIBackend)
{
    const FRHIBackendInfo* RHIBackendInfo = FindRHIBackend(RHIBackend);
    return RHIBackendInfo && RHIBackendInfo->bIsImplemented;
}

bool CRHIUtils::IsRHIBackendSupported(ERHIBackend RHIBackend)
{
    const FRHIBackendInfo* RHIBackendInfo = FindRHIBackend(RHIBackend);
    return RHIBackendInfo && RHIBackendInfo->bIsSupported;
}

bool CRHIUtils::IsRHIBackendUsable(ERHIBackend RHIBackend)
{
    return IsRHIBackendImplemented(RHIBackend) && IsRHIBackendSupported(RHIBackend);
}
