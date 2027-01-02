#include "AmethystPCH.h"
#include "D3D12DynamicRHI.h"
#include "D3D12GraphicsPipeline.h"
#include "D3D12IndexBuffer.h"
#include "D3D12ResourceUtils.h"
#include "D3D12Texture.h"
#include "D3D12VertexBuffer.h"
#include "D3D12TracyAdapter.h"

CD3D12DynamicRHI::CD3D12DynamicRHI(CD3D12Context& D3D12Context)
    : m_D3D12Context(D3D12Context), m_SwapChain(D3D12Context.GetSwapChain()), m_CommandContext(D3D12Context.GetCommandContext()), m_CommandBuffer(m_CommandContext) {}

ERHIFrameStatus CD3D12DynamicRHI::BeginFrame()
{
    m_DrawCallCount = 0;

    // Resizes and minimize/restore are applied here, before anything is recorded.
    if (!m_SwapChain.ApplyPendingResize())
        return ERHIFrameStatus::Error;

    if (!m_SwapChain.IsRenderable())
        return ERHIFrameStatus::NotReady;

    if (!m_CommandContext.BeginFrame(m_FrameIndex))
        return ERHIFrameStatus::Error;

    ID3D12GraphicsCommandList7* CommandList = m_CommandContext.GetCommandList();

    CD3D12ResourceUtils::TransitionTextureLayout(CommandList, m_SwapChain.GetCurrentBackBuffer(), D3D12_BARRIER_SYNC_NONE,
        D3D12_BARRIER_SYNC_RENDER_TARGET, D3D12_BARRIER_ACCESS_NO_ACCESS, D3D12_BARRIER_ACCESS_RENDER_TARGET,
        D3D12_BARRIER_LAYOUT_PRESENT, D3D12_BARRIER_LAYOUT_RENDER_TARGET);

    ID3D12DescriptorHeap* DescriptorHeaps[] = { m_D3D12Context.GetResourceDescriptorHeap(), m_D3D12Context.GetSamplerDescriptorHeap() };
    CommandList->SetDescriptorHeaps(2, DescriptorHeaps);
    CommandList->SetGraphicsRootSignature(m_D3D12Context.GetRootSignature());

    return ERHIFrameStatus::Ready;
}

bool CD3D12DynamicRHI::EndFrame()
{
    CD3D12ResourceUtils::TransitionTextureLayout(m_CommandContext.GetCommandList(), m_SwapChain.GetCurrentBackBuffer(), D3D12_BARRIER_SYNC_RENDER_TARGET,
        D3D12_BARRIER_SYNC_NONE, D3D12_BARRIER_ACCESS_RENDER_TARGET, D3D12_BARRIER_ACCESS_NO_ACCESS, D3D12_BARRIER_LAYOUT_RENDER_TARGET,
        D3D12_BARRIER_LAYOUT_PRESENT);

    if (!m_CommandContext.Submit())
        return false;

    const bool bSwapChainPresentationResult = m_SwapChain.Present();

    AMETHYST_PROFILE_D3D12_NEW_FRAME(m_D3D12Context.GetDevice().GetTracyContext());
    AMETHYST_PROFILE_D3D12_COLLECT(m_D3D12Context.GetDevice().GetTracyContext());

    m_FrameIndex = (m_FrameIndex + 1) % m_D3D12Context.GetConfig().FramesInFlight;

    return bSwapChainPresentationResult;
}

void CD3D12DynamicRHI::BeginRenderPass(const FRenderPassDescription& Description)
{
    verifyEnginef(!bIsInRenderPass, "{} called while there is already an active render pass!", __FUNCTION__)

    bIsInRenderPass = true;

    ID3D12GraphicsCommandList7* CommandList = m_CommandContext.GetCommandList();

    m_CurrentColorTarget = Description.ColorTarget ? &dynamic_cast<CD3D12Texture&>(*Description.ColorTarget) : nullptr;
    if (m_CurrentColorTarget)
    {
        verifyEnginef(m_CurrentColorTarget->IsRenderTarget(), "The color target wasn't created as a render target!")

        CD3D12ResourceUtils::TransitionTextureLayout(CommandList, m_CurrentColorTarget->GetHandle(), D3D12_BARRIER_SYNC_PIXEL_SHADING,
            D3D12_BARRIER_SYNC_RENDER_TARGET, D3D12_BARRIER_ACCESS_SHADER_RESOURCE, D3D12_BARRIER_ACCESS_RENDER_TARGET,
            D3D12_BARRIER_LAYOUT_SHADER_RESOURCE, D3D12_BARRIER_LAYOUT_RENDER_TARGET);
    }

    const D3D12_CPU_DESCRIPTOR_HANDLE RenderTargetView = m_CurrentColorTarget ? m_CurrentColorTarget->GetRenderTargetView() : m_SwapChain.GetCurrentRenderTargetView();
    const uint32 Width = m_CurrentColorTarget ? m_CurrentColorTarget->GetWidth() : m_SwapChain.GetWidth();
    const uint32 Height = m_CurrentColorTarget ? m_CurrentColorTarget->GetHeight() : m_SwapChain.GetHeight();

    CommandList->OMSetRenderTargets(1, &RenderTargetView, false, nullptr);

    if (Description.LoadOperation == ELoadOperation::Clear)
        CommandList->ClearRenderTargetView(RenderTargetView, &Description.ClearColor.x, 0, nullptr);

    const D3D12_VIEWPORT Viewport = {
        .TopLeftX = 0.0f,
        .TopLeftY = 0.0f,
        .Width = static_cast<float>(Width),
        .Height = static_cast<float>(Height),
        .MinDepth = 0.0f,
        .MaxDepth = 1.0f
    };

    const D3D12_RECT ScissorRect = {
        .left = 0,
        .top = 0,
        .right = static_cast<long>(Width),
        .bottom = static_cast<long>(Height)
    };

    CommandList->RSSetViewports(1, &Viewport);
    CommandList->RSSetScissorRects(1, &ScissorRect);
}

void CD3D12DynamicRHI::EndRenderPass()
{
    verifyEnginef(bIsInRenderPass, "{} called while there is no active render pass!", __FUNCTION__)

    bIsInRenderPass = false;

    if (m_CurrentColorTarget)
    {
        CD3D12ResourceUtils::TransitionTextureLayout(m_CommandBuffer.GetHandle(), m_CurrentColorTarget->GetHandle(),
            D3D12_BARRIER_SYNC_RENDER_TARGET, D3D12_BARRIER_SYNC_PIXEL_SHADING, D3D12_BARRIER_ACCESS_RENDER_TARGET,
            D3D12_BARRIER_ACCESS_SHADER_RESOURCE, D3D12_BARRIER_LAYOUT_RENDER_TARGET, D3D12_BARRIER_LAYOUT_SHADER_RESOURCE);

        m_CurrentColorTarget = nullptr;
    }
}

void CD3D12DynamicRHI::BindGraphicsPipeline(const IGraphicsPipeline& GraphicsPipeline)
{
    const auto& D3D12Pipeline = dynamic_cast<const CD3D12GraphicsPipeline&>(GraphicsPipeline);
    const auto GraphicsCommandList = m_CommandBuffer.GetHandle();

    GraphicsCommandList->SetPipelineState(D3D12Pipeline.GetPipelineState());
    GraphicsCommandList->IASetPrimitiveTopology(D3D12Pipeline.GetPrimitiveTopology());
}

void CD3D12DynamicRHI::BindVertexBuffer(const IVertexBuffer& VertexBuffer)
{
    const D3D12_VERTEX_BUFFER_VIEW VertexBufferView = dynamic_cast<const CD3D12VertexBuffer&>(VertexBuffer).GetView();
    const auto GraphicsCommandList = m_CommandBuffer.GetHandle();

    GraphicsCommandList->IASetVertexBuffers(0, 1, &VertexBufferView);
}

void CD3D12DynamicRHI::BindIndexBuffer(const IIndexBuffer& IndexBuffer)
{
    const D3D12_INDEX_BUFFER_VIEW IndexBufferView = dynamic_cast<const CD3D12IndexBuffer&>(IndexBuffer).GetView();
    const auto GraphicsCommandList = m_CommandBuffer.GetHandle();

    GraphicsCommandList->IASetIndexBuffer(&IndexBufferView);
}

void CD3D12DynamicRHI::SetConstants(const void* Data, uint32 SizeInBytes)
{
    verifyEnginef(SizeInBytes % 4 == 0 && SizeInBytes <= CD3D12RootSignature::RootConstantDWordCount * 4,
        "Constants must be a multiple of 4 bytes and no larger than the root constant block!")

    const auto GraphicsCommandList = m_CommandBuffer.GetHandle();

    GraphicsCommandList->SetGraphicsRoot32BitConstants(CD3D12RootSignature::RootConstantsParameterIndex, SizeInBytes / 4, Data,
        0);
}

void CD3D12DynamicRHI::Draw(uint32 VertexCount)
{
    const auto GraphicsCommandList = m_CommandBuffer.GetHandle();

    GraphicsCommandList->DrawInstanced(VertexCount, 1, 0, 0);

    m_DrawCallCount++;
}

void CD3D12DynamicRHI::DrawIndexed(uint32 IndexCount, uint32 InstanceCount, uint32 FirstIndex)
{
    const auto GraphicsCommandList = m_CommandBuffer.GetHandle();

    GraphicsCommandList->DrawIndexedInstanced(IndexCount, InstanceCount, FirstIndex, 0, 0);

    m_DrawCallCount++;
}
