#pragma once

#include "vulkaninitialize/VulkanInstance.h"

namespace suz
{
	class VulkanResourceManager;

	namespace suz_instance
	{
		VulkanInstanceSpec CreateDefaultVulkanInstance(VulkanResourceManager& ResourceManager);
	}
}