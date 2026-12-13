#include "AmethystPCH.h"
#include "LaunchEngineLoop.h"
#include "Launch/AmethystEngineLoop.h"

int32 GuardedMain(int32 ArgumentCount, char** Arguments)
{
    CAmethystEngineLoop EngineLoop;

    if (!EngineLoop.PreInitialize(ArgumentCount, Arguments) || !EngineLoop.Initialize())
    {
        EngineLoop.Shutdown();
        return 1;
    }

    while (!EngineLoop.IsShutdownRequested())
        EngineLoop.Tick();

    EngineLoop.Shutdown();

    return 0;
}
