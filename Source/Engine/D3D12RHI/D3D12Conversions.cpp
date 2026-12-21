#include "AmethystPCH.h"
#include "D3D12Conversions.h"

DXGI_FORMAT CD3D12Conversions::ConvertPixelFormat(const EPixelFormat PixelFormat)
{
    switch (PixelFormat)
    {
        case EPixelFormat::Unknown: return DXGI_FORMAT_UNKNOWN;
        case EPixelFormat::RGBA8UNorm: return DXGI_FORMAT_R8G8B8A8_UNORM;
        case EPixelFormat::BGRA8UNorm: return DXGI_FORMAT_B8G8R8A8_UNORM;
        case EPixelFormat::RGBA16Float: return DXGI_FORMAT_R16G16B16A16_FLOAT;
        case EPixelFormat::D32Float: return DXGI_FORMAT_D32_FLOAT;
        case EPixelFormat::D24UNormS8UInt: return DXGI_FORMAT_D24_UNORM_S8_UINT;
    }

    verifyEnginef(false, "Failed to convert pixel format ({}) to a DXGI format!", static_cast<uint32>(PixelFormat))
    return DXGI_FORMAT_UNKNOWN;
}

EPixelFormat CD3D12Conversions::ConvertDXGIFormat(const DXGI_FORMAT Format)
{
    switch (Format)
    {
        case DXGI_FORMAT_UNKNOWN: return EPixelFormat::Unknown;
        case DXGI_FORMAT_R8G8B8A8_UNORM: return EPixelFormat::RGBA8UNorm;
        case DXGI_FORMAT_B8G8R8A8_UNORM: return EPixelFormat::BGRA8UNorm;
        case DXGI_FORMAT_R16G16B16A16_FLOAT: return EPixelFormat::RGBA16Float;
        case DXGI_FORMAT_D32_FLOAT: return EPixelFormat::D32Float;
        case DXGI_FORMAT_D24_UNORM_S8_UINT: return EPixelFormat::D24UNormS8UInt;

        default:
        {
            verifyEnginef(false, "Failed to convert DXGI format ({}) to a pixel format! It has no EPixelFormat equivalent.", static_cast<uint32>(Format))
            return EPixelFormat::Unknown;
        }
    }
}

DXGI_FORMAT CD3D12Conversions::ConvertShaderDataType(const EShaderDataType ShaderDataType)
{
    switch (ShaderDataType)
    {
        case EShaderDataType::Float: return DXGI_FORMAT_R32_FLOAT;
        case EShaderDataType::Float2: return DXGI_FORMAT_R32G32_FLOAT;
        case EShaderDataType::Float3: return DXGI_FORMAT_R32G32B32_FLOAT;
        case EShaderDataType::Float4: return DXGI_FORMAT_R32G32B32A32_FLOAT;

        case EShaderDataType::Int: return DXGI_FORMAT_R32_SINT;
        case EShaderDataType::Int2: return DXGI_FORMAT_R32G32_SINT;
        case EShaderDataType::Int3: return DXGI_FORMAT_R32G32B32_SINT;
        case EShaderDataType::Int4: return DXGI_FORMAT_R32G32B32A32_SINT;

        case EShaderDataType::UInt: return DXGI_FORMAT_R32_UINT;
        case EShaderDataType::UNorm8x4: return DXGI_FORMAT_R8G8B8A8_UNORM;
        case EShaderDataType::Boolean: return DXGI_FORMAT_R8_UINT;

        case EShaderDataType::Matrix3x3:
        case EShaderDataType::Matrix4x4:
            break;
    }

    verifyEnginef(false, "Failed to convert shader data type ({}) to a DXGI format! Matrices have to be split into rows first.", static_cast<uint32>(ShaderDataType))
    return DXGI_FORMAT_UNKNOWN;
}

D3D12_BLEND CD3D12Conversions::ConvertBlendFactor(const EBlendFactor BlendFactor, const bool bIsAlphaFactor)
{
    switch (BlendFactor)
    {
        case EBlendFactor::Zero: return D3D12_BLEND_ZERO;
        case EBlendFactor::One: return D3D12_BLEND_ONE;
        case EBlendFactor::SrcColor: return bIsAlphaFactor ? D3D12_BLEND_SRC_ALPHA : D3D12_BLEND_SRC_COLOR;
        case EBlendFactor::OneMinusSrcColor: return bIsAlphaFactor ? D3D12_BLEND_INV_SRC_ALPHA : D3D12_BLEND_INV_SRC_COLOR;
        case EBlendFactor::SrcAlpha: return D3D12_BLEND_SRC_ALPHA;
        case EBlendFactor::OneMinusSrcAlpha: return D3D12_BLEND_INV_SRC_ALPHA;
        case EBlendFactor::DstColor: return bIsAlphaFactor ? D3D12_BLEND_DEST_ALPHA : D3D12_BLEND_DEST_COLOR;
        case EBlendFactor::OneMinusDstColor: return bIsAlphaFactor ? D3D12_BLEND_INV_DEST_ALPHA : D3D12_BLEND_INV_DEST_COLOR;
        case EBlendFactor::DstAlpha: return D3D12_BLEND_DEST_ALPHA;
        case EBlendFactor::OneMinusDstAlpha: return D3D12_BLEND_INV_DEST_ALPHA;
    }

    verifyEnginef(false, "Failed to convert blend factor ({}) to a D3D12 blend!", static_cast<uint32>(BlendFactor))
    return D3D12_BLEND_ONE;
}

D3D12_BLEND_OP CD3D12Conversions::ConvertBlendOperation(const EBlendOperation BlendOperation)
{
    switch (BlendOperation)
    {
        case EBlendOperation::Add: return D3D12_BLEND_OP_ADD;
        case EBlendOperation::Subtract: return D3D12_BLEND_OP_SUBTRACT;
        case EBlendOperation::ReverseSubtract: return D3D12_BLEND_OP_REV_SUBTRACT;
        case EBlendOperation::Min: return D3D12_BLEND_OP_MIN;
        case EBlendOperation::Max: return D3D12_BLEND_OP_MAX;
    }

    verifyEnginef(false, "Failed to convert blend operation ({}) to a D3D12 blend operation!", static_cast<uint32>(BlendOperation))
    return D3D12_BLEND_OP_ADD;
}

D3D12_COMPARISON_FUNC CD3D12Conversions::ConvertCompareOperation(const ECompareOperation CompareOperation)
{
    switch (CompareOperation)
    {
        case ECompareOperation::Never: return D3D12_COMPARISON_FUNC_NEVER;
        case ECompareOperation::Less: return D3D12_COMPARISON_FUNC_LESS;
        case ECompareOperation::Equal: return D3D12_COMPARISON_FUNC_EQUAL;
        case ECompareOperation::LessOrEqual: return D3D12_COMPARISON_FUNC_LESS_EQUAL;
        case ECompareOperation::Greater: return D3D12_COMPARISON_FUNC_GREATER;
        case ECompareOperation::NotEqual: return D3D12_COMPARISON_FUNC_NOT_EQUAL;
        case ECompareOperation::GreaterOrEqual: return D3D12_COMPARISON_FUNC_GREATER_EQUAL;
        case ECompareOperation::Always: return D3D12_COMPARISON_FUNC_ALWAYS;
    }

    verifyEnginef(false, "Failed to convert compare operation ({}) to a D3D12 comparison function!", static_cast<uint32>(CompareOperation))
    return D3D12_COMPARISON_FUNC_ALWAYS;
}

D3D12_CULL_MODE CD3D12Conversions::ConvertCullMode(const ECullMode CullMode)
{
    switch (CullMode)
    {
        case ECullMode::None: return D3D12_CULL_MODE_NONE;
        case ECullMode::Front: return D3D12_CULL_MODE_FRONT;
        case ECullMode::Back: return D3D12_CULL_MODE_BACK;

        case ECullMode::FrontAndBack:
        {
            verifyEnginef(false, "Failed to convert cull mode! D3D12 can't cull both front and back faces.")
            return D3D12_CULL_MODE_NONE;
        }
    }

    verifyEnginef(false, "Failed to convert cull mode ({}) to a D3D12 cull mode!", static_cast<uint32>(CullMode))
    return D3D12_CULL_MODE_NONE;
}

D3D12_FILL_MODE CD3D12Conversions::ConvertFillMode(const EFillMode FillMode)
{
    switch (FillMode)
    {
        case EFillMode::Solid: return D3D12_FILL_MODE_SOLID;
        case EFillMode::Wireframe: return D3D12_FILL_MODE_WIREFRAME;
    }

    verifyEnginef(false, "Failed to convert fill mode ({}) to a D3D12 fill mode!", static_cast<uint32>(FillMode))
    return D3D12_FILL_MODE_SOLID;
}

D3D12_PRIMITIVE_TOPOLOGY_TYPE CD3D12Conversions::ConvertPrimitiveTopologyType(const EPrimitiveTopology PrimitiveTopology)
{
    switch (PrimitiveTopology)
    {
        case EPrimitiveTopology::Points: return D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT;

        case EPrimitiveTopology::Lines:
        case EPrimitiveTopology::LineStrip:
            return D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;

        case EPrimitiveTopology::Triangles:
        case EPrimitiveTopology::TriangleStrip:
            return D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;

        case EPrimitiveTopology::TriangleFan:
        {
            verifyEnginef(false, "Failed to convert primitive topology! D3D12 doesn't support triangle fans.")
            return D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        }
    }

    verifyEnginef(false, "Failed to convert primitive topology ({}) to a D3D12 primitive topology type!", static_cast<uint32>(PrimitiveTopology))
    return D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
}

D3D_PRIMITIVE_TOPOLOGY CD3D12Conversions::ConvertPrimitiveTopology(const EPrimitiveTopology PrimitiveTopology)
{
    switch (PrimitiveTopology)
    {
        case EPrimitiveTopology::Points: return D3D_PRIMITIVE_TOPOLOGY_POINTLIST;
        case EPrimitiveTopology::Lines: return D3D_PRIMITIVE_TOPOLOGY_LINELIST;
        case EPrimitiveTopology::LineStrip: return D3D_PRIMITIVE_TOPOLOGY_LINESTRIP;
        case EPrimitiveTopology::Triangles: return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
        case EPrimitiveTopology::TriangleStrip: return D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;

        case EPrimitiveTopology::TriangleFan:
        {
            verifyEnginef(false, "Failed to convert primitive topology! D3D12 doesn't support triangle fans.")
            return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
        }
    }

    verifyEnginef(false, "Failed to convert primitive topology ({}) to a D3D12 primitive topology!", static_cast<uint32>(PrimitiveTopology))
    return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
}
