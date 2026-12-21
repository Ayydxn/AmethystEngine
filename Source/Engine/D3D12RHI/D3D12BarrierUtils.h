#pragma once

#include <d3d12.h>

class CD3D12BarrierUtils
{
public:
    static void TransitionBuffer(ID3D12GraphicsCommandList7* CommandList, ID3D12Resource* Buffer, D3D12_BARRIER_SYNC SyncBefore, D3D12_BARRIER_SYNC SyncAfter,
        D3D12_BARRIER_ACCESS AccessBefore, D3D12_BARRIER_ACCESS AccessAfter);

    static void TransitionTextureLayout(ID3D12GraphicsCommandList7* CommandList, ID3D12Resource* Texture, D3D12_BARRIER_SYNC SyncBefore, D3D12_BARRIER_SYNC SyncAfter,
        D3D12_BARRIER_ACCESS AccessBefore, D3D12_BARRIER_ACCESS AccessAfter, D3D12_BARRIER_LAYOUT LayoutBefore, D3D12_BARRIER_LAYOUT LayoutAfter);
};
