#pragma once

#include "Core/Game/AmethystGame.h"

class CFridayNightFunkinGame : public CAmethystGame
{
public:
    explicit CFridayNightFunkinGame(CEngineContext& EngineContext)
        : CAmethystGame(EngineContext) {}

    bool Initialize() override;
    void Render() override;
private:
    std::shared_ptr<IVertexBuffer> m_VertexBuffer;
    std::shared_ptr<IIndexBuffer> m_IndexBuffer;
};
