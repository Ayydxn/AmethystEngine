#include "AmethystPCH.h"
#include "LaunchEngineLoop.h"
#include "Launch/AmethystEngineLoop.h"

int32 GuardedMain(int32 ArgumentCount, char** Arguments, CreateGameInstanceFunction CreateGameInstanceFunc)
{
    CAmethystEngineLoop EngineLoop;

    if (!EngineLoop.PreInitialize(ArgumentCount, Arguments) || !EngineLoop.Initialize(CreateGameInstanceFunc))
    {
        EngineLoop.Shutdown();
        return 1;
    }

    while (!EngineLoop.IsShutdownRequested())
        EngineLoop.Tick();

    EngineLoop.Shutdown();

    return 0;
}
