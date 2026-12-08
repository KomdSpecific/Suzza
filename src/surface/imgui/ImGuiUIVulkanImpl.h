#pragma once

#ifdef EDITOR
#include "UIVulkanImpl.h"

namespace suz
{
	/* Vulkan UI资源的ImGui实现 */
	class ImGuiUIVulkanImpl : public IUIVulkanImpl
	{
	public:
		VkDescriptorSet AddTexture(VkSampler Sampler, VkImageView ImageView, VkImageLayout ImageLayout) override;  
		void RemoveTexture(VkDescriptorSet DescriptorSet) override;

		void Init(
			GLFWwindow* window,
			const uint32 ApiVersion,
			const VkInstance& Instance,
			const VkPhysicalDevice& PhysicalDevice, const VkDevice& Device,
			uint32 GraphicsFamily, const VkQueue& GraphicsQueue,
			const VkRenderPass& RenderPass,
			const VkCommandPool& CommandPool) override;
		void BeginFrame() override;
		void RecordDrawCommandBuffer(const VkCommandBuffer& CommandBuffer) override;
		void Destroy() override;
	};
}
#endif
