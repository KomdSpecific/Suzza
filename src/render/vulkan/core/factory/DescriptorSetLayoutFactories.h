#pragma once

#include "DescriptorSetLayout.h"

namespace suz
{
	/* 上层手写硬编码的工厂函数 */
	namespace suz_descLayout
	{
		DescriptorSetLayoutSpec CreateDefaultVertexDescriptorSetLayoutSpec(const VkDevice& Device);
		DescriptorSetLayoutSpec CreateDefaultFragmentDescriptorSetLayoutSpec(const VkDevice& Device);

		DescriptorSetLayoutSpec CreateBindlessDescriptorSetLayoutSpec(const VkDevice& Device);
	}
}