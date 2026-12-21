#include "AmethystPCH.h"
#include "VertexBuffer.h"

#ifdef AMETHYST_PLATFORM_WIN64
    #include "D3D12RHI/D3D12VertexBuffer.h"
#endif

std::shared_ptr<IVertexBuffer> CreateVertexBuffer(ERHIBackend RHIBackend, IRHIContext& RHIContext, const FVertexBufferDescription& Description)
{
    switch (RHIBackend)
    {
        case ERHIBackend::Vulkan: verifyEnginef(false, "Failed to create vertex buffer! Vulkan isn't supported!") break;

        #ifdef AMETHYST_PLATFORM_WIN64
            case ERHIBackend::Direct3D11: verifyEnginef(false, "Failed to create vertex buffer! DirectX 11 isn't supported!") break;

            case ERHIBackend::Direct3D12:
            {
                auto& D3D12Context = dynamic_cast<CD3D12Context&>(RHIContext);

                return std::make_shared<CD3D12VertexBuffer>(D3D12Context, Description);
            }
        #endif
        case ERHIBackend::Metal: verifyEnginef(false, "Failed to create vertex buffer! Metal isn't supported!") break;
    }

    verifyEnginef(false, "Failed to create vertex buffer! An unknown/unsupported RHI backend was requested!")
    return nullptr;
}
