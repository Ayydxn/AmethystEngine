#include "AmethystPCH.h"
#include "FridayNightFunkinGame.h"

#include <numbers>
#include "Launch/AmethystEngineLoop.h"

bool CFridayNightFunkinGame::Initialize()
{
    GAME_LOG_INFO_TAG("Core", "Starting Friday Night Funkin'...");

    /*------------------------------------------*/
    /* -- TEMPORARY: Triangle Rendering Test -- */
    /*------------------------------------------*/

    const CRenderer& Renderer = GetEngineContext().GetRenderer();

    constexpr float Sqrt3 = std::numbers::sqrt3_v<float>;

    constexpr float Vertices[] =
    {
         // Position                     // Color
        -0.5f,  -Sqrt3 / 6.0f,  0.0f,    1.0f, 0.0f, 0.0f,
         0.5f,  -Sqrt3 / 6.0f,  0.0f,    0.0f, 1.0f, 0.0f,
         0.0f,   Sqrt3 / 3.0f,  0.0f,    0.0f, 0.0f, 1.0f,
        -0.25f,  Sqrt3 / 12.0f, 0.0f,    1.0f, 1.0f, 0.0f,
         0.25f,  Sqrt3 / 12.0f, 0.0f,    0.0f, 1.0f, 1.0f,
         0.0f,  -Sqrt3 / 6.0f,  0.0f,    1.0f, 0.0f, 1.0f
    };

    constexpr uint32 Indices[] =
    {
        0, 3, 5, // Bottom left triangle
        3, 2, 4, // Top triangle
        5, 4, 1  // Bottom right triangle
    };

    FVertexBufferDescription VertexBufferDescription;
    VertexBufferDescription.Layout = {
        { "Position", EShaderDataType::Float3 },
        { "Color", EShaderDataType::Float3 }
    };
    VertexBufferDescription.SizeInBytes = sizeof(Vertices);
    VertexBufferDescription.InitialData = Vertices;

    FIndexBufferDescription IndexBufferDescription;
    IndexBufferDescription.SizeInBytes = sizeof(Indices);
    IndexBufferDescription.InitialData = Indices;

    m_VertexBuffer = CreateVertexBuffer(Renderer.GetRHIBackend(), Renderer.GetRHIContext(), VertexBufferDescription);
    m_IndexBuffer = CreateIndexBuffer(Renderer.GetRHIBackend(), Renderer.GetRHIContext(), IndexBufferDescription);

    /*------------------------------------------*/
    /* -- TEMPORARY: Triangle Rendering Test -- */
    /*------------------------------------------*/

    return true;
}

void CFridayNightFunkinGame::Render()
{
    /*------------------------------------------*/
    /* -- TEMPORARY: Triangle Rendering Test -- */
    /*------------------------------------------*/

    const CRenderer& Renderer = GetEngineContext().GetRenderer();

    Renderer.BindGraphicsPipeline(*Renderer.GetGraphicsPipeline("Triangle"));
    Renderer.BindVertexBuffer(*m_VertexBuffer);
    Renderer.BindIndexBuffer(*m_IndexBuffer);
    Renderer.DrawIndexed(m_IndexBuffer->GetCount());

    /*------------------------------------------*/
    /* -- TEMPORARY: Triangle Rendering Test -- */
    /*------------------------------------------*/
}

std::unique_ptr<CAmethystGame> CreateGameInstance(CEngineContext& EngineContext)
{
    return std::make_unique<CFridayNightFunkinGame>(EngineContext);
}

