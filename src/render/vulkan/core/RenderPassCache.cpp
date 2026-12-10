#include "RenderPassCache.h"
#include "factory/RenderPassFactories.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	void RenderPassCache::Destroy()
	{
		for (auto& renderPass : m_renderPasses)
		{
			renderPass.second->Destroy();
		}
		m_renderPasses.clear();
	}

	VkRenderPass RenderPassCache::GetVkHandleOrCreate(const RenderPassKey& Key)
	{
		RenderPass* renderPass = GetOrCreate(Key);
		return renderPass ?
			renderPass->GetRenderPass() : VK_NULL_HANDLE;
	}

	RenderPass* RenderPassCache::GetOrCreate(const RenderPassKey& Key)
	{
		if (Key.colorFormat == VK_FORMAT_UNDEFINED)
		{
			SUZZA_LOG_ERROR("渲染通道缓存: 颜色格式非法!");
			return nullptr;
		}

		auto it = m_renderPasses.find(Key);
		if (it != m_renderPasses.end())
		{
			return it->second.get();
		}

		if (Key.samples != VK_SAMPLE_COUNT_1_BIT)
		{
			SUZZA_LOG_ERROR("渲染通道缓存: 暂不支持多重采样!");
			return nullptr;
		}

		RenderPassSpec spec = Key.bSampledColor ?
			suz_renderpass::CreateSceneViewportRenderPassSpec(m_deviceContext, Key.colorFormat, Key.depthFormat) :
			suz_renderpass::CreateDefaultRenderPassSpec(m_deviceContext, Key.colorFormat, Key.depthFormat);

		UniquePtr<RenderPass> renderPass = UniquePtr<RenderPass>(new RenderPass());
		if (!renderPass->Create(spec))
		{
			SUZZA_LOG_ERROR("渲染通道缓存: 创建失败!");
			return nullptr;
		}

		RenderPass* result = renderPass.get();
		m_renderPasses.emplace(Key, std::move(renderPass));
		return result;
	}
}