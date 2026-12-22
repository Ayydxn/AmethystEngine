#pragma once

#include "Core/Game/AmethystGame.h"
#include "Renderer/Renderer2D.h"

class CFridayNightFunkinGame : public CAmethystGame
{
public:
    explicit CFridayNightFunkinGame(CEngineContext& EngineContext)
        : CAmethystGame(EngineContext) {}

    bool Initialize() override;
    void Render() override;
private:
    std::unique_ptr<CRenderer2D> m_Renderer2D;
};
