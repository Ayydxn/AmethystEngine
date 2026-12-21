#include "AmethystPCH.h"
#include "GraphicsPipelineManager.h"
#include "Core/Logging/Logging.h"

const std::shared_ptr<IGraphicsPipeline>& CGraphicsPipelineManager::GetOrCreate(const std::string& Name, const FGraphicsPipelineDescription& GraphicsPipelineDescription)
{
    auto PipelineIterator = m_Pipelines.find(GraphicsPipelineDescription);
    if (PipelineIterator == m_Pipelines.end())
    {
        std::shared_ptr<IGraphicsPipeline> NewGraphicsPipeline = CreateGraphicsPipeline(m_RHIBackend, m_RHIContext, GraphicsPipelineDescription);
        PipelineIterator = m_Pipelines.emplace(GraphicsPipelineDescription, std::move(NewGraphicsPipeline)).first;
    }

    const std::shared_ptr<IGraphicsPipeline>& GraphicsPipeline = PipelineIterator->second;

    const auto [NameIterator, bWasInserted] = m_NamedPipelines.try_emplace(Name, GraphicsPipeline);
    if (!bWasInserted && NameIterator->second != GraphicsPipeline)
    {
        ENGINE_LOG_WARN_TAG("Renderer", "Graphics pipeline name '{}' was already registered for a different pipeline! It now points at the new one.", Name);

        NameIterator->second = GraphicsPipeline;
    }

    return GraphicsPipeline;
}

const std::shared_ptr<IGraphicsPipeline>& CGraphicsPipelineManager::GetGraphicsPipeline(const std::string& Name) const
{
    const auto NameIterator = m_NamedPipelines.find(Name);
    verifyEnginef(NameIterator != m_NamedPipelines.end(), "Graphics pipeline '{}' wasn't found in the graphics pipeline manager!", Name)

    return NameIterator->second;
}

void CGraphicsPipelineManager::Clear()
{
    m_RHIContext.WaitIdle();

    m_NamedPipelines.clear();
    m_Pipelines.clear();
}
