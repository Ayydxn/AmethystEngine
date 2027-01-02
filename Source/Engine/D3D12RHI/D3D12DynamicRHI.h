#pragma once

#include "D3D12CommandBuffer.h"
#include "D3D12Context.h"
#include "Renderer/Renderer.h"
#include "RHICore/DynamicRHI.h"

class CD3D12DynamicRHI final : public IDynamicRHI
{
public:
    explicit CD3D12DynamicRHI(CD3D12Context& D3D12Context);
    ~CD3D12DynamicRHI() override = default;

    ERHIFrameStatus BeginFrame() override;
    bool EndFrame() override;

    void BeginRenderPass(const FRenderPassDescription& Description) override;
    void EndRenderPass() override;

    void BindGraphicsPipeline(const IGraphicsPipeline& GraphicsPipeline) override;
    void BindVertexBuffer(const IVertexBuffer& VertexBuffer) override;
    void BindIndexBuffer(const IIndexBuffer& IndexBuffer) override;
    void SetConstants(const void* Data, uint32 SizeInBytes) override;
    void Draw(uint32 VertexCount) override;
    void DrawIndexed(uint32 IndexCount, uint32 InstanceCount, uint32 FirstIndex) override;

    ICommandBuffer& GetCurrentCommandBuffer() override { return m_CommandBuffer; }
    uint32 GetBackBufferWidth() const override { return m_SwapChain.GetWidth(); }
    uint32 GetBackBufferHeight() const override { return m_SwapChain.GetHeight(); }
    uint32 GetCurrentFrameIndex() const override { return m_FrameIndex; }
    uint32 GetFramesInFlight() const override { return m_D3D12Context.GetConfig().FramesInFlight; }
    uint32 GetDrawCallCount() const override { return m_DrawCallCount; }
private:
    class CD3D12Texture* m_CurrentColorTarget = nullptr;

    CD3D12Context& m_D3D12Context;
    CD3D12SwapChain& m_SwapChain;
    CD3D12CommandContext& m_CommandContext;
    CD3D12CommandBuffer m_CommandBuffer;

    uint32 m_FrameIndex = 0;
    uint32 m_DrawCallCount = 0;

    bool bIsInRenderPass = false;
};
