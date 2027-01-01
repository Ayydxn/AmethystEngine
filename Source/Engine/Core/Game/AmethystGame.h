#pragma once

#include "Core/CoreTypes.h"
#include "Engine/EngineContext.h"
#include "Renderer/SceneRenderer.h"
#include "Renderer/UIRenderer.h"

#define IMPLEMENT_AMETHYST_GAME(AmethystGameSubclass) \
    std::unique_ptr<CAmethystGame> CreateGameInstance(CEngineContext& EngineContext) \
    { \
        return std::make_unique<AmethystGameSubclass>(EngineContext); \
    } \

enum class ETickResult : uint8
{
    Continue,
    Exit
};

class CAmethystGame
{
public:
    explicit CAmethystGame(CEngineContext& EngineContext)
        : m_EngineContext(EngineContext) {}
    virtual ~CAmethystGame() = default;

    virtual bool Initialize() { return true; }
    virtual ETickResult Tick(float DeltaTime) { return ETickResult::Continue; }
    virtual void OnRenderScene(CSceneRenderer& SceneRenderer) {}
    virtual void OnRenderUI(CUIRenderer& UIRenderer) {}
protected:
    CEngineContext& GetEngineContext() const { return m_EngineContext; }
private:
    CEngineContext& m_EngineContext;
};
