#pragma once

#include "SuzzaTypes.h"
#include "RhiTypes.h"
#include "RenderTypes.h"

namespace suz
{
	struct RhiMeshHandle: public HandleBase
	{
		static constexpr uint32 INVALID_INDEX = UINT32_MAX;

		RhiMeshHandle() : HandleBase(INVALID_INDEX, 0) {}
		RhiMeshHandle(uint32 Index, uint32 Generation) : HandleBase(Index, Generation) {}

		bool operator==(const RhiMeshHandle& Handle) const
		{
			return index == Handle.index &&
				generation == Handle.generation;
		}

		const bool IsValid() const
		{
			return index != INVALID_INDEX;
		}
	};

	struct MeshHandleHash
	{
		usize operator()(const RhiMeshHandle& Handle) const noexcept
		{
			std::hash<uint32> hasher;
			usize hash = 0;
			hash = hasher(Handle.index) + 0x9e3779b97f4a7c15ull + (hash << 6) + (hash >> 2);
			hash = hasher(Handle.generation) + 0x9e3779b97f4a7c15ull + (hash << 6) + (hash >> 2);
			return hash;
		}
	};



	struct RhiTextureHandle : public HandleBase
	{
		static constexpr uint32 INVALID_INDEX = UINT32_MAX;

		RhiTextureHandle() : HandleBase(INVALID_INDEX, 0) {}
		RhiTextureHandle(uint32 Index, uint32 Generation) : HandleBase(Index, Generation) {}

		const bool IsValid() const
		{
			return index != INVALID_INDEX;
		}
	};

	struct MeshDesc
	{
		const void* vertexData = nullptr;
		uint32 vertexStride = 0;						// 每个顶点的字节大小
		uint32 vertexCount = 0;							// 顶点数量

		const uint32* indexData = nullptr;
		uint32 indexCount = 0;							// 索引数量

		const bool IsValid() const
		{
			return vertexData &&
				vertexStride != 0 &&
				vertexCount != 0 &&
				indexData &&
				indexCount != 0;
		}
	};

	struct TextureDesc
	{
		const void* imagePixels = nullptr;				// 纹理图像像素数据
		uint32 width = 0;
		uint32 height = 0;
		ERhiFormat format = ERhiFormat::RHI_R8G8B8A8_SRGB;

		const bool IsValid() const
		{
			return imagePixels &&
				width != 0 &&
				height != 0 &&
				format != ERhiFormat::RHI_UNDEFINED;
		}
	};



	/* ------------------- RHI清除值 -------------------- */
	struct RhiColorValue
	{
		float r = 0.0f;
		float g = 0.0f;
		float b = 0.0f;
		float a = 0.0f;
	};

	struct ClearValue
	{
		RhiColorValue color;

		float depth = 0.0f;
		uint32 stencil = 0;
	};

	/* ----------------- RHI中立渲染信息 ----------------- */
	struct DrawStageDesc
	{
		void* pipelineLayout = nullptr;
		void* pipeline = nullptr;

		/* 可选参数: 网格这种"每条 pipeline 只有一个常量"的场合用它 */
		const void* pipelinePushConstant = nullptr;
		usize constantSize = 0;

		UnorderedMap<RhiMeshHandle, Vector<ModelConstant>, MeshHandleHash> drawList = {};
		uint32 drawListCount = 0;
	};
}