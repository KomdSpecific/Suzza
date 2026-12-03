#pragma once

#include "SuzzaTypes.h"

#include <vulkan/vulkan.h>

struct GLFWwindow;

namespace suz
{
	class VulkanFunctionLibrary
	{
	public:
		/* 找到正确的内存类型 */
		static uint32 FindMemoryType(const VkPhysicalDevice& PhysicalDevice, uint32 TypeFilter, const VkMemoryPropertyFlags& Property);

		/* 找到硬件支持的深度格式 */
		static VkFormat FindDepthFormat(const VkPhysicalDevice& PhysicalDevice);

		/* 从格式列表中找到支持的格式
		*  参数1: 查找的目标格式列表
		*  参数2: 图像像素在显存内的排列方式
		*  参数3: 图像像素格式希望支持的用途
		*/
		static bool FindSupportFormat(
			const VkPhysicalDevice& PhysicalDevice,
			const Vector<VkFormat>& InFormats,
			const VkImageTiling& Tiling,
			const VkFormatFeatureFlags& Features,
			VkFormat& OutFormat
		);

		/* 判断选择的深度格式是否包含模板分量 */
		static bool HasStencilComponent(const VkFormat& DepthFormat);

		/* 选择最合适的表面格式 (绘制纹理) */
		static VkSurfaceFormatKHR ChooseSuitableSurfaceFormatKHR(const Vector<VkSurfaceFormatKHR>& AvailableFormats);
		/* 选择最合适的呈现格式 (图像显示到屏幕的条件) */
		static VkPresentModeKHR ChooseSuitablePresentModeKHR(const Vector<VkPresentModeKHR>& AvailableModes);

		static VkExtent2D GetSwapChainExtent(const VkSurfaceCapabilitiesKHR& Capabilities, GLFWwindow* Window);

		static Vector<const char*> GetRequiredExtensions();

#pragma region IMAGE
		/* 创建图像 */
		static void CreateImage(
			const VkPhysicalDevice& PhysicalDevice,
			const VkDevice& Device,
			uint32 Width, uint32 Height,
			const VkFormat& Format,
			const VkImageTiling& Tiling,
			const VkImageUsageFlags& Usage, const VkMemoryPropertyFlags& Property,
			VkImage& Image, VkDeviceMemory& ImageMemory
		);

		/* 创建图像视图 */
		static VkImageView CreateImageView(const VkDevice& Device, const VkImage& Image, const VkFormat& Format, const VkImageAspectFlags& AspectFlags);

#pragma endregion

#pragma region DEBUG_MESSENGER
		static bool CheckValidationSupport(const Vector<const char*>& ValidationLayers);

		static VkResult CreateDebugUtilsMessengerEXT(
			VkInstance Instance,
			const VkDebugUtilsMessengerCreateInfoEXT* MessengerCreateInfo,
			const VkAllocationCallbacks* Allocator,
			VkDebugUtilsMessengerEXT* DebugMessenger
		);

		static void DestroyDebugUtilsMessengerEXT(
			VkInstance Instance,
			VkDebugUtilsMessengerEXT DebugMessenger,
			const VkAllocationCallbacks* Allocator
		);

#pragma endregion
	};
}