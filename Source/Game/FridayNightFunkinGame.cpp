#include "AmethystPCH.h"
#include "FridayNightFunkinGame.h"
#include "Launch/LaunchEntryPoint.h"
#include "Input/InputSystem.h"

#include <glm/gtc/matrix_transform.hpp>

bool CFridayNightFunkinGame::Initialize()
{
    GAME_LOG_INFO_TAG("Core", "Starting Friday Night Funkin'...");

    m_Renderer2D = std::make_unique<CRenderer2D>(GetEngineContext().GetRenderer());

    return true;
}

ETickResult CFridayNightFunkinGame::Tick(float DeltaTime)
{
    const CInputSystem& InputSystem = GetEngineContext().GetInputSystem();
    const float CurrentRotation = m_StageCamera.GetRotation();
    constexpr float MovementSpeed = 1000.0f;

    if (InputSystem.IsKeyHeld(FKeys::W))
    {
        glm::vec2 CameraPosition = m_StageCamera.GetPosition();
        CameraPosition.x -= -glm::sin(glm::radians(CurrentRotation)) * MovementSpeed * DeltaTime;
        CameraPosition.y -= glm::cos(glm::radians(CurrentRotation)) * MovementSpeed * DeltaTime;

        m_StageCamera.SetPosition(CameraPosition);
    }

    if (InputSystem.IsKeyHeld(FKeys::A))
    {
        glm::vec2 CameraPosition = m_StageCamera.GetPosition();
        CameraPosition.x -= glm::cos(glm::radians(CurrentRotation)) * MovementSpeed * DeltaTime;
        CameraPosition.y -= glm::sin(glm::radians(CurrentRotation)) * MovementSpeed * DeltaTime;

        m_StageCamera.SetPosition(CameraPosition);
    }

    if (InputSystem.IsKeyHeld(FKeys::S))
    {
        glm::vec2 CameraPosition = m_StageCamera.GetPosition();
        CameraPosition.x += -glm::sin(glm::radians(CurrentRotation)) * MovementSpeed * DeltaTime;
        CameraPosition.y += glm::cos(glm::radians(CurrentRotation)) * MovementSpeed * DeltaTime;

        m_StageCamera.SetPosition(CameraPosition);
    }

    if (InputSystem.IsKeyHeld(FKeys::D))
    {
        glm::vec2 CameraPosition = m_StageCamera.GetPosition();
        CameraPosition.x += glm::cos(glm::radians(CurrentRotation)) * MovementSpeed * DeltaTime;
        CameraPosition.y += glm::sin(glm::radians(CurrentRotation)) * MovementSpeed * DeltaTime;

        m_StageCamera.SetPosition(CameraPosition);
    }

    return ETickResult::Continue;
}

void CFridayNightFunkinGame::Render()
{
    m_Renderer2D->BeginFrame();

    m_Renderer2D->BeginScene(m_StageCamera);

    m_Renderer2D->DrawQuad(0, { 300.0f, 150.0f }, { 500.0f, 300.0f }, { 0.2f, 0.3f, 0.9f, 1.0f }); // Blue
    m_Renderer2D->DrawRotatedQuad(1, { 450.0f, 150.0f }, { 300.0f, 300.0f }, 45.0f, { 0.2f, 0.8f, 0.3f, 0.75f }); // Translucent Green
    m_Renderer2D->DrawQuad(2, { 490.0f, 210.0f }, { 300.0f, 300.0f }, { 0.9f, 0.2f, 0.2f, 1.0f }); // Red

    m_Renderer2D->EndScene();

    // The HUD's camera never moves, so this stays put no matter what the stage camera does.
    m_Renderer2D->BeginScene(m_HUDCamera);

    m_Renderer2D->DrawQuad(0, { 340.0f, 650.0f }, { 600.0f, 20.0f }, { 1.0f, 1.0f, 1.0f, 1.0f });

    m_Renderer2D->EndScene();

    m_Renderer2D->EndFrame();
}

IMPLEMENT_AMETHYST_GAME(CFridayNightFunkinGame)
