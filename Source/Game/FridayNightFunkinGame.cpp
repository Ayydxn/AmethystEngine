#include "AmethystPCH.h"
#include "FridayNightFunkinGame.h"
#include "Launch/LaunchEntryPoint.h"

#include <glm/gtc/matrix_transform.hpp>

bool CFridayNightFunkinGame::Initialize()
{
    GAME_LOG_INFO_TAG("Core", "Starting Friday Night Funkin'...");

    m_Renderer2D = std::make_unique<CRenderer2D>(GetEngineContext().GetRenderer());

    return true;
}

void CFridayNightFunkinGame::Render()
{
    constexpr float ViewWidth = 1280.0f;
    constexpr float ViewHeight = 720.0f;

    // Bottom is ViewHeight and top is 0 because D3D12's clip space has +Y pointing up.
    // The ZO suffix is the [0, 1] depth range.
    m_Renderer2D->BeginFrame(glm::orthoRH_ZO(0.0f, ViewWidth, ViewHeight, 0.0f, -1.0f, 1.0f));

    m_Renderer2D->DrawQuad(0, { 300.0f, 150.0f }, { 500.0f, 300.0f }, { 0.2f, 0.3f, 0.9f, 1.0f }); // Blue
    m_Renderer2D->DrawRotatedQuad(1, { 450.0f, 150.0f }, { 300.0f, 300.0f }, 45.0f, { 0.2f, 0.8f, 0.3f, 0.75f }); // Translucent Green
    m_Renderer2D->DrawQuad(2, { 490.0f, 210.0f }, { 300.0f, 300.0f }, { 0.9f, 0.2f, 0.2f, 1.0f }); // Red

    m_Renderer2D->EndFrame();
}

IMPLEMENT_AMETHYST_GAME(CFridayNightFunkinGame)
