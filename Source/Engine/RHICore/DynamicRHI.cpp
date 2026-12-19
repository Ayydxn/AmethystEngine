#include "AmethystPCH.h"
#include "DynamicRHI.h"

#ifdef AMETHYST_PLATFORM_WIN64
    #include "D3D12RHI/D3D12DynamicRHI.h"
#endif

std::unique_ptr<IDynamicRHI> CreateDynamicRHI(ERHIBackend RHIBackend, IRHIContext& RHIContext)
{
    switch (RHIBackend)
    {
        case ERHIBackend::Vulkan: verifyEnginef(false, "Failed to create a dynamic RHI! Vulkan isn't supported!") break;

        #ifdef AMETHYST_PLATFORM_WIN64
            case ERHIBackend::Direct3D11: verifyEnginef(false, "Failed to create a dynamic RHI! DirectX 11 isn't supported!") break;

            case ERHIBackend::Direct3D12:
            {
                auto& D3D12Context = dynamic_cast<CD3D12Context&>(RHIContext);

                return std::make_unique<CD3D12DynamicRHI>(D3D12Context);
            }
        #endif

        case ERHIBackend::Metal: verifyEnginef(false, "Failed to create a dynamic RHI! Metal isn't supported!") break;
    }

    verifyEnginef(false, "Failed to create a dynamic RHI! An unknown/unsupported RHI backend was requested!")
    return nullptr;
}
