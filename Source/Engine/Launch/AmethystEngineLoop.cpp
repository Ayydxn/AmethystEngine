#include "AmethystPCH.h"
#include "AmethystEngineLoop.h"

bool CAmethystEngineLoop::PreInitialize(int32 ArgumentCount, char** Arguments)
{
    m_CommandLine = CCommandLine(ArgumentCount, Arguments);

    return true;
}

bool CAmethystEngineLoop::Initialize()
{
    m_AmethystGame = CreateGameInstance();
    if (!m_AmethystGame || !m_AmethystGame->Initialize())
        return false;

    return true;
}

void CAmethystEngineLoop::Tick()
{
    constexpr float DeltaTime = 0.0f; // TODO: (Ayydxn) Replace with an actual clock.

    if (m_AmethystGame->Tick(DeltaTime) == ETickResult::Exit)
        bIsShutdownRequested = true;

    m_AmethystGame->Render();
}

void CAmethystEngineLoop::Shutdown()
{
    m_AmethystGame.reset();
}
