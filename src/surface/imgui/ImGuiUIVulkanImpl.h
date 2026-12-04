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

		void RecordDrawCommandBuffer(const VkCommandBuffer& CommandBuffer) override;
	};
}
#endif
