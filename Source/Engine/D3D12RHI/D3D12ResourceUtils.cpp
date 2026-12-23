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

    D3D12_BARRIER_GROUP BarrierGroup;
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

bool CD3D12ResourceUtils::UploadTextureData(CD3D12Device& Device, const CD3D12MemoryAllocator& MemoryAllocator, const FAllocatedD3D12Texture& DestinationTexture,
    std::span<const uint8> Data)
{
    const D3D12_RESOURCE_DESC TextureDescription = DestinationTexture.Resource->GetDesc();

    D3D12_PLACED_SUBRESOURCE_FOOTPRINT Footprint = {};
    UINT RowCount = 0;
    UINT64 RowSizeInBytes = 0;
    UINT64 StagingSizeInBytes = 0;

    Device.GetHandle()->GetCopyableFootprints(&TextureDescription, 0, 1, 0, &Footprint, &RowCount, &RowSizeInBytes,
        &StagingSizeInBytes);

    if (Data.size() != RowSizeInBytes * RowCount)
    {
        ENGINE_LOG_ERROR_TAG("D3D12RHI", "Texture data is {} bytes, but the texture needs exactly {} bytes!", Data.size(), RowSizeInBytes * RowCount);
        return false;
    }

    FD3D12BufferAllocationInfo StagingBufferAllocationInfo = {};
    StagingBufferAllocationInfo.SizeInBytes = StagingSizeInBytes;
    StagingBufferAllocationInfo.HeapType = D3D12_HEAP_TYPE_UPLOAD;
    StagingBufferAllocationInfo.bIsMappedPersistently = true;
    StagingBufferAllocationInfo.DebugName = "Texture Staging Buffer";

    FAllocatedD3D12Buffer StagingBuffer = MemoryAllocator.AllocateBuffer(StagingBufferAllocationInfo);
    if (!StagingBuffer.Resource)
        return false;

    for (UINT Row = 0; Row < RowCount; Row++)
    {
        memcpy(static_cast<uint8*>(StagingBuffer.MappedData) + Footprint.Offset + static_cast<size_t>(Row) * Footprint.Footprint.RowPitch,
            Data.data() + static_cast<size_t>(Row) * RowSizeInBytes, RowSizeInBytes);
    }

    const bool bDidUploadSucceed = Device.ImmediateSubmit([&](ID3D12GraphicsCommandList7* GraphicsCommandList)
    {
        // Waits for earlier draws that are still sampling the texture before it gets written over.
        TransitionTextureLayout(GraphicsCommandList, DestinationTexture.Resource, D3D12_BARRIER_SYNC_PIXEL_SHADING, D3D12_BARRIER_SYNC_COPY,
            D3D12_BARRIER_ACCESS_SHADER_RESOURCE, D3D12_BARRIER_ACCESS_COPY_DEST, D3D12_BARRIER_LAYOUT_SHADER_RESOURCE,
            D3D12_BARRIER_LAYOUT_COPY_DEST);

        D3D12_TEXTURE_COPY_LOCATION TextureCopyDestination;
        TextureCopyDestination.pResource = DestinationTexture.Resource;
        TextureCopyDestination.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        TextureCopyDestination.SubresourceIndex = 0;

        D3D12_TEXTURE_COPY_LOCATION TextureCopySource;
        TextureCopySource.pResource = StagingBuffer.Resource;
        TextureCopySource.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        TextureCopySource.PlacedFootprint = Footprint;

        GraphicsCommandList->CopyTextureRegion(&TextureCopyDestination, 0, 0, 0, &TextureCopySource, nullptr);

        TransitionTextureLayout(GraphicsCommandList, DestinationTexture.Resource, D3D12_BARRIER_SYNC_COPY, D3D12_BARRIER_SYNC_PIXEL_SHADING,
            D3D12_BARRIER_ACCESS_COPY_DEST, D3D12_BARRIER_ACCESS_SHADER_RESOURCE, D3D12_BARRIER_LAYOUT_COPY_DEST,
            D3D12_BARRIER_LAYOUT_SHADER_RESOURCE);
    });

    MemoryAllocator.DestroyBuffer(StagingBuffer);

    return bDidUploadSucceed;
}
