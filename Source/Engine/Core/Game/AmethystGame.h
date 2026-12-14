#pragma once

#include "Core/CoreTypes.h"
#include "Engine/EngineContext.h"

#include <memory>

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
    virtual void Render() {}
protected:
    CEngineContext& GetEngineContext() const { return m_EngineContext; }
private:
    CEngineContext& m_EngineContext;
};

// Declared here, but the "game project" itself must provide an implementation or else we get a linking error.
std::unique_ptr<CAmethystGame> CreateGameInstance(CEngineContext& EngineContext);
