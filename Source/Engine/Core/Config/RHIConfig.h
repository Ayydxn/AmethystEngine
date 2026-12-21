#pragma once

#include "Core/CoreTypes.h"

// This will definitely look a lot more advanced or not exist like this in the future once we are actually reading/writing game config files to/from disk.
// For now, this exists as an excuse to get things like the amount of frames we have in flight out of places like CD3D12Context.
struct FRHIConfig
{
    uint32 FramesInFlight = 3;
};
