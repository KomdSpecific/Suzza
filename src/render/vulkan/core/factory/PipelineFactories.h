#pragma once

#include "Pipeline.h"

namespace suz
{
	class VulkanResourceManager;

	/* 上层手写硬编码的工厂函数 */
	namespace suz_pipeline
	{
		PipelineLayoutSpec CreateDefaultPipelineLayoutSpec(VulkanResourceManager& Manager);
		PipelineSpec CreateDefaultGraphicsPipelineSpec(VulkanResourceManager& Manager, const String& VertexFilePath, const String& FragmentFilePath, const String& RenderPassName);

		PipelineSpec CreateDefaultGridPipelineSpec(VulkanResourceManager& Manager, const String& VertexFilePath, const String& FragmentFilePath, const String& RenderPassName);
	}
}