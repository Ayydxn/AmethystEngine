#pragma once

#include "RHITypes.h"
#include "Application/Window.h"
#include "Config/RHIConfig.h"

#include <memory>

// In the case of laptops, this refers to the discrete GPU since the integrated GPU has its memory shared with the CPU.
struct FVideoMemoryStatistics
{
    uint64 UsageBytes = 0;     // Everything the current game process is using, including what the allocator didn't create (like the swap chain).
    uint64 BudgetBytes = 0;    // What the OS currently lets this process use.
    uint64 AllocatedBytes = 0; // Live allocations made through the engine's GPU memory allocator.
    uint64 ReservedBytes = 0;  // Memory the allocator holds for those allocations, including unused space.
    uint32 AllocationCount = 0;
};

class IRHIContext
{
public:
    virtual ~IRHIContext() = default;

    IRHIContext(const IRHIContext&) = delete;
    IRHIContext& operator=(const IRHIContext&) = delete;

    virtual bool Initialize(const FRHIConfig& RHIConfig, const FNativeWindowHandle& NativeWindowHandle, uint32 InitialWindowWidth, uint32 InitialWindowHeight,
        bool bRequestVSync) = 0;
    virtual void Destroy() = 0;

    virtual void WaitIdle() = 0;

    virtual void OnWindowResized(uint32 NewWidth, uint32 NewHeight) = 0;

    virtual FVideoMemoryStatistics GetVideoMemoryStatistics() const = 0;
    virtual EPixelFormat GetBackBufferFormat() const = 0;
protected:
    IRHIContext() = default;
};

std::unique_ptr<IRHIContext> CreateRHIContext(ERHIBackend RHIBackend);
AMETHYST_API std::string_view GetRHIBackendName(ERHIBackend RHIBackend);
