#pragma once

#include "Pipeline.h"

namespace suz
{
	class VulkanResourceManager;

	/* 上层手写硬编码的工厂函数 */
	namespace suz_pipeline
	{
		PipelineLayoutSpec CreateDefaultPipelineLayoutSpec(VulkanResourceManager& Manager);
		PipelineSpec CreateDefaultGraphicsPipelineSpec(const DeviceContext& Context, const String& VertexFilePath, const String& FragmentFilePath, const VkPipelineLayout& Layout, const VkRenderPass& RenderPass);

		PipelineSpec CreateDefaultGridPipelineSpec(const DeviceContext& Context, const String& VertexFilePath, const String& FragmentFilePath, const VkPipelineLayout& Layout, const VkRenderPass& RenderPass);
	}
}