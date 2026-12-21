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

    void AddShader(const std::shared_ptr<IShader>& Shader);

    void LoadShader(const std::filesystem::path& Filepath);
    void LoadShader(const std::string& Name, const std::filesystem::path& Filepath);

    const std::shared_ptr<IShader>& GetShader(const std::string& Name) const { return m_ShaderLibrary.GetShader(Name); }

    ERHIBackend GetRHIBackend() const { return m_RHIBackend; }
    IRHIContext& GetRHIContext() const { return m_RHIContext; }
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
