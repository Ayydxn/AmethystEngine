#include "AmethystPCH.h"
#include "FridayNightFunkinGame.h"

bool CFridayNightFunkinGame::Initialize()
{
    std::cout << "Starting Friday Night Funkin' - Amethyst Engine...\n";

    return true;
}

std::unique_ptr<CAmethystGame> CreateGameInstance()
{
    return std::make_unique<CFridayNightFunkinGame>();
}

