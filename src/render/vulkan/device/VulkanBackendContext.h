#pragma once

#include "RhiTypes.h"

#include <vulkan/vulkan.h>

namespace suz
{
	struct VulkanBackendContext
	{
		VkInstance instance = VK_NULL_HANDLE;
		VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
		VkDevice device = VK_NULL_HANDLE;
		VkQueue graphicsQueue = VK_NULL_HANDLE;
		uint32 graphicsQueueFamily = 0;
		VkCommandPool commandPool = VK_NULL_HANDLE;

		uint32 apiVersion = VK_API_VERSION_1_2;
		uint32 imageCount = 0;									// MAX_FRAMES_IN_FLIGHT
		uint32 frameCount = 0;									// MAX_FRAMES_IN_FLIGHT

		VkSwapchainKHR swapchain = VK_NULL_HANDLE;
		VkExtent2D swapChainExtent = { 0,0 };
		VkFormat swapChainFormat = VK_FORMAT_UNDEFINED;
		VkFormat depthFormat = VK_FORMAT_UNDEFINED;

		/* ImGui 后端初始化所需 */
		VkRenderPass mainRenderPass = VK_NULL_HANDLE;
		VkSampler sampler = VK_NULL_HANDLE;

		/* 渲染目标用的离屏 pass */
		VkRenderPass sceneViewportRenderPass = VK_NULL_HANDLE;

		/* 纹理插槽描述符集 */
		VkDescriptorSet bindlessDescriptorSet = VK_NULL_HANDLE;

		/* 管线句柄 */
		VkPipelineLayout defaultPipelineLayout = VK_NULL_HANDLE;
		VkPipeline defaultPipeline = VK_NULL_HANDLE;
		VkPipeline gridPipeline = VK_NULL_HANDLE;
		VkPipeline sceneViewportPipeline = VK_NULL_HANDLE;
		VkPipeline sceneViewportGridPipeline = VK_NULL_HANDLE;
	};
}