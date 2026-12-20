#include "AmethystPCH.h"
#include "Shader.h"
#include "RHIContext.h"

#ifdef AMETHYST_PLATFORM_WIN64
    #include "D3D12RHI/D3D12Shader.h"
#endif

std::shared_ptr<IShader> CreateShader(ERHIBackend RHIBackend, [[maybe_unused]] IRHIContext& RHIContext, CShaderCompiler& ShaderCompiler, const std::string& Name,
    const std::string& Source)
{
    switch (RHIBackend)
    {
        case ERHIBackend::Vulkan: verifyEnginef(false, "Failed to create a shader! Vulkan isn't supported!") break;

        #ifdef AMETHYST_PLATFORM_WIN64
            case ERHIBackend::Direct3D11: verifyEnginef(false, "Failed to create a shader! DirectX 11 isn't supported!") break;
            case ERHIBackend::Direct3D12: return std::make_shared<CD3D12Shader>(ShaderCompiler, Name, Source);
        #endif

        case ERHIBackend::Metal: verifyEnginef(false, "Failed to create a shader! Metal isn't supported!") break;
    }

    verifyEnginef(false, "Failed to create a shader! An unknown/unsupported RHI backend was requested!")
    return nullptr;
}

std::shared_ptr<IShader> CreateShader(ERHIBackend RHIBackend, [[maybe_unused]] IRHIContext& RHIContext, CShaderCompiler& ShaderCompiler, const std::filesystem::path& Filepath,
    bool bForceRecompile)
{
    switch (RHIBackend)
    {
        case ERHIBackend::Vulkan: verifyEnginef(false, "Failed to create a shader! Vulkan isn't supported!") break;

        #ifdef AMETHYST_PLATFORM_WIN64
            case ERHIBackend::Direct3D11: verifyEnginef(false, "Failed to create a shader! DirectX 11 isn't supported!") break;
            case ERHIBackend::Direct3D12: return std::make_shared<CD3D12Shader>(ShaderCompiler, Filepath, bForceRecompile);
        #endif

        case ERHIBackend::Metal: verifyEnginef(false, "Failed to create a shader! Metal isn't supported!") break;
    }

    verifyEnginef(false, "Failed to create a shader! An unknown/unsupported RHI backend was requested!")
    return nullptr;
}
