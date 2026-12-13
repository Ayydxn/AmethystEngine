#pragma once

#include "Core/FramePacer.h"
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
public:
    static constexpr float TickRate = 240.0f;
private:
    float ResolveDefaultRenderIntervalSeconds() const;
private:
    std::unique_ptr<CAmethystGame> m_AmethystGame;

    CCommandLine m_CommandLine;
    CFramePacer m_FramePacer;

    bool bIsShutdownRequested = false;
};
