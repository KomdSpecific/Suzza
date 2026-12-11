#include "ImGuiUIVulkanImpl.h"
#include "macros/DrawingConfigMacro.h"

#ifdef EDITOR
#include <imgui_impl_glfw.h>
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

	void ImGuiUIVulkanImpl::Init(
		GLFWwindow* window,
		const uint32 ApiVersion,
		const VkInstance& Instance,
		const VkPhysicalDevice& PhysicalDevice, const VkDevice& Device,
		uint32 GraphicsFamily, const VkQueue& GraphicsQueue,
		const VkRenderPass& RenderPass,
		const VkCommandPool& CommandPool)
	{
		IMGUI_CHECKVERSION();								// 检查Imgui版本
		ImGui::CreateContext();								// 创建Imgui上下文

		ImGuiIO& io = ImGui::GetIO();
		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

		/* 绑定GLFW窗口 */
		ImGui_ImplGlfw_InitForVulkan(window, true);

		/* Vulkan初始化结构体 */
		ImGui_ImplVulkan_InitInfo vk_init_info{};
		vk_init_info.ApiVersion = ApiVersion;
		vk_init_info.Instance = Instance;
		vk_init_info.PhysicalDevice = PhysicalDevice;
		vk_init_info.Device = Device;
		vk_init_info.QueueFamily = GraphicsFamily;
		vk_init_info.Queue = GraphicsQueue;
		vk_init_info.PipelineCache = VK_NULL_HANDLE;
		vk_init_info.DescriptorPoolSize = 1000;
		vk_init_info.PipelineInfoMain.RenderPass = RenderPass;
		vk_init_info.PipelineInfoMain.Subpass = 0;
		vk_init_info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
		vk_init_info.MinImageCount = 2;
		vk_init_info.ImageCount = MAX_FRAMES_IN_FLIGHT;

		ImGui_ImplVulkan_Init(&vk_init_info);
	}

	void ImGuiUIVulkanImpl::BeginFrame()
	{
		ImGui_ImplVulkan_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();
	}

	void ImGuiUIVulkanImpl::RecordDrawCommandBuffer(const VkCommandBuffer& CommandBuffer)
	{
		ImGui::Render();
		ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), CommandBuffer);
	}

	void ImGuiUIVulkanImpl::Destroy()
	{
		ImGui_ImplVulkan_Shutdown();
		ImGui_ImplGlfw_Shutdown();
		ImGui::DestroyContext();
	}
}
#endif