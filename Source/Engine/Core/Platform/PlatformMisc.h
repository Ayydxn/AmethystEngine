#pragma once

#include "GenericPlatformMisc.h"

#ifdef AMETHYST_PLATFORM_WIN64
    #include "Windows/WindowsPlatformMisc.h"
    using CPlatformMisc = CWindowsPlatformMisc;
#else
    #error "Missing implementation of CGenericPlatformMisc is available for the current platform!"
#endif
