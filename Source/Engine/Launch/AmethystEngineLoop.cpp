#include "AmethystPCH.h"
#include "AmethystEngineLoop.h"
#include "Events/WindowEvents.h"
#include "Logging/Logging.h"
#include "Misc/Paths.h"
#include "Performance/FrameProfiler.h"
#include "Platform/PlatformMisc.h"
#include "RHICore/RHIUtils.h"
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

    m_Renderer2D = std::make_unique<CRenderer2D>(m_EngineContext.GetRenderer());
    m_SceneRenderer = std::make_unique<CSceneRenderer>(m_EngineContext.GetRenderer(), *m_Renderer2D);
    m_UIRenderer = std::make_unique<CUIRenderer>(*m_Renderer2D);

    m_FramePacer.Initialize(1.0f / TickRate, ResolveDefaultRenderIntervalSeconds());

    // Uploads might be made during start, and we don't want them to be counted as part of the first frame.
    CFrameProfiler::DiscardFrame();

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

    {
        AMETHYST_PROFILE_TIMED_SCOPE(AudioTick)

        m_EngineContext.GetAudioEngine().Tick();
    }

    if (m_FramePacer.IsTickDue())
    {
        AMETHYST_PROFILE_TIMED_SCOPE(GameTick)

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
                    {
                        AMETHYST_PROFILE_TIMED_SCOPE(RenderCommandRecording)

                        m_Renderer2D->BeginFrame();

                        /* -- Render Scene -- */

                        m_AmethystGame->OnRenderScene(*m_SceneRenderer);

                        /*--------------------*/

                        m_EngineContext.GetRenderer().BeginRenderPass({
                            .LoadOperation = ELoadOperation::Load
                        });

                        /* -- Render UI -- */

                        m_UIRenderer->Begin();

                        m_AmethystGame->OnRenderUI(*m_UIRenderer);

                        m_UIRenderer->End();

                        /*-----------------*/

                        /* -- Render ImGui -- */

                        m_EngineContext.GetImGuiRenderer().BeginFrame();

                        m_EngineContext.GetImGuiRenderer().EndFrame(m_EngineContext.GetRenderer().GetCurrentCommandBuffer());

                        /*--------------------*/

                        m_EngineContext.GetRenderer().EndRenderPass();

                        m_Renderer2D->EndFrame();
                    }

                    if (!m_EngineContext.GetRenderer().EndFrame())
                    {
                        ENGINE_LOG_CRITICAL_TAG("Renderer", "The RHI ({}) failed to end the current frame! Shutting down...", GetRHIBackendName(*m_SelectedRHIBackend));

                        bIsShutdownRequested = true;
                    }
                    else
                    {
                        CFrameProfiler::EndFrame();

                        AMETHYST_PROFILE_MARK_FRAME;

                        if (!m_Application.GetWindow().IsShown() && ++m_PresentedFrameCount >= FramesToPresentBeforeShowingWindow)
                            m_Application.GetWindow().Show();
                    }

                    break;
                }

                case ERHIFrameStatus::NotReady:
                {
                    CFrameProfiler::DiscardFrame();

                    break;
                }

                case ERHIFrameStatus::Error:
                {
                    ENGINE_LOG_CRITICAL_TAG("Renderer", "The RHI ({}) failed to begin rendering the current frame! Shutting down...",
                        GetRHIBackendName(*m_SelectedRHIBackend));

                    bIsShutdownRequested = true;

                    break;
                }
            }
        }
        {
            CFrameProfiler::DiscardFrame();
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

    m_UIRenderer.reset();
    m_SceneRenderer.reset();
    m_Renderer2D.reset();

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
        {
            m_EngineContext.GetRHIContext().OnWindowResized(0, 0);
        }
        else
        {
            const auto [PixelWidth, PixelHeight] = m_Application.GetWindow().GetPixelSize();

            if (PixelWidth > 0 && PixelHeight > 0)
                m_EngineContext.GetRHIContext().OnWindowResized(PixelWidth, PixelHeight);
        }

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

    const float RefreshRate = m_Application.GetWindow().GetDisplayRefreshRate();
    if (RefreshRate > 0.0f)
        return 1.0f / RefreshRate;

    ENGINE_LOG_WARN_TAG("Core", "Failed to query display refresh rate, falling back to {} FPS cap", FallbackRenderInterval);

    // TODO: (Ayydxn) Once a config file for game settings exists, prefer a user-set max FPS from it over the display refresh rate query below.
    return 1.0f / FallbackRenderInterval;
}

ERHIBackend CAmethystEngineLoop::ResolveRHIBackend()
{
    if (m_SelectedRHIBackend.has_value())
        return *m_SelectedRHIBackend;

    // When resolving the RHI backend, we check for which one we want to use in this order and run with whichever one returns something first:
    // 1. Command line arguments
    // 2. Game user settings (currently doesn't exist)
    // 3. A per-platform default if the first two fail

    // 1. Command line
    for (const FRHIBackendInfo& RHIBackendInfo : CRHIUtils::GetRHIBackends())
    {
        if (!m_CommandLine.Flag(RHIBackendInfo.CommandLineFlag))
            continue;

        if (CRHIUtils::IsRHIBackendUsable(RHIBackendInfo.Backend))
        {
            m_SelectedRHIBackend = RHIBackendInfo.Backend;
            break;
        }

        ENGINE_LOG_WARN_TAG("Renderer", "The {} RHI backend was requested, but it isn't available! Ignoring...", GetRHIBackendName(RHIBackendInfo.Backend));
    }

    // TODO: (Ayydxn) Once we have game settings, read the RHI backend from there.

    // 3. Per-platform default
    if (!m_SelectedRHIBackend.has_value())
    {
        const ERHIBackend DefaultBackend = CRHIUtils::GetPlatformDefaultRHIBackend();
        verifyEnginef(CRHIUtils::IsRHIBackendUsable(DefaultBackend), "The platform's default RHI backend isn't usable!")

        m_SelectedRHIBackend = DefaultBackend;
    }

    ENGINE_LOG_INFO_TAG("Renderer", "Selected RHI Backend: {}", GetRHIBackendName(*m_SelectedRHIBackend));

    return *m_SelectedRHIBackend;
}
