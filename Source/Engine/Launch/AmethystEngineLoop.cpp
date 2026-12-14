#include "AmethystPCH.h"
#include "AmethystEngineLoop.h"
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

    if (!m_Application.Initialize(m_EngineContext, BuildWindowSpecification()))
        return false;


    if (!m_EngineContext.Initialize())
        return false;

    m_GlobalEventListenerHandle = m_EngineContext.GetEventBroadcaster().AddListener([this](IEvent& Event) { OnEvent(Event); }, 100);

    m_AmethystGame = CreateGameInstance(m_EngineContext);
    if (!m_AmethystGame || !m_AmethystGame->Initialize())
        return false;

    m_FramePacer.Initialize(1.0f / TickRate, ResolveDefaultRenderIntervalSeconds());

    return true;
}

void CAmethystEngineLoop::Tick()
{
    // Since the game always runs at a fixed 240TPS, it sees this and not a traditional "time since the last tick/frame" delta time.
    constexpr float FixedDeltaTime = 1.0f / TickRate;

    m_FramePacer.WaitForNextDeadline();

    // Events are pumped every iteration so input is applied to the state as soon as possible.
    // However, the input state only "advances" (Pressed -> Held, Released -> Unknown, deltas reset) once per tick, after the game has had a chance to see it.
    m_Application.PumpMessages();

    if (m_FramePacer.IsTickDue())
    {
        m_EngineContext.GetInputSystem().BeginFrame();

        if (m_AmethystGame->Tick(FixedDeltaTime) == ETickResult::Exit)
            bIsShutdownRequested = true;

        m_EngineContext.GetInputSystem().EndFrame();

        m_FramePacer.OnTickExecuted();
    }

    if (m_FramePacer.IsRenderDue())
    {
        m_AmethystGame->Render();

        m_FramePacer.OnRenderExecuted();
    }

    m_EngineContext.SetFrameStats(m_FramePacer.GetFrameStats());
}

void CAmethystEngineLoop::Shutdown()
{
    ENGINE_LOG_INFO_TAG("Core", "Shutting down...");

    m_AmethystGame.reset();

    m_EngineContext.GetEventBroadcaster().RemoveListener(m_GlobalEventListenerHandle);
    m_EngineContext.Shutdown();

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

FWindowDescription CAmethystEngineLoop::BuildWindowSpecification() const
{
    FWindowDescription WindowDescription = {};

    if (m_CommandLine.Flag("windowed"))
        WindowDescription.WindowMode = EWindowMode::Windowed;

    if (m_CommandLine.Flag("windowedFullscreen"))
        WindowDescription.WindowMode = EWindowMode::WindowedFullscreen;

    if (m_CommandLine.Flag("fullscreen"))
        WindowDescription.WindowMode = EWindowMode::Fullscreen;

    if (m_CommandLine.Flag("vsync"))
        WindowDescription.bEnableVSync = true;

    if (m_CommandLine.Flag("novsync"))
        WindowDescription.bEnableVSync = false;

    if (WindowDescription.WindowMode == EWindowMode::Windowed || WindowDescription.WindowMode == EWindowMode::Fullscreen)
    {
        int32 CmdLineWindowWidth = 0;
        int32 CmdLineWindowHeight = 0;

        if (m_CommandLine.Value("ResolutionX", &CmdLineWindowWidth))
        {
            if (CmdLineWindowWidth > 0)
                WindowDescription.Width = CmdLineWindowWidth;
        }

        if (m_CommandLine.Value("ResolutionY", &CmdLineWindowHeight))
        {
            if (CmdLineWindowHeight > 0)
                WindowDescription.Height = CmdLineWindowHeight;
        }
    }

    return WindowDescription;
}

float CAmethystEngineLoop::ResolveDefaultRenderIntervalSeconds() const
{
    constexpr float FallbackRenderInterval = 240.0f;

    // TODO: (Ayydxn) Query the display refresh rate once a window exists, and prefer a user-set max FPS once a config file exists.
    return 1.0f / FallbackRenderInterval;
}
