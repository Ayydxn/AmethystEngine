#include "AmethystPCH.h"
#include "D3D12ResourceUtils.h"

void CD3D12ResourceUtils::TransitionBuffer(ID3D12GraphicsCommandList7* CommandList, ID3D12Resource* Buffer, D3D12_BARRIER_SYNC SyncBefore, D3D12_BARRIER_SYNC SyncAfter,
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

void CD3D12ResourceUtils::TransitionTextureLayout(ID3D12GraphicsCommandList7* CommandList, ID3D12Resource* Texture, D3D12_BARRIER_SYNC SyncBefore, D3D12_BARRIER_SYNC SyncAfter,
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

bool CD3D12ResourceUtils::UploadBufferDataViaStaging(CD3D12Device& Device, const CD3D12MemoryAllocator& MemoryAllocator, FAllocatedD3D12Buffer& DestinationBuffer,
    const void* Data, uint64 SizeInBytes, D3D12_BARRIER_ACCESS AfterBarrierAccess)
{
    if (SizeInBytes == 0)
        return true;

    FD3D12BufferAllocationInfo StagingBufferAllocationInfo = {};
    StagingBufferAllocationInfo.SizeInBytes = SizeInBytes;
    StagingBufferAllocationInfo.HeapType = D3D12_HEAP_TYPE_UPLOAD;
    StagingBufferAllocationInfo.bIsMappedPersistently = true;
    StagingBufferAllocationInfo.DebugName = "Staging Buffer";

    FAllocatedD3D12Buffer StagingBuffer = MemoryAllocator.AllocateBuffer(StagingBufferAllocationInfo);
    if (!StagingBuffer.Resource)
        return false;

    memcpy(StagingBuffer.MappedData, Data, SizeInBytes);

    const bool bDidUploadSucceed = Device.ImmediateSubmit([&](ID3D12GraphicsCommandList7* GraphicsCommandList)
    {
        // Out of wherever the buffer was last left (COMMON on the first upload, the resting access after that), so the copy can write to it
        TransitionBuffer(GraphicsCommandList, DestinationBuffer.Resource, DestinationBuffer.BarrierSync,
            D3D12_BARRIER_SYNC_COPY, DestinationBuffer.BarrierAccess, D3D12_BARRIER_ACCESS_COPY_DEST);

        GraphicsCommandList->CopyBufferRegion(DestinationBuffer.Resource, 0, StagingBuffer.Resource, 0, SizeInBytes);

        // and into the resting access, so later draws can read what was just written.
        TransitionBuffer(GraphicsCommandList, DestinationBuffer.Resource, D3D12_BARRIER_SYNC_COPY, D3D12_BARRIER_SYNC_DRAW,
            D3D12_BARRIER_ACCESS_COPY_DEST, AfterBarrierAccess);
    });

    DestinationBuffer.BarrierSync = D3D12_BARRIER_SYNC_DRAW;
    DestinationBuffer.BarrierAccess = AfterBarrierAccess;

    MemoryAllocator.DestroyBuffer(StagingBuffer);

    return bDidUploadSucceed;
}
