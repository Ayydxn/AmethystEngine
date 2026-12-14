#pragma once

#include "Core/CoreDefines.h"
#include "Engine/EngineContext.h"

union SDL_Event;

class AMETHYST_API CApplication
{
public:
    bool Initialize(CEngineContext& EngineContext);
    void Shutdown();

    void PumpMessages();
private:
    // Returns true if a gamepad event was received and handled, false otherwise.
    bool HandleGamepadEvent(const SDL_Event& Event, uint64 CaptureTimestampNs) const;
private:
    CEngineContext* m_EngineContext = nullptr;
};
