#pragma once

#include "CommandPool.h"

namespace suz
{
	namespace suz_commandPool
	{
		CommandPoolSpec CreateDefaultCommandPoolSpec(const DeviceContext& deviceContext);
	}
}