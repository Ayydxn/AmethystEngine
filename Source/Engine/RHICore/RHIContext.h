#pragma once

#include "RHITypes.h"
#include "Application/Window.h"
#include "Config/RHIConfig.h"

#include <memory>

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

    virtual EPixelFormat GetBackBufferFormat() const = 0;
protected:
    IRHIContext() = default;
};

std::unique_ptr<IRHIContext> CreateRHIContext(ERHIBackend RHIBackend);
AMETHYST_API std::string_view GetRHIBackendName(ERHIBackend RHIBackend);
