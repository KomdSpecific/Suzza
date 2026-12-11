#pragma once

#include "SuzzaTypes.h"
#include "Pipeline.h"

#include <vulkan/vulkan.h>

namespace suz
{
	struct PipelineKey
	{
		VkRenderPass renderPass = VK_NULL_HANDLE;
		VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;

		String vertexShaderPath{};
		String fragmentShaderPath{};

		/* false: (管线无顶点输入/不写深度/纯色混合) */
		bool bGrid = true;

		bool operator==(const PipelineKey& OtherKey) const
		{
			return renderPass == OtherKey.renderPass &&
				pipelineLayout == OtherKey.pipelineLayout &&
				vertexShaderPath == OtherKey.vertexShaderPath &&
				fragmentShaderPath == OtherKey.fragmentShaderPath &&
				bGrid == OtherKey.bGrid;
		}

		bool IsValid() const
		{
			return renderPass != VK_NULL_HANDLE &&
				pipelineLayout != VK_NULL_HANDLE &&
				!vertexShaderPath.empty() &&
				!fragmentShaderPath.empty();
		}
	};

	struct PipelineKeyHash
	{
		usize operator()(const PipelineKey& Key) const noexcept
		{
			std::hash<usize> hasher;
			usize hash = std::hash<String>{}(Key.vertexShaderPath);
			hash ^= std::hash<String>{}(Key.fragmentShaderPath) + 0x9e3779b97f4a7c15ull + (hash << 6) + (hash >> 2);
			hash ^= hasher(reinterpret_cast<usize>(Key.renderPass)) + 0x9e3779b97f4a7c15ull + (hash << 6) + (hash >> 2);
			hash ^= hasher(reinterpret_cast<usize>(Key.pipelineLayout)) + 0x9e3779b97f4a7c15ull + (hash << 6) + (hash >> 2);
			hash ^= hasher(static_cast<usize>(Key.bGrid) + 0x9e3779b97f4a7c15ull) + (hash << 6) + (hash >> 2);
			return hash;
		}
	};

	class PipelineCache
	{
	public:
		PipelineCache() = default;

		void Init(const DeviceContext& Context);
		void Destroy();

		/* 命中返回已有Pipeline, 未命中则按Key进行登记 */
		Pipeline* GetOrCreate(const PipelineKey& Key);

	private:
		DeviceContext m_deviceContext = {};

		UnorderedMap<PipelineKey, UniquePtr<Pipeline>, PipelineKeyHash> m_pipelines = {};
	};
}