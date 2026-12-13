#pragma once

#include "Core/Game/AmethystGame.h"
#include "Core/Misc/CommandLine.h"

class CAmethystEngineLoop
{
public:
    bool PreInitialize(int32 ArgumentCount, char** Arguments);
    bool Initialize();
    void Tick();
    void Shutdown();

    bool IsShutdownRequested() const { return bIsShutdownRequested; }
private:
    std::unique_ptr<CAmethystGame> m_AmethystGame;

    CCommandLine m_CommandLine;

    bool bIsShutdownRequested = false;
};
