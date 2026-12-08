#include "UIVulkanImpl.h"

namespace suz
{
	/* ------------- UIVulkan在生产构建的空实现 ------------- */
	class UIVulkanImplStub final : public IUIVulkanImpl
	{
	public:
		VkDescriptorSet AddTexture(VkSampler Sampler, VkImageView ImageView, VkImageLayout ImageLayout) override { return VK_NULL_HANDLE; }
		void RemoveTexture(VkDescriptorSet DescriptorSet) override {}

		void RecordDrawCommandBuffer(const VkCommandBuffer&) override {}
	};

	IUIVulkanImpl* CreateUIVulkanImpl()
	{
		static UIVulkanImplStub stub;
		return &stub;
	}
}