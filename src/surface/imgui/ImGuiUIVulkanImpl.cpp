#include "ImGuiUIVulkanImpl.h"

#ifdef EDITOR
#include <imgui_impl_vulkan.h>

namespace suz
{
	VkDescriptorSet ImGuiUIVulkanImpl::AddTexture(VkSampler Sampler, VkImageView ImageView, VkImageLayout ImageLayout)
	{
		return ImGui_ImplVulkan_AddTexture(Sampler, ImageView, ImageLayout);
	}

	void ImGuiUIVulkanImpl::RemoveTexture(VkDescriptorSet DescriptorSet)
	{
		if (DescriptorSet != VK_NULL_HANDLE)
		{
			ImGui_ImplVulkan_RemoveTexture(DescriptorSet);
		}
	}

	void ImGuiUIVulkanImpl::RecordDrawCommandBuffer(const VkCommandBuffer& CommandBuffer)
	{
		ImGui::Render();
		ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), CommandBuffer);
	}
}
#endif