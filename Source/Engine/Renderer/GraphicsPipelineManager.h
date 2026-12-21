#pragma once

#include "RHICore/GraphicsPipeline.h"
#include "RHICore/RHIContext.h"

#include <memory>
#include <string>
#include <unordered_map>

class CGraphicsPipelineManager
{
public:
    CGraphicsPipelineManager(ERHIBackend RHIBackend, IRHIContext& RHIContext)
        : m_RHIBackend(RHIBackend), m_RHIContext(RHIContext) {}

    CGraphicsPipelineManager(const CGraphicsPipelineManager&) = delete;
    CGraphicsPipelineManager& operator=(const CGraphicsPipelineManager&) = delete;

    // Returns the pipeline for this description, building it first if no pipeline with an identical description exists yet.
    // The name becomes a handle to that pipeline for GetGraphicsPipeline().
    //
    // Descriptions are compared the way FGraphicsPipelineDescription::operator== does, which ignores DebugName. So registering a second name for a description that
    // already has a pipeline gives you that same pipeline (with the debug name it was created with) instead of a duplicate.
    const std::shared_ptr<IGraphicsPipeline>& GetOrCreate(const std::string& Name, const FGraphicsPipelineDescription& GraphicsPipelineDescription);

    // Returns the pipeline that was registered under the given name. It's an error to ask for a name that was never registered.
    const std::shared_ptr<IGraphicsPipeline>& GetGraphicsPipeline(const std::string& Name) const;

    // Waits for the GPU to go idle, then releases every pipeline the manager holds. Anything else still holding one of them keeps it alive, so call this before the
    // RHI context is destroyed, since pipelines hold API objects that have to be released before then.
    void Clear();
private:
    // The description is the key itself. std::hash<FGraphicsPipelineDescription> picks the bucket and operator== settles collisions, which is exactly what
    // unordered_map already does, so there's no collision case for us to handle ourselves.
    std::unordered_map<FGraphicsPipelineDescription, std::shared_ptr<IGraphicsPipeline>> m_Pipelines;

    // Name -> Graphics Pipeline. Several names can point at the same pipeline, and each entry shares ownership of it with m_Pipelines.
    std::unordered_map<std::string, std::shared_ptr<IGraphicsPipeline>> m_NamedPipelines;

    ERHIBackend m_RHIBackend;

    IRHIContext& m_RHIContext;
};
