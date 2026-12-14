#pragma once

#include "Core/Game/AmethystGame.h"

class CFridayNightFunkinGame : public CAmethystGame
{
public:
    explicit CFridayNightFunkinGame(CEngineContext& EngineContext)
        : CAmethystGame(EngineContext) {}

    bool Initialize() override;
};
