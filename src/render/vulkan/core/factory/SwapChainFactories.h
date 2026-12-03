#pragma once

#include "SwapChain.h"

struct GLFWwindow;

namespace suz
{
	class VulkanResourceManager;

	namespace suz_swapchain
	{
		SwapChainSpec CreateDefaultSwapChain(VulkanResourceManager& Manager, GLFWwindow* Window);
	}
}