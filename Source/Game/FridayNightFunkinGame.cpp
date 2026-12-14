#include "AmethystPCH.h"
#include "FridayNightFunkinGame.h"
#include "Launch/AmethystEngineLoop.h"

bool CFridayNightFunkinGame::Initialize()
{
    GAME_LOG_INFO_TAG("Core", "Starting Friday Night Funkin'...");

    return true;
}

std::unique_ptr<CAmethystGame> CreateGameInstance(CEngineContext& EngineContext)
{
    return std::make_unique<CFridayNightFunkinGame>(EngineContext);
}

