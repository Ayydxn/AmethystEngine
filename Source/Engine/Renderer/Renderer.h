#pragma once

#include "GraphicsPipelineManager.h"
#include "Core/CoreDefines.h"
#include "RHICore/DynamicRHI.h"
#include "RHICore/RHIContext.h"
#include "Shaders/ShaderCompiler.h"
#include "Shaders/ShaderLibrary.h"

class AMETHYST_API CRenderer
{
public:
    explicit CRenderer(ERHIBackend RHIBackend, IRHIContext& RHIContext, IDynamicRHI& DynamicRHI)
        : m_RHIBackend(RHIBackend), m_RHIContext(RHIContext), m_DynamicRHI(DynamicRHI), m_ShaderCompiler(), m_GraphicsPipelineManager(RHIBackend, RHIContext) {}

    CRenderer(const CRenderer&) = delete;
    CRenderer& operator=(const CRenderer&) = delete;

    void Initialize();
    void Shutdown();

    ERHIFrameStatus BeginFrame() const;
    bool EndFrame() const;

    void BeginRenderPass(const FRenderPassDescription& Description) const;
    void EndRenderPass() const;

    void BindGraphicsPipeline(const IGraphicsPipeline& GraphicsPipeline) const;
    void BindVertexBuffer(const IVertexBuffer& VertexBuffer) const;
    void BindIndexBuffer(const IIndexBuffer& IndexBuffer) const;
    void SetConstants(const void* Data, uint32 SizeInBytes) const;
    void Draw(uint32 VertexCount = 0) const;
    void DrawIndexed(uint32 IndexCount, uint32 InstanceCount = 1, uint32 FirstIndex = 0) const;

    void AddShader(const std::shared_ptr<IShader>& Shader);

    void LoadShader(const std::filesystem::path& Filepath);
    void LoadShader(const std::string& Name, const std::filesystem::path& Filepath);

    ERHIBackend GetRHIBackend() const { return m_RHIBackend; }
    IRHIContext& GetRHIContext() const { return m_RHIContext; }
    IDynamicRHI& GetDynamicRHI() const { return m_DynamicRHI; }

    const std::shared_ptr<IGraphicsPipeline>& GetGraphicsPipeline(const std::string& Name) const { return m_GraphicsPipelineManager.GetGraphicsPipeline(Name); }

    ICommandBuffer& GetCurrentCommandBuffer() const { return m_DynamicRHI.GetCurrentCommandBuffer(); }
    uint32 GetCurrentFrameIndex() const { return m_DynamicRHI.GetCurrentFrameIndex(); }
    uint32 GetFramesInFlight() const { return m_DynamicRHI.GetFramesInFlight(); }
private:
    FShaderLoadContext MakeShaderLoadContext();
private:
    ERHIBackend m_RHIBackend;
    IRHIContext& m_RHIContext;
    IDynamicRHI& m_DynamicRHI;

    CShaderCompiler m_ShaderCompiler;
    CShaderLibrary m_ShaderLibrary;
    CGraphicsPipelineManager m_GraphicsPipelineManager;

};
