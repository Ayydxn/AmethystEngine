#pragma once

#include "Window.h"
#include "Core/CoreDefines.h"
#include "Engine/EngineContext.h"

#include <memory>

union SDL_Event;

class AMETHYST_API CApplication
{
public:
    bool Initialize(CEngineContext& EngineContext, EWindowSurfaceType WindowSurfaceType, const FWindowDescription& WindowDescription = FWindowDescription());
    void Shutdown();

    void PumpMessages();

    CWindow& GetWindow() const { return *m_Window; }
private:
    // Returns true if a gamepad event was received and handled, false otherwise.
    bool HandleGamepadEvent(const SDL_Event& Event, uint64 CaptureTimestampNs) const;
private:
    std::unique_ptr<CWindow> m_Window;

    CEngineContext* m_EngineContext = nullptr;
};
