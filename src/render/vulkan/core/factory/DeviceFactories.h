#pragma once

#include "Device.h"

namespace suz
{
	class VulkanResourceManager;

	namespace suz_device
	{
		DeviceSpec CreateDefaultDeviceSpec(VulkanResourceManager& Manager);
	}
}