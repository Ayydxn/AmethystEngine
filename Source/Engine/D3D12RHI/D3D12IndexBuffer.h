#pragma once

#include "D3D12Context.h"
#include "RHICore/IndexBuffer.h"

class CD3D12IndexBuffer final : public IIndexBuffer
{
public:
    CD3D12IndexBuffer(CD3D12Context& Context, const FIndexBufferDescription& Description);
    ~CD3D12IndexBuffer() override;

    void SetData(const void* Data, uint64 SizeInBytes) override;

    ID3D12Resource* GetResource() const { return m_AllocatedBuffer.Resource; }
    D3D12_INDEX_BUFFER_VIEW GetView() const;
private:
    CD3D12Context& m_Context;

    FAllocatedD3D12Buffer m_AllocatedBuffer;
};
