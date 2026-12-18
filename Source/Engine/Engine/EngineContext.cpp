#include "AmethystPCH.h"
#include "EngineContext.h"

bool CEngineContext::Initialize(ERHIBackend RHIBackend)
{
    m_InputSystem.Initialize(m_EventBroadcaster);

    m_RHIContext = CreateRHIContext(RHIBackend);
    if (!m_RHIContext->Initialize())
        return false;

    m_Renderer = std::make_unique<CRenderer>(RHIBackend, *m_RHIContext);
    m_Renderer->Initialize();

    return true;
}

void CEngineContext::Shutdown()
{
    m_Renderer.reset();

    m_RHIContext->Destroy();
    m_RHIContext.reset();

    m_InputSystem.Shutdown(m_EventBroadcaster);
}
