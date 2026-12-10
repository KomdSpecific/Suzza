#include "PipelineCache.h"
#include "VulkanResourceManager.h"
#include "factory/PipelineFactories.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	void PipelineCache::Init(const DeviceContext& Context)
	{
		m_deviceContext = Context;
	}

	void PipelineCache::Destroy()
	{
		for (auto& pipeline : m_pipelines)
		{
			pipeline.second->Destroy();
		}
		m_pipelines.clear();
	}

	Pipeline* PipelineCache::GetOrCreate(const PipelineKey& Key)
	{
		if (!Key.IsValid())
		{
			SUZZA_LOG_ERROR("管线缓存: Key 不合法!");
			return nullptr;
		}

		auto it = m_pipelines.find(Key);
		if (it != m_pipelines.end())
		{
			return it->second.get();
		}

		PipelineSpec spec = Key.bGrid ?
			suz_pipeline::CreateDefaultGridPipelineSpec(m_deviceContext, Key.vertexShaderPath, Key.fragmentShaderPath, Key.pipelineLayout, Key.renderPass) :
			suz_pipeline::CreateDefaultGraphicsPipelineSpec(m_deviceContext, Key.vertexShaderPath, Key.fragmentShaderPath, Key.pipelineLayout, Key.renderPass);

		UniquePtr<Pipeline> pipeline = UniquePtr<Pipeline>(new Pipeline());
		if (!pipeline->Create(spec))
		{
			SUZZA_LOG_ERROR("管线缓存: 创建失败!");
			return nullptr;
		}

		Pipeline* result = pipeline.get();
		m_pipelines.emplace(Key, std::move(pipeline));
		return result;
	}
}