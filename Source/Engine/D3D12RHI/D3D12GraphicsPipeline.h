#pragma once

#include "D3D12Context.h"
#include "RHICore/GraphicsPipeline.h"

#include <d3d12.h>
#include <wrl/client.h>

class CD3D12GraphicsPipeline final : public IGraphicsPipeline
{
public:
    CD3D12GraphicsPipeline(CD3D12Context& Context, const FGraphicsPipelineDescription& Description);

    void Invalidate() override;

    ID3D12PipelineState* GetPipelineState() const { return m_PipelineState.Get(); }
    D3D_PRIMITIVE_TOPOLOGY GetPrimitiveTopology() const { return m_PrimitiveTopology; }
private:
    bool CreatePipelineState(Microsoft::WRL::ComPtr<ID3D12PipelineState>& OutPipelineState) const;
private:
    Microsoft::WRL::ComPtr<ID3D12PipelineState> m_PipelineState;

    CD3D12Context& m_Context;

    FGraphicsPipelineDescription m_Description;

    D3D_PRIMITIVE_TOPOLOGY m_PrimitiveTopology;
};
