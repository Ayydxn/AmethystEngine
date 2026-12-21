#include "AmethystPCH.h"
#include "D3D12GraphicsPipeline.h"
#include "D3D12Conversions.h"
#include "D3D12Shader.h"
#include "D3D12Utils.h"

namespace
{
    constexpr auto VertexAttributeSemanticName = "ATTRIBUTE";

    std::vector<D3D12_INPUT_ELEMENT_DESC> BuildInputLayout(const FVertexBufferLayout& VertexBufferLayout)
    {
        const bool bIsPerInstance = VertexBufferLayout.GetInputRate() == EVertexInputRate::PerInstance;

        std::vector<D3D12_INPUT_ELEMENT_DESC> InputElements;
        InputElements.reserve(VertexBufferLayout.GetElementCount());

        uint32 SemanticIndex = 0;

        for (const FVertexBufferElement& Element : VertexBufferLayout)
        {
            // A matrix takes one attribute (and one location) per row.
            uint32 RowCount = 1;
            uint32 RowSize = Element.Size;
            DXGI_FORMAT RowFormat;

            switch (Element.DataType)
            {
                case EShaderDataType::Matrix3x3:
                {
                    RowCount = 3;
                    RowSize = 3 * sizeof(float);
                    RowFormat = DXGI_FORMAT_R32G32B32_FLOAT;
                    break;
                }

                case EShaderDataType::Matrix4x4:
                {
                    RowCount = 4;
                    RowSize = 4 * sizeof(float);
                    RowFormat = DXGI_FORMAT_R32G32B32A32_FLOAT;
                    break;
                }

                default: RowFormat = CD3D12Conversions::ConvertShaderDataType(Element.DataType); break;
            }

            for (uint32 Row = 0; Row < RowCount; ++Row)
            {
                D3D12_INPUT_ELEMENT_DESC InputElement = {};
                InputElement.SemanticName = VertexAttributeSemanticName;
                InputElement.SemanticIndex = SemanticIndex++;
                InputElement.Format = RowFormat;
                InputElement.InputSlot = 0;
                InputElement.AlignedByteOffset = Element.Offset + Row * RowSize;
                InputElement.InputSlotClass = bIsPerInstance ? D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA : D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
                InputElement.InstanceDataStepRate = bIsPerInstance ? 1 : 0;

                InputElements.push_back(InputElement);
            }
        }

        return InputElements;
    }
}

CD3D12GraphicsPipeline::CD3D12GraphicsPipeline(CD3D12Context& Context, const FGraphicsPipelineDescription& Description)
    : m_Context(Context), m_Description(Description), m_PrimitiveTopology(CD3D12Conversions::ConvertPrimitiveTopology(Description.PrimitiveTopology))
{
    verifyEnginef(CreatePipelineState(m_PipelineState), "Failed to create graphics pipeline '{}'!", m_Description.DebugName)
}

void CD3D12GraphicsPipeline::Invalidate()
{
    Microsoft::WRL::ComPtr<ID3D12PipelineState> NewPipelineState;
    if (!CreatePipelineState(NewPipelineState))
    {
        ENGINE_LOG_ERROR_TAG("D3D12RHI", "Failed to invalidate graphics pipeline '{}'! Keeping the previous pipeline state...", m_Description.DebugName);
        return;
    }

    // The old pipeline state can still be referenced by command lists the GPU hasn't finished, so we can't release it until the GPU is done with them.
    m_Context.WaitIdle();

    m_PipelineState = std::move(NewPipelineState);
}

bool CD3D12GraphicsPipeline::CreatePipelineState(Microsoft::WRL::ComPtr<ID3D12PipelineState>& OutPipelineState) const
{
    const std::shared_ptr<CD3D12Shader> Shader = std::dynamic_pointer_cast<CD3D12Shader>(m_Description.Shader);
    verifyEnginef(Shader, "Failed to create graphics pipeline '{}'! Its shader is missing or wasn't created for D3D12!", m_Description.DebugName)
    verifyEnginef(Shader->HasShaderStage(EShaderStage::Vertex) && Shader->HasShaderStage(EShaderStage::Fragment),
        "Failed to create graphics pipeline '{}'! Shader '{}' needs both a vertex and a fragment stage!", m_Description.DebugName, Shader->GetName())

    const FDepthStencilState& DepthStencilState = m_Description.DepthStencilState;

    // D3D12 rejects a PSO with depth/stencil enabled but no depth format.
    // Catch it here with a message that actually names the problematic pipeline.
    verifyEnginef((!DepthStencilState.bEnableDepthTesting && !DepthStencilState.bEnableDepthWriting && !DepthStencilState.bEnableStencil) ||
        m_Description.DepthFormat != EPixelFormat::Unknown, "Failed to create graphics pipeline '{}'! Depth/stencil is enabled but no depth format was given!",
        m_Description.DebugName)

    verifyEnginef(m_Description.ColorFormat != EPixelFormat::Unknown, "Failed to create graphics pipeline '{}'! It has no color format!", m_Description.DebugName)
    verifyEnginef(m_Description.SampleCount >= 1, "Failed to create graphics pipeline '{}'! Its sample count must be at least 1!", m_Description.DebugName)

    D3D12_GRAPHICS_PIPELINE_STATE_DESC PipelineStateDescription = {};
    PipelineStateDescription.pRootSignature = m_Context.GetRootSignature();
    PipelineStateDescription.VS = Shader->GetBytecode(EShaderStage::Vertex);
    PipelineStateDescription.PS = Shader->GetBytecode(EShaderStage::Fragment);

    // Blend state. Only the first render target is used, matching the single FBlendState in the description.
    const FBlendState& BlendState = m_Description.BlendState;

    D3D12_RENDER_TARGET_BLEND_DESC& RenderTargetBlend = PipelineStateDescription.BlendState.RenderTarget[0];
    RenderTargetBlend.BlendEnable = BlendState.bEnableBlending ? TRUE : FALSE;
    RenderTargetBlend.LogicOpEnable = FALSE;
    RenderTargetBlend.SrcBlend = CD3D12Conversions::ConvertBlendFactor(BlendState.SrcColorBlendFactor, false);
    RenderTargetBlend.DestBlend = CD3D12Conversions::ConvertBlendFactor(BlendState.DstColorBlendFactor, false);
    RenderTargetBlend.BlendOp = CD3D12Conversions::ConvertBlendOperation(BlendState.ColorBlendOperation);
    RenderTargetBlend.SrcBlendAlpha = CD3D12Conversions::ConvertBlendFactor(BlendState.SrcAlphaBlendFactor, true);
    RenderTargetBlend.DestBlendAlpha = CD3D12Conversions::ConvertBlendFactor(BlendState.DstAlphaBlendFactor, true);
    RenderTargetBlend.BlendOpAlpha = CD3D12Conversions::ConvertBlendOperation(BlendState.AlphaBlendOperation);
    RenderTargetBlend.LogicOp = D3D12_LOGIC_OP_NOOP;
    RenderTargetBlend.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

    PipelineStateDescription.SampleMask = UINT_MAX;

    // Rasterizer state. LineWidth has no D3D12 equivalent so it's ignored here.
    const FRasterizerState& RasterizerState = m_Description.RasterizerState;

    PipelineStateDescription.RasterizerState.FillMode = CD3D12Conversions::ConvertFillMode(RasterizerState.FillMode);
    PipelineStateDescription.RasterizerState.CullMode = CD3D12Conversions::ConvertCullMode(RasterizerState.CullMode);
    PipelineStateDescription.RasterizerState.FrontCounterClockwise = RasterizerState.FrontFace == EFrontFace::CounterClockwise ? TRUE : FALSE;
    PipelineStateDescription.RasterizerState.DepthBias = D3D12_DEFAULT_DEPTH_BIAS;
    PipelineStateDescription.RasterizerState.DepthBiasClamp = D3D12_DEFAULT_DEPTH_BIAS_CLAMP;
    PipelineStateDescription.RasterizerState.SlopeScaledDepthBias = D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS;
    PipelineStateDescription.RasterizerState.DepthClipEnable = TRUE;
    PipelineStateDescription.RasterizerState.MultisampleEnable = FALSE;
    PipelineStateDescription.RasterizerState.AntialiasedLineEnable = FALSE;
    PipelineStateDescription.RasterizerState.ForcedSampleCount = 0;
    PipelineStateDescription.RasterizerState.ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;

    const bool bDepthEnabled = DepthStencilState.bEnableDepthTesting || DepthStencilState.bEnableDepthWriting;

    PipelineStateDescription.DepthStencilState.DepthEnable = bDepthEnabled ? TRUE : FALSE;
    PipelineStateDescription.DepthStencilState.DepthWriteMask = DepthStencilState.bEnableDepthWriting ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
    PipelineStateDescription.DepthStencilState.DepthFunc = DepthStencilState.bEnableDepthTesting ?
        CD3D12Conversions::ConvertCompareOperation(DepthStencilState.DepthCompareOp) : D3D12_COMPARISON_FUNC_ALWAYS;

    // The description only says whether stencil is on, not how it behaves, so it's on with pass-through operations for now.
    constexpr D3D12_DEPTH_STENCILOP_DESC DefaultStencilOperation =
    {
        .StencilFailOp = D3D12_STENCIL_OP_KEEP,
        .StencilDepthFailOp = D3D12_STENCIL_OP_KEEP,
        .StencilPassOp = D3D12_STENCIL_OP_KEEP,
        .StencilFunc = D3D12_COMPARISON_FUNC_ALWAYS
    };

    PipelineStateDescription.DepthStencilState.StencilEnable = DepthStencilState.bEnableStencil ? TRUE : FALSE;
    PipelineStateDescription.DepthStencilState.StencilReadMask = D3D12_DEFAULT_STENCIL_READ_MASK;
    PipelineStateDescription.DepthStencilState.StencilWriteMask = D3D12_DEFAULT_STENCIL_WRITE_MASK;
    PipelineStateDescription.DepthStencilState.FrontFace = DefaultStencilOperation;
    PipelineStateDescription.DepthStencilState.BackFace = DefaultStencilOperation;

    // Input layout. The semantic name strings are string literals, so they outlive the call.
    const std::vector<D3D12_INPUT_ELEMENT_DESC> InputElements = BuildInputLayout(m_Description.VertexBufferLayout);

    PipelineStateDescription.InputLayout.pInputElementDescs = InputElements.empty() ? nullptr : InputElements.data();
    PipelineStateDescription.InputLayout.NumElements = static_cast<UINT>(InputElements.size());

    PipelineStateDescription.IBStripCutValue = D3D12_INDEX_BUFFER_STRIP_CUT_VALUE_DISABLED;
    PipelineStateDescription.PrimitiveTopologyType = CD3D12Conversions::ConvertPrimitiveTopologyType(m_Description.PrimitiveTopology);

    // Render target formats. These have to match what we actually draw into at draw time, which is why they're part of the description.
    PipelineStateDescription.NumRenderTargets = 1;
    PipelineStateDescription.RTVFormats[0] = CD3D12Conversions::ConvertPixelFormat(m_Description.ColorFormat);
    PipelineStateDescription.DSVFormat = CD3D12Conversions::ConvertPixelFormat(m_Description.DepthFormat);

    PipelineStateDescription.SampleDesc.Count = m_Description.SampleCount;
    PipelineStateDescription.SampleDesc.Quality = 0;

    PipelineStateDescription.NodeMask = 0;
    PipelineStateDescription.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;

    ID3D12Device10* Device = m_Context.GetDevice().GetHandle();
    if (!D3D12_CHECK(Device->CreateGraphicsPipelineState(&PipelineStateDescription, IID_PPV_ARGS(&OutPipelineState))))
        return false;

    // The debug object name shows up in the debug layer's messages and in graphics debuggers like PIX and RenderDoc. It takes a narrow string.
    OutPipelineState->SetPrivateData(WKPDID_D3DDebugObjectName, static_cast<UINT>(m_Description.DebugName.size()), m_Description.DebugName.c_str());

    return true;
}
