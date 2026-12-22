#pragma once

#include "Core/Game/AmethystGame.h"

using CreateGameInstanceFunction = std::unique_ptr<CAmethystGame>(*)(CEngineContext&);

AMETHYST_API int32 GuardedMain(int32 ArgumentCount, char** Arguments, CreateGameInstanceFunction CreateGameInstanceFunc);
