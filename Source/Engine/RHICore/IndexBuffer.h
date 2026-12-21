#pragma once

#include "RHICore/RHIContext.h"

struct FIndexBufferDescription
{
    uint64 SizeInBytes = 0;

    // Optional initial data, uploaded during creation via the same path SetData() uses later.
    // Leave null to create an empty/uninitialized buffer of SizeInBytes (typical for dynamic buffers that intend to get written to post-construction).
    const void* InitialData = nullptr;

    std::string_view DebugName = "Index Buffer";
};

class IIndexBuffer
{
public:
    virtual ~IIndexBuffer() = default;

    IIndexBuffer(const IIndexBuffer&) = delete;
    IIndexBuffer& operator=(const IIndexBuffer&) = delete;

    // Data must fit within the buffer's existing size (SizeInBytes at creation) - this writes into the existing allocation, it doesn't resize.
    // If you want to grow it, create a new buffer instead.
    virtual void SetData(const void* Data, uint64 SizeInBytes) = 0;

    uint64 GetSizeInBytes() const { return m_SizeInBytes; }

    uint32 GetCount() const { return static_cast<uint32>(m_SizeInBytes / sizeof(uint32)); }
protected:
    IIndexBuffer() = default;
protected:
    uint64 m_SizeInBytes = 0;
};

// TODO: (Ayydxn) Remove export macro. Only for test triangle.
AMETHYST_API std::shared_ptr<IIndexBuffer> CreateIndexBuffer(ERHIBackend RHIBackend, IRHIContext& RHIContext, const FIndexBufferDescription& Description);
