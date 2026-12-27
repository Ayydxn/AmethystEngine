#pragma once

#include "Platform/GenericPlatformMisc.h"

class CWindowsPlatformMisc final : public CGenericPlatformMisc
{
public:
    static std::string GetOperatingSystemVersion();
};
