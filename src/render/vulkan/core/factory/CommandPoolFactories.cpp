#include "CommandPoolFactories.h"
#include "VulkanResourceManager.h"

namespace suz
{
	namespace suz_commandPool
	{
		CommandPoolSpec CreateDefaultCommandPoolSpec(const DeviceContext& deviceContext)
		{
			CommandPoolSpec spec(deviceContext);
			
			return spec;
		}
	}
}