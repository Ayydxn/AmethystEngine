#include "AmethystPCH.h"
#include "EngineContext.h"

bool CEngineContext::Initialize(ERHIBackend RHIBackend, const FNativeWindowHandle& NativeWindowHandle, uint32 InitialWindowWidth, uint32 InitialWindowHeight,
    bool bRequestVSync)
{
    m_InputSystem.Initialize(m_EventBroadcaster);

    m_RHIContext = CreateRHIContext(RHIBackend);
    if (!m_RHIContext->Initialize(m_RHIConfig, NativeWindowHandle, InitialWindowWidth, InitialWindowHeight, bRequestVSync))
        return false;

    m_DynamicRHI = CreateDynamicRHI(RHIBackend, *m_RHIContext);

    m_Renderer = std::make_unique<CRenderer>(RHIBackend, *m_RHIContext, *m_DynamicRHI);
    m_Renderer->Initialize();

    m_ImGuiRenderer = CreateImGuiRenderer(RHIBackend, *m_RHIContext);
    m_ImGuiRenderer->Initialize(NativeWindowHandle);

    if (!m_AudioEngine.Initialize({}))
        return false;

    return true;
}

void CEngineContext::Shutdown()
{
    m_AudioEngine.Shutdown();

    if (m_ImGuiRenderer)
    {
        m_ImGuiRenderer->Shutdown();
        delete m_ImGuiRenderer;
    }

    if (m_Renderer)
    {
        m_Renderer->Shutdown();
        m_Renderer.reset();
    }

    m_DynamicRHI.reset();

    if (m_RHIContext)
    {
        m_RHIContext->Destroy();
        m_RHIContext.reset();
    }

    m_InputSystem.Shutdown(m_EventBroadcaster);
}
