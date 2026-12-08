#include "UIVulkanImpl.h"

namespace suz
{
	/* ------------- UIVulkan在生产构建的空实现 ------------- */
	class UIVulkanImplStub final : public IUIVulkanImpl
	{
	public:
		VkDescriptorSet AddTexture(VkSampler Sampler, VkImageView ImageView, VkImageLayout ImageLayout) override { return VK_NULL_HANDLE; }
		void RemoveTexture(VkDescriptorSet DescriptorSet) override {}

		void Init(GLFWwindow* window,
			const uint32 ApiVersion,
			const VkInstance& Instance,
			const VkPhysicalDevice& PhysicalDevice, const VkDevice& Device,
			uint32 GraphicsFamily, const VkQueue& GraphicsQueue,
			const VkRenderPass& RenderPass,
			const VkCommandPool& CommandPool) override {}
		void BeginFrame() override {}
		void RecordDrawCommandBuffer(const VkCommandBuffer&) override {}
		void Destroy() override {}
	};

	IUIVulkanImpl* CreateUIVulkanImpl()
	{
		static UIVulkanImplStub stub;
		return &stub;
	}
}