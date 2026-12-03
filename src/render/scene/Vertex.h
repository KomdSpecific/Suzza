#pragma once

#include "SuzzaTypes.h"
#include "structtype/ModelStructor.h"

#include <vulkan/vulkan.h>

namespace suz
{
	struct Vertex : public ModelVertexData
	{
		static VkVertexInputBindingDescription GetBindingDescription();

		static Vector<VkVertexInputAttributeDescription> GetAttributeDescription();
	};
}