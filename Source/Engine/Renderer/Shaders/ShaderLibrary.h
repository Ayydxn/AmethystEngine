#pragma once

#include "RHICore/Shader.h"

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>

struct FShaderLoadContext
{
    ERHIBackend RHIBackend;
    IRHIContext* RHIContext = nullptr;
    CShaderCompiler* ShaderCompiler = nullptr;
};

class CShaderLibrary
{
public:
    CShaderLibrary() = default;
    ~CShaderLibrary() = default;

    void Add(const std::string& Name, const std::shared_ptr<IShader>& Shader);
    void Add(const std::shared_ptr<IShader>& Shader);

    void Load(const FShaderLoadContext& ShaderLoadContext, const std::filesystem::path& Filepath);
    void Load(const FShaderLoadContext& ShaderLoadContext, const std::string& Name, const std::filesystem::path& Filepath);

    const std::shared_ptr<IShader>& GetShader(const std::string& Name) const;
private:
    std::unordered_map<std::string, std::shared_ptr<IShader>> m_Shaders;
};
