#pragma once

#include "LaunchEngineLoop.h"
#include "Application/Application.h"
#include "Core/FramePacer.h"
#include "Core/Game/AmethystGame.h"
#include "Core/Misc/CommandLine.h"
#include "Engine/EngineContext.h"

class CAmethystEngineLoop
{
public:
    bool PreInitialize(int32 ArgumentCount, char** Arguments);
    bool Initialize(CreateGameInstanceFunction CreateGameInstanceFunc);
    void Tick();
    void Shutdown();

    bool IsShutdownRequested() const { return bIsShutdownRequested; }
public:
    static constexpr float TickRate = 240.0f;
private:
    void OnEvent(IEvent& Event);

    FWindowDescription BuildWindowDescription() const;

    float ResolveDefaultRenderIntervalSeconds() const;
    ERHIBackend ResolveRHIBackend(); // TODO: (Ayydxn) Remove from this class. Should be handled by some sort of game settings class.
private:
    static constexpr uint32 FramesToPresentBeforeShowingWindow = 2;

    std::unique_ptr<CAmethystGame> m_AmethystGame;
    std::unique_ptr<CRenderer2D> m_Renderer2D;
    std::unique_ptr<CSceneRenderer> m_SceneRenderer;
    std::unique_ptr<CUIRenderer> m_UIRenderer;

    CEngineContext m_EngineContext;
    CApplication m_Application;
    CCommandLine m_CommandLine;
    CFramePacer m_FramePacer;

    std::optional<ERHIBackend> m_SelectedRHIBackend = std::nullopt;

    CEventBroadcaster::FListenerHandle m_GlobalEventListenerHandle = 0;

    uint32 m_PresentedFrameCount = 0;

    bool bIsWindowMinimized = false;
    bool bIsShutdownRequested = false;
};
