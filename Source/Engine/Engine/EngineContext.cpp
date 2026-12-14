#include "AmethystPCH.h"
#include "EngineContext.h"

bool CEngineContext::Initialize()
{
    m_InputSystem.Initialize(m_EventBroadcaster);

    return true;
}

void CEngineContext::Shutdown()
{
    m_InputSystem.Shutdown(m_EventBroadcaster);
}
