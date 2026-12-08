#pragma once

#include "SuzzaTypes.h"
#include <vulkan/vulkan.h>

struct GLFWwindow;

namespace suz
{
	/* UI资源的Vulkan专属实现 */
	class IUIVulkanImpl
	{
	public:
		~IUIVulkanImpl() = default;

		virtual VkDescriptorSet AddTexture(VkSampler Sampler, VkImageView ImageView, VkImageLayout ImageLayout) = 0;
		virtual void RemoveTexture(VkDescriptorSet DescriptorSet) = 0;

		virtual void Init(
			GLFWwindow* window,
			const uint32 ApiVersion,
			const VkInstance& Instance,
			const VkPhysicalDevice& PhysicalDevice, const VkDevice& Device,
			uint32 GraphicsFamily, const VkQueue& GraphicsQueue,
			const VkRenderPass& RenderPass,
			const VkCommandPool& CommandPool) = 0;
		virtual void BeginFrame() = 0;
		virtual void RecordDrawCommandBuffer(const VkCommandBuffer& CommandBuffer) = 0;
		virtual void Destroy() = 0;
	};
}