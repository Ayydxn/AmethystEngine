#pragma once

#include "RHITypes.h"

#include <span>

struct FRHIBackendInfo
{
    ERHIBackend Backend;
    const char* CommandLineFlag;
    bool bIsImplemented;
    bool bIsSupported;
};

class CRHIUtils
{
public:
    static std::span<const FRHIBackendInfo> GetRHIBackends();
    static ERHIBackend GetPlatformDefaultRHIBackend();

    static bool IsRHIBackendImplemented(ERHIBackend RHIBackend);
    static bool IsRHIBackendSupported(ERHIBackend RHIBackend);
    static bool IsRHIBackendUsable(ERHIBackend RHIBackend);
};
