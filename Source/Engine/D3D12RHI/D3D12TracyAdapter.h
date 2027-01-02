#pragma once

#ifdef TRACY_ENABLE
    #include <tracy/TracyD3D12.hpp>

    #define AMETHYST_PROFILE_D3D12_ZONE(TracyContext, CommandList, Name) TracyD3D12Zone(TracyContext, CommandList, Name)
    #define AMETHYST_PROFILE_D3D12_NEW_FRAME(TracyContext) TracyD3D12NewFrame(TracyContext)
    #define AMETHYST_PROFILE_D3D12_COLLECT(TracyContext) TracyD3D12Collect(TracyContext)
#else
    #define AMETHYST_PROFILE_D3D12_ZONE(TracyContext, CommandList, Name) do { (void)(TracyContext); (void)(CommandList); (void)(Name); } while (0)
    #define AMETHYST_PROFILE_D3D12_NEW_FRAME(TracyContext) do { (void)(TracyContext); } while (0)
    #define AMETHYST_PROFILE_D3D12_COLLECT(TracyContext) do { (void)(TracyContext); } while (0)
#endif
