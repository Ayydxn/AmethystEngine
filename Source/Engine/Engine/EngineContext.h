#pragma once

#include "FramePacer.h"
#include "Core/CoreDefines.h"
#include "Events/EventBroadcaster.h"
#include "Input/InputSystem.h"

class AMETHYST_API CEngineContext
{
public:
    CEngineContext() = default;

    CEngineContext(const CEngineContext&) = delete;
    CEngineContext& operator=(const CEngineContext&) = delete;

    bool Initialize();
    void Shutdown();

    CEventBroadcaster& GetEventBroadcaster() { return m_EventBroadcaster; }
    CInputSystem& GetInputSystem() { return m_InputSystem; }
    const FFrameStats& GetFrameStats() const { return m_FrameStats; }
private:
    void SetFrameStats(const FFrameStats& FrameStats) { m_FrameStats = FrameStats; }
private:
    CEventBroadcaster m_EventBroadcaster;
    CInputSystem m_InputSystem;
    FFrameStats m_FrameStats;

    friend class CAmethystEngineLoop;
};
