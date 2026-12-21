#pragma once

#include "RHICore/RHITypes.h"
#include "RHICore/VertexBuffer.h"

#include <d3d12.h>
#include <dxgiformat.h>

// Translates RHICore's backend-agnostic enums into their D3D12/DXGI equivalents.
class CD3D12Conversions
{
public:
    static DXGI_FORMAT ConvertPixelFormat(EPixelFormat PixelFormat);
    static EPixelFormat ConvertDXGIFormat(DXGI_FORMAT Format);

    // Only valid for single-row vertex attributes. Matrices are split into one attribute per row by whoever builds the input layout.
    static DXGI_FORMAT ConvertShaderDataType(EShaderDataType ShaderDataType);

    // D3D12 doesn't allow the *_COLOR blend factors for the alpha channel, so those become their *_ALPHA counterparts when bIsAlphaFactor is set.
    // That's also how Vulkan reads a color factor used in an alpha slot, so the two backends blend the same way.
    static D3D12_BLEND ConvertBlendFactor(EBlendFactor BlendFactor, bool bIsAlphaFactor);

    static D3D12_BLEND_OP ConvertBlendOperation(EBlendOperation BlendOperation);
    static D3D12_COMPARISON_FUNC ConvertCompareOperation(ECompareOperation CompareOperation);
    static D3D12_CULL_MODE ConvertCullMode(ECullMode CullMode);
    static D3D12_FILL_MODE ConvertFillMode(EFillMode FillMode);

    // The PSO only stores the topology class (point/line/triangle). The exact topology is set on the command list at draw time.
    static D3D12_PRIMITIVE_TOPOLOGY_TYPE ConvertPrimitiveTopologyType(EPrimitiveTopology PrimitiveTopology);
    static D3D_PRIMITIVE_TOPOLOGY ConvertPrimitiveTopology(EPrimitiveTopology PrimitiveTopology);
};
