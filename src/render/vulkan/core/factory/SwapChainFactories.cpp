#include "SwapChainFactories.h"
#include "VulkanResourceManager.h"
#include "functionLibrary/DeviceFunctionLibrary.h"
#include "functionLibrary/VulkanFunctionLibrary.h"

namespace suz
{
	namespace suz_swapchain
	{
		SwapChainSpec CreateDefaultSwapChain(VulkanResourceManager& Manager, GLFWwindow* Window)
		{
			DeviceContext deviceContext = Manager.GetDeviceContext();
			const VkSurfaceKHR& surface = Manager.GetVulkanInstance()->GetSurface();

			SwapChainSpec spec(deviceContext, surface);
			spec.familyIndices = DeviceFunctionLibrary::FindQueueFamilies(deviceContext.physicalDevice, surface);
			spec.swapChainDetails = DeviceFunctionLibrary::QuerySwapChainSupport(deviceContext.physicalDevice, surface);
			spec.surfaceFormat = VulkanFunctionLibrary::ChooseSuitableSurfaceFormatKHR(spec.swapChainDetails.formats);
			spec.presentMode = VulkanFunctionLibrary::ChooseSuitablePresentModeKHR(spec.swapChainDetails.presentModes);
			spec.swapChainExtent = VulkanFunctionLibrary::GetSwapChainExtent(spec.swapChainDetails.capabilities, Window);

			return spec;
		}
	}
}