#include "AmethystPCH.h"
#include "GraphicsPipeline.h"

#ifdef AMETHYST_PLATFORM_WIN64
    #include "D3D12RHI/D3D12GraphicsPipeline.h"
#endif

std::shared_ptr<IGraphicsPipeline> CreateGraphicsPipeline(ERHIBackend RHIBackend, IRHIContext& RHIContext, const FGraphicsPipelineDescription& Description)
{
    switch (RHIBackend)
    {
        case ERHIBackend::Vulkan: verifyEnginef(false, "Failed to create a graphics pipeline! Vulkan isn't supported!") break;

        #ifdef AMETHYST_PLATFORM_WIN64
            case ERHIBackend::Direct3D11: verifyEnginef(false, "Failed to create a graphics pipeline! DirectX 11 isn't supported!") break;

            case ERHIBackend::Direct3D12:
            {
                auto& D3D12Context = dynamic_cast<CD3D12Context&>(RHIContext);

                return std::make_shared<CD3D12GraphicsPipeline>(D3D12Context, Description);
            }
        #endif

        case ERHIBackend::Metal: verifyEnginef(false, "Failed to create a graphics pipeline! Metal isn't supported!") break;
    }

    verifyEnginef(false, "Failed to create a graphics pipeline! An unknown/unsupported RHI backend was requested!")
    return nullptr;
}
