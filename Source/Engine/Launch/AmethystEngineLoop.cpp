#include "AmethystPCH.h"
#include "AmethystEngineLoop.h"
#include "Events/WindowEvents.h"
#include "Logging/Logging.h"
#include "Misc/Paths.h"
#include "Platform/PlatformMisc.h"
#include "Utils/FileUtils.h"

namespace
{
    EWindowSurfaceType GetRHIBackendFromWindowSurfaceType(ERHIBackend RHIBackend)
    {
        switch (RHIBackend)
        {
            case ERHIBackend::Vulkan:
                return EWindowSurfaceType::Vulkan;

            case ERHIBackend::Direct3D11:
            case ERHIBackend::Direct3D12:
                return EWindowSurfaceType::External;

            case ERHIBackend::Metal:
                return EWindowSurfaceType::Metal;
        }

        return EWindowSurfaceType::External;
    }
}

bool CAmethystEngineLoop::PreInitialize(int32 ArgumentCount, char** Arguments)
{
    m_CommandLine = CCommandLine(ArgumentCount, Arguments);

    CPaths::Initialize(m_CommandLine);
    CLogging::Initialize();

    ENGINE_LOG_INFO_TAG("IO", "Resolved assets directory: '{}'", CFileUtils::RedactUserFolderFromFilepath(CPaths::GetAssetsDirectory()));
    ENGINE_LOG_INFO_TAG("IO", "Resolved game directory: '{}'", CFileUtils::RedactUserFolderFromFilepath(CPaths::GetGameDirectory()));

    return true;
}

bool CAmethystEngineLoop::Initialize(CreateGameInstanceFunction CreateGameInstanceFunc)
{
    ENGINE_LOG_INFO_TAG("Core", "Initializing Amethyst Engine...");
    ENGINE_LOG_INFO_TAG("Core", "Operating System: {}", CPlatformMisc::GetOperatingSystemVersion());

    ResolveRHIBackend();

    if (!m_Application.Initialize(m_EngineContext, GetRHIBackendFromWindowSurfaceType(*m_SelectedRHIBackend), BuildWindowDescription()))
        return false;

    const FNativeWindowHandle& NativeWindowHandle = m_Application.GetWindow().GetNativeHandle();
    const uint32 WindowPixelWidth = m_Application.GetWindow().GetPixelWidth();
    const uint32 WindowPixelHeight = m_Application.GetWindow().GetPixelHeight();
    const bool bWasVSyncRequested = m_Application.GetWindow().WantsVSync();

    if (!m_EngineContext.Initialize(*m_SelectedRHIBackend, NativeWindowHandle, WindowPixelWidth, WindowPixelHeight, bWasVSyncRequested))
        return false;

    m_GlobalEventListenerHandle = m_EngineContext.GetEventBroadcaster().AddListener([this](IEvent& Event) { OnEvent(Event); }, 100);

    m_AmethystGame = CreateGameInstanceFunc(m_EngineContext);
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
        if (!bIsWindowMinimized)
        {
            switch (m_EngineContext.GetRenderer().BeginFrame())
            {
                case ERHIFrameStatus::Ready:
                {
                    m_AmethystGame->Render();

                    /* -- Render ImGui -- */

                    m_EngineContext.GetImGuiRenderer().BeginFrame();

                    m_EngineContext.GetImGuiRenderer().EndFrame(m_EngineContext.GetRenderer().GetCurrentCommandBuffer());

                    /*--------------------*/

                    if (!m_EngineContext.GetRenderer().EndFrame())
                    {
                        ENGINE_LOG_CRITICAL_TAG("Renderer", "The RHI ({}) failed to end the current frame! Shutting down...", GetRHIBackendName(*m_SelectedRHIBackend));

                        bIsShutdownRequested = true;
                    }
                    else if (!m_Application.GetWindow().IsShown() && ++m_PresentedFrameCount >= FramesToPresentBeforeShowingWindow)
                    {
                        m_Application.GetWindow().Show();
                    }

                    break;
                }

                case ERHIFrameStatus::NotReady: break;

                case ERHIFrameStatus::Error:
                {
                    ENGINE_LOG_CRITICAL_TAG("Renderer", "The RHI ({}) failed to begin rendering the current frame! Shutting down...",
                        GetRHIBackendName(*m_SelectedRHIBackend));

                    bIsShutdownRequested = true;

                    break;
                }
            }
        }

        m_FramePacer.OnRenderExecuted();
    }

    m_EngineContext.SetFrameStats(m_FramePacer.GetFrameStats());
}

void CAmethystEngineLoop::Shutdown()
{
    ENGINE_LOG_INFO_TAG("Core", "Shutting down...");

    if (m_AmethystGame)
    {
        m_EngineContext.GetRHIContext().WaitIdle();

        m_AmethystGame.reset();
    }

    m_EngineContext.GetEventBroadcaster().RemoveListener(m_GlobalEventListenerHandle);
    m_EngineContext.Shutdown();

    m_Application.Shutdown();

    CLogging::Shutdown();
}

void CAmethystEngineLoop::OnEvent(IEvent& Event)
{
    CEventDispatcher EventDispatcher(Event);
    EventDispatcher.Dispatch<CWindowPixelSizeChangedEvent>([this](const CWindowPixelSizeChangedEvent& WindowPixelSizeChangedEvent)
    {
        m_EngineContext.GetRHIContext().OnWindowResized(WindowPixelSizeChangedEvent.GetPixelWidth(), WindowPixelSizeChangedEvent.GetPixelHeight());

        return true;
    });

    EventDispatcher.Dispatch<CWindowMinimizeEvent>([this](const CWindowMinimizeEvent& WindowMinimizeEvent)
    {
        bIsWindowMinimized = WindowMinimizeEvent.IsWindowMinimized();

        if (bIsWindowMinimized)
            m_EngineContext.GetRHIContext().OnWindowResized(0, 0);

        return true;
    });

    EventDispatcher.Dispatch<CWindowCloseEvent>([this](CWindowCloseEvent&)
    {
        bIsShutdownRequested = true;
        return true;
    });
}

FWindowDescription CAmethystEngineLoop::BuildWindowDescription() const
{
    FWindowDescription WindowDescription = {};
    WindowDescription.Title = std::format("{} ({})", WindowDescription.Title, GetRHIBackendName(*m_SelectedRHIBackend));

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

ERHIBackend CAmethystEngineLoop::ResolveRHIBackend()
{
    if (m_SelectedRHIBackend.has_value())
        return *m_SelectedRHIBackend;

    // TODO: (Ayydxn) Once we have game settings, read the RHI backend from there. Since we only support DirectX 12 right now, we just always return that.
    m_SelectedRHIBackend = ERHIBackend::Direct3D12;

    ENGINE_LOG_INFO_TAG("Renderer", "Selected RHI Backend: {}", GetRHIBackendName(*m_SelectedRHIBackend));

    return *m_SelectedRHIBackend;
}
