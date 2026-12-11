#pragma once

#include "SuzzaTypes.h"

#include <vulkan/vulkan.h>

namespace suz
{
	VkVertexInputBindingDescription CreateBindingDescription();

	Vector<VkVertexInputAttributeDescription> CreateAttributeDescription();
}