#pragma once

#include <vulkan/vulkan.h>

namespace suz
{
	/* UI资源的Vulkan专属实现 */
	class IUIVulkanImpl
	{
	public:
		~IUIVulkanImpl() = default;

		virtual VkDescriptorSet AddTexture(VkSampler Sampler, VkImageView ImageView, VkImageLayout ImageLayout) = 0;
		virtual void RemoveTexture(VkDescriptorSet DescriptorSet) = 0;

		virtual void RecordDrawCommandBuffer(const VkCommandBuffer& CommandBuffer) = 0;
	};
}