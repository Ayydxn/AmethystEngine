#include "AmethystPCH.h"
#include "D3D12DynamicRHI.h"
#include "D3D12BarrierUtils.h"

CD3D12DynamicRHI::CD3D12DynamicRHI(CD3D12Context& D3D12Context)
    : m_D3D12Context(D3D12Context), m_SwapChain(D3D12Context.GetSwapChain()), m_CommandContext(D3D12Context.GetCommandContext()) {}

ERHIFrameStatus CD3D12DynamicRHI::BeginFrame()
{
    // Resizes and minimize/restore are applied here, before anything is recorded.
    if (!m_SwapChain.ApplyPendingResize())
        return ERHIFrameStatus::Error;

    if (!m_SwapChain.IsRenderable())
        return ERHIFrameStatus::NotReady;

    if (!m_CommandContext.BeginFrame(m_FrameIndex))
        return ERHIFrameStatus::Error;

    ID3D12GraphicsCommandList7* CommandList = m_CommandContext.GetCommandList();

    CD3D12BarrierUtils::TransitionTextureLayout(CommandList, m_SwapChain.GetCurrentBackBuffer(), D3D12_BARRIER_SYNC_NONE,
        D3D12_BARRIER_SYNC_RENDER_TARGET, D3D12_BARRIER_ACCESS_NO_ACCESS, D3D12_BARRIER_ACCESS_RENDER_TARGET,
        D3D12_BARRIER_LAYOUT_PRESENT, D3D12_BARRIER_LAYOUT_RENDER_TARGET);

    // Temporary: this clear moves into the renderer once there's something to draw.
    constexpr float ClearColor[4] = { 0.25f, 0.25f, 0.25f, 1.0f };
    CommandList->ClearRenderTargetView(m_SwapChain.GetCurrentRenderTargetView(), ClearColor, 0, nullptr);

    return ERHIFrameStatus::Ready;
}

bool CD3D12DynamicRHI::EndFrame()
{
    CD3D12BarrierUtils::TransitionTextureLayout(m_CommandContext.GetCommandList(), m_SwapChain.GetCurrentBackBuffer(), D3D12_BARRIER_SYNC_RENDER_TARGET,
    D3D12_BARRIER_SYNC_NONE, D3D12_BARRIER_ACCESS_RENDER_TARGET, D3D12_BARRIER_ACCESS_NO_ACCESS, D3D12_BARRIER_LAYOUT_RENDER_TARGET,
    D3D12_BARRIER_LAYOUT_PRESENT);

    if (!m_CommandContext.Submit())
        return false;

    const bool bSwapChainPresentationResult = m_SwapChain.Present();

    m_FrameIndex = (m_FrameIndex + 1) % CD3D12Context::DefaultFramesInFlight;

    return bSwapChainPresentationResult;
}
