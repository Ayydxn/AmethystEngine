#pragma once

#include "CommandBuffer.h"
#include "GraphicsPipeline.h"
#include "IndexBuffer.h"
#include "RenderPass.h"
#include "RHIContext.h"

class IDynamicRHI
{
public:
    virtual ~IDynamicRHI() = default;

    IDynamicRHI(const IDynamicRHI&) = delete;
    IDynamicRHI& operator=(const IDynamicRHI&) = delete;

    virtual ERHIFrameStatus BeginFrame() = 0;
    virtual bool EndFrame() = 0;

    virtual void BeginRenderPass(const FRenderPassDescription& Description) = 0;
    virtual void EndRenderPass() = 0;

    virtual void BindGraphicsPipeline(const IGraphicsPipeline& GraphicsPipeline) = 0;
    virtual void BindVertexBuffer(const IVertexBuffer& VertexBuffer) = 0;
    virtual void BindIndexBuffer(const IIndexBuffer& IndexBuffer) = 0;
    virtual void SetConstants(const void* Data, uint32 SizeInBytes) = 0;
    virtual void Draw(uint32 VertexCount = 0) = 0;
    virtual void DrawIndexed(uint32 IndexCount, uint32 InstanceCount = 1, uint32 FirstIndex = 0) = 0;

    virtual ICommandBuffer& GetCurrentCommandBuffer() = 0;
    virtual uint32 GetBackBufferWidth() const = 0;
    virtual uint32 GetBackBufferHeight() const = 0;
    virtual uint32 GetCurrentFrameIndex() const = 0;
    virtual uint32 GetFramesInFlight() const = 0;
    virtual uint32 GetDrawCallCount() const = 0;
protected:
    IDynamicRHI() = default;
};

std::unique_ptr<IDynamicRHI> CreateDynamicRHI(ERHIBackend RHIBackend, IRHIContext& RHIContext);
