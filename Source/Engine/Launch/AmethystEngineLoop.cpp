#include "AmethystPCH.h"
#include "AmethystEngineLoop.h"

#include "Events/KeyboardEvents.h"
#include "Events/WindowEvents.h"
#include "Logging/Logging.h"

bool CAmethystEngineLoop::PreInitialize(int32 ArgumentCount, char** Arguments)
{
    m_CommandLine = CCommandLine(ArgumentCount, Arguments);

    CLogging::Initialize();

    return true;
}

bool CAmethystEngineLoop::Initialize()
{
    ENGINE_LOG_INFO_TAG("Core", "Initializing Amethyst Engine...");

    if (!m_Application.Initialize(m_EngineContext))
        return false;

    m_EngineContext.GetEventBroadcaster().AddListener([this](IEvent& Event) { OnEvent(Event); }, 100);

    m_AmethystGame = CreateGameInstance();
    if (!m_AmethystGame || !m_AmethystGame->Initialize())
        return false;

    m_FramePacer.Initialize(1.0 / TickRate, ResolveDefaultRenderIntervalSeconds());

    return true;
}

void CAmethystEngineLoop::Tick()
{
    // Since the game always runs at a fixed 240TPS, it sees this and not a traditional "time since the last tick/frame" delta time.
    constexpr float FixedDeltaTime = 1.0f / TickRate;

    m_FramePacer.WaitForNextDeadline();

    m_Application.PumpMessages();

    if (m_FramePacer.IsTickDue())
    {
        if (m_AmethystGame->Tick(FixedDeltaTime) == ETickResult::Exit)
            bIsShutdownRequested = true;

        m_FramePacer.OnTickExecuted();
    }

    if (m_FramePacer.IsRenderDue())
    {
        m_AmethystGame->Render();

        m_FramePacer.OnRenderExecuted();
    }
}

void CAmethystEngineLoop::Shutdown()
{
    ENGINE_LOG_INFO_TAG("Core", "Shutting down...");

    m_AmethystGame.reset();

    m_Application.Shutdown();

    CLogging::Shutdown();
}

void CAmethystEngineLoop::OnEvent(IEvent& Event)
{
    CEventDispatcher EventDispatcher(Event);
    EventDispatcher.Dispatch<CWindowCloseEvent>([this](CWindowCloseEvent&)
    {
        bIsShutdownRequested = true;
        return true;
    });
}

float CAmethystEngineLoop::ResolveDefaultRenderIntervalSeconds() const
{
    constexpr float FallbackRenderInterval = 240.0f;

    // TODO: (Ayydxn) Query the display refresh rate once a window exists, and prefer a user-set max FPS once a config file exists.
    return 1.0f / FallbackRenderInterval;
}
