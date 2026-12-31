#include "AmethystPCH.h"
#include "D3D12VertexBuffer.h"
#include "D3D12ResourceUtils.h"

CD3D12VertexBuffer::CD3D12VertexBuffer(CD3D12Context& Context, const FVertexBufferDescription& Description)
    : m_Context(Context)
{
    m_SizeInBytes = Description.SizeInBytes;
    m_Usage = Description.Usage;
    m_Layout = Description.Layout;

    FD3D12BufferAllocationInfo BufferAllocationInfo = {};
    BufferAllocationInfo.SizeInBytes = Description.SizeInBytes;
    BufferAllocationInfo.DebugName = Description.DebugName;

    if (Description.Usage == EVertexBufferUsage::Dynamic)
    {
        // Lives in CPU-writable memory the GPU reads directly. SetData() is just a memcpy into the persistent mapping.
        BufferAllocationInfo.HeapType = D3D12_HEAP_TYPE_UPLOAD;
        BufferAllocationInfo.bIsMappedPersistently = true;
    }
    else
    {
        // Lives in GPU-only memory. Data gets there through a staging buffer, so the buffer is created in the state it rests in between uploads.
        BufferAllocationInfo.HeapType = D3D12_HEAP_TYPE_DEFAULT;
    }

    m_AllocatedBuffer = m_Context.GetMemoryAllocator().AllocateBuffer(BufferAllocationInfo);
    verifyEnginef(m_AllocatedBuffer.Resource, "Failed to create a vertex buffer of {} bytes!", Description.SizeInBytes)

    if (Description.InitialData)
        SetData(Description.InitialData, Description.SizeInBytes);
}

CD3D12VertexBuffer::~CD3D12VertexBuffer()
{
    m_Context.GetMemoryAllocator().DestroyBuffer(m_AllocatedBuffer);
}

void CD3D12VertexBuffer::SetData(const void* Data, uint64 SizeInBytes, uint64 OffsetInBytes)
{
    verifyEnginef(OffsetInBytes + SizeInBytes <= m_SizeInBytes, "Attempted to write {} bytes at offset {} into a vertex buffer only {} bytes large!",
        SizeInBytes, OffsetInBytes, m_SizeInBytes)

    if (m_Usage == EVertexBufferUsage::Dynamic)
    {
        memcpy(static_cast<uint8*>(m_AllocatedBuffer.MappedData) + OffsetInBytes, Data, SizeInBytes);
    }
    else
    {
        verifyEnginef(OffsetInBytes == 0, "Offset writes are only supported for dynamic vertex buffers!")

        const bool bDidBufferUploadSucceed = CD3D12ResourceUtils::UploadBufferDataViaStaging(m_Context.GetDevice(), m_Context.GetMemoryAllocator(),
            m_AllocatedBuffer, Data, SizeInBytes, D3D12_BARRIER_ACCESS_VERTEX_BUFFER);

        verifyEnginef(bDidBufferUploadSucceed, "Failed to upload {} bytes into a vertex buffer!", SizeInBytes)
    }
}

D3D12_VERTEX_BUFFER_VIEW CD3D12VertexBuffer::GetView() const
{
    return
    {
        .BufferLocation = m_AllocatedBuffer.Resource->GetGPUVirtualAddress(),
        .SizeInBytes = static_cast<uint32>(m_SizeInBytes),
        .StrideInBytes = m_Layout.GetStride()
    };
}
