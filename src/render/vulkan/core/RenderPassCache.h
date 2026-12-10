#pragma once

#include "SuzzaTypes.h"
#include "RenderPass.h"

#include <vulkan/vulkan.h>

namespace suz
{
	/* 决定一个RenderPass的身份信息, 也是缓存的Key */
	struct RenderPassKey
	{
		VkFormat colorFormat = VK_FORMAT_UNDEFINED;
		VkFormat depthFormat = VK_FORMAT_UNDEFINED;
		VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;

		/* false: 画到交换链中 -> finalLayout = PRESENT_SRC_KHR
		*  true: 画到离屏RT中 -> finalLayout = SHADER_READ_ONLY_OPTIMAL 
		*/
		bool bSampledColor = false;

		bool operator==(const RenderPassKey& OtherKey) const
		{
			return colorFormat == OtherKey.colorFormat &&
				depthFormat == OtherKey.depthFormat &&
				samples == OtherKey.samples &&
				bSampledColor == OtherKey.bSampledColor;
		}
	};

	struct RenderPassKeyHash
	{
		usize operator()(const RenderPassKey& Key) const noexcept
		{
			usize hash = static_cast<usize>(Key.colorFormat);
			hash = hash * 131u + static_cast<usize>(Key.depthFormat);
			hash = hash * 131u + static_cast<usize>(Key.samples);
			hash = hash * 131u + (Key.bSampledColor ? 1u : 0u);
			return hash;
		}
	};

	class RenderPassCache
	{
	public:
		RenderPassCache() = default;

		void Init(const DeviceContext& Context) { m_deviceContext = Context; }
		void Destroy();

		/* 命中返回已有Pass, 未命中则按Key进行登记 */
		VkRenderPass GetVkHandleOrCreate(const RenderPassKey& Key);

		RenderPass* GetOrCreate(const RenderPassKey& Key);

	private:
		DeviceContext m_deviceContext = {};
		UnorderedMap<RenderPassKey, UniquePtr<RenderPass>, RenderPassKeyHash> m_renderPasses = {};
	};
}