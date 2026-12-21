#include "AmethystPCH.h"
#include "D3D12BarrierUtils.h"

void CD3D12BarrierUtils::TransitionBuffer(ID3D12GraphicsCommandList7* CommandList, ID3D12Resource* Buffer, D3D12_BARRIER_SYNC SyncBefore, D3D12_BARRIER_SYNC SyncAfter,
    D3D12_BARRIER_ACCESS AccessBefore, D3D12_BARRIER_ACCESS AccessAfter)
{
    D3D12_BUFFER_BARRIER BufferBarrier;
    BufferBarrier.SyncBefore = SyncBefore;
    BufferBarrier.SyncAfter = SyncAfter;
    BufferBarrier.AccessBefore = AccessBefore;
    BufferBarrier.AccessAfter = AccessAfter;
    BufferBarrier.pResource = Buffer;
    BufferBarrier.Offset = 0;
    BufferBarrier.Size = UINT64_MAX;

    D3D12_BARRIER_GROUP BarrierGroup;
    BarrierGroup.Type = D3D12_BARRIER_TYPE_BUFFER;
    BarrierGroup.NumBarriers = 1;
    BarrierGroup.pBufferBarriers = &BufferBarrier;

    CommandList->Barrier(1, &BarrierGroup);
}

void CD3D12BarrierUtils::TransitionTextureLayout(ID3D12GraphicsCommandList7* CommandList, ID3D12Resource* Texture, D3D12_BARRIER_SYNC SyncBefore, D3D12_BARRIER_SYNC SyncAfter,
    D3D12_BARRIER_ACCESS AccessBefore, D3D12_BARRIER_ACCESS AccessAfter, D3D12_BARRIER_LAYOUT LayoutBefore, D3D12_BARRIER_LAYOUT LayoutAfter)
{
    D3D12_TEXTURE_BARRIER TextureBarrier = {};
    TextureBarrier.SyncBefore = SyncBefore;
    TextureBarrier.SyncAfter = SyncAfter;
    TextureBarrier.AccessBefore = AccessBefore;
    TextureBarrier.AccessAfter = AccessAfter;
    TextureBarrier.LayoutBefore = LayoutBefore;
    TextureBarrier.LayoutAfter = LayoutAfter;
    TextureBarrier.pResource = Texture;
    TextureBarrier.Flags = D3D12_TEXTURE_BARRIER_FLAG_NONE;

    // With NumMipLevels set to 0, IndexOrFirstMipLevel is read as an absolute subresource index, and 0xFFFFFFFF means "all subresources".
    TextureBarrier.Subresources.IndexOrFirstMipLevel = 0xFFFFFFFF;
    TextureBarrier.Subresources.NumMipLevels = 0;

    // Barriers are submitted in groups, and every barrier in a group has to be the same type (texture, buffer or global).
    D3D12_BARRIER_GROUP BarrierGroup = {};
    BarrierGroup.Type = D3D12_BARRIER_TYPE_TEXTURE;
    BarrierGroup.NumBarriers = 1;
    BarrierGroup.pTextureBarriers = &TextureBarrier;

    CommandList->Barrier(1, &BarrierGroup);
}
