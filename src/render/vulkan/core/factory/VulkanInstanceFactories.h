#pragma once

#include "VulkanInstance.h"

namespace suz
{
	class VulkanResourceManager;

	namespace suz_instance
	{
		VulkanInstanceSpec CreateDefaultVulkanInstance(VulkanResourceManager& ResourceManager, GLFWwindow* Window);
	}
}