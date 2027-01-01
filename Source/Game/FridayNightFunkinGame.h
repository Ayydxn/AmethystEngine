#pragma once

#include "Core/Game/AmethystGame.h"
#include "Renderer/Renderer2D.h"

class CFridayNightFunkinGame : public CAmethystGame
{
public:
    explicit CFridayNightFunkinGame(CEngineContext& EngineContext)
        : CAmethystGame(EngineContext) {}

    bool Initialize() override;
    ETickResult Tick(float DeltaTime) override;
    void OnRenderScene(CSceneRenderer& SceneRenderer) override;
    void OnRenderUI(CUIRenderer& UIRenderer) override;
private:
    COrthographicCamera m_StageCamera;
};
