#pragma once

#include "Application/Application.h"
#include "Core/FramePacer.h"
#include "Core/Game/AmethystGame.h"
#include "Core/Misc/CommandLine.h"
#include "Engine/EngineContext.h"

class CAmethystEngineLoop
{
public:
    bool PreInitialize(int32 ArgumentCount, char** Arguments);
    bool Initialize();
    void Tick();
    void Shutdown();

    bool IsShutdownRequested() const { return bIsShutdownRequested; }
public:
    static constexpr float TickRate = 240.0f;
private:
    void OnEvent(IEvent& Event);

    FWindowDescription BuildWindowSpecification() const;

    float ResolveDefaultRenderIntervalSeconds() const;
private:
    std::unique_ptr<CAmethystGame> m_AmethystGame;

    CEngineContext m_EngineContext;
    CApplication m_Application;
    CCommandLine m_CommandLine;
    CFramePacer m_FramePacer;

    CEventBroadcaster::FListenerHandle m_GlobalEventListenerHandle = 0;

    bool bIsShutdownRequested = false;
};
