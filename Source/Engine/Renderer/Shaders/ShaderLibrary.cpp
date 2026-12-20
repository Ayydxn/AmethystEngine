#include "AmethystPCH.h"
#include "ShaderLibrary.h"
#include "Core/Logging/Logging.h"
#include "Engine/EngineContext.h"

void CShaderLibrary::Add(const std::string& Name, const std::shared_ptr<IShader>& Shader)
{
    if (m_Shaders.contains(Name))
    {
        ENGINE_LOG_WARN_TAG("Renderer", "Shader '{}' is already present in the shader library", Name);
        return;
    }

    m_Shaders[Name] = Shader;
}

void CShaderLibrary::Add(const std::shared_ptr<IShader>& Shader)
{
    Add(Shader->GetName(), Shader);
}

void CShaderLibrary::Load(const FShaderLoadContext& ShaderLoadContext, const std::filesystem::path& Filepath)
{
    const std::filesystem::path FullFilepath = Filepath.string() + ".slang";
    const std::shared_ptr<IShader> Shader = CreateShader(ShaderLoadContext.RHIBackend, *ShaderLoadContext.RHIContext, *ShaderLoadContext.ShaderCompiler,
        FullFilepath);

    Add(Shader);
}

void CShaderLibrary::Load(const FShaderLoadContext& ShaderLoadContext, const std::string& Name, const std::filesystem::path& Filepath)
{
    const std::filesystem::path FullFilepath = Filepath.string() + ".slang";
    const std::shared_ptr<IShader> Shader = CreateShader(ShaderLoadContext.RHIBackend, *ShaderLoadContext.RHIContext, *ShaderLoadContext.ShaderCompiler,
        FullFilepath);

    Add(Name, Shader);
}

const std::shared_ptr<IShader>& CShaderLibrary::GetShader(const std::string& Name) const
{
    verifyEnginef(m_Shaders.contains(Name), "Shader '{}' wasn't found in the shader library!", Name)

    return m_Shaders.at(Name);
}
