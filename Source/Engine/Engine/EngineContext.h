#pragma once

#include "Events/EventBroadcaster.h"

class CEngineContext
{
public:
    CEngineContext() = default;

    CEngineContext(const CEngineContext&) = delete;
    CEngineContext& operator=(const CEngineContext&) = delete;

    CEventBroadcaster& GetEventBroadcaster() { return m_EventBroadcaster; }
private:
    CEventBroadcaster m_EventBroadcaster;
};
