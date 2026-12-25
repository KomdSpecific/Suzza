#pragma once

#include "SuzzaTypes.h"
#include "HandleBase.h"

namespace suz
{
	struct RhiOffset2D
	{
		int32 x = 0;
		int32 y = 0;
	};

	struct RhiExtent2D
	{
		uint32 Width = 0;
		uint32 Height = 0;

		bool operator==(const RhiExtent2D& Extent) const
		{
			return Width == Extent.Width && Height == Extent.Height;
		}
	};

	/* ================= 视口（每帧流动） ================= */
	struct RhiRect
	{
		RhiOffset2D offset;
		RhiExtent2D extent;
	};

	struct ViewportConfig
	{
		RhiRect viewport;
		RhiRect scissor;

		float viewportMinDepth = 0.0f;
		float viewportMaxDepth = 1.0f;
	};

	using UITextureId = uint64;
#define INVALID_TEXTURE_ID 0

	enum class ERhiFormat : uint8
	{
		RHI_UNDEFINED,
		RHI_R8G8B8A8_UNORM,
		RHI_R8G8B8A8_SNORM,
		RHI_R8G8B8A8_USCALED,			// D3D12 不支持USCALED
		RHI_R8G8B8A8_SSCALED,			// D3D12 不支持SSCALED
		RHI_R8G8B8A8_UINT,
		RHI_R8G8B8A8_SINT,
		RHI_R8G8B8A8_SRGB,				// D3D12 不支持无UNORM

		RHI_B8G8R8A8_UNORM,
		RHI_B8G8R8A8_SNORM,				// D3D12 不支持SNORM
		RHI_B8G8R8A8_USCALED,			// D3D12 不支持USCALED
		RHI_B8G8R8A8_SSCALED,			// D3D12 不支持SSCALED
		RHI_B8G8R8A8_UINT,				// D3D12 不支持UINT
		RHI_B8G8R8A8_SINT,				// D3D12 不支持SINT
		RHI_B8G8R8A8_SRGB,				// D3D12 不支持无UNORM

		RHI_R16G16B16A16_UNORM,
		RHI_R16G16B16A16_SNORM,
		RHI_R16G16B16A16_USCALED,		// D3D12 不支持USCALED
		RHI_R16G16B16A16_SSCALED,		// D3D12 不支持SSCALED
		RHI_R16G16B16A16_UINT,
		RHI_R16G16B16A16_SINT,
		RHI_R16G16B16A16_SFLOAT,

		RHI_D32_SFLOAT,
		RHI_S8_UINT,
		RHI_D16_UNORM,
		RHI_D16_UNORM_S8_UINT,			// D3D12 不支持D16_S8
		RHI_D24_UNORM_S8_UINT,
		RHI_D32_SFLOAT_S8_UINT,
		COUNT
	};

	/* ================== 渲染目标描述 ================== */
	struct RenderTargetDesc
	{
		RhiOffset2D offset;
		RhiExtent2D extent;

		ERhiFormat colorFormat = ERhiFormat::RHI_UNDEFINED;
		ERhiFormat depthFormat = ERhiFormat::RHI_UNDEFINED;

		uint32 sampleCount = 0;
		bool bRegisterUI = false;
	};

	struct RenderTargetInfo
	{
		void* renderPass = nullptr;
		void* framebuffer = nullptr;
		RhiOffset2D offset = { 0,0 };
		RhiExtent2D extent = { 0,0 };

		const bool IsValid() const
		{
			return renderPass && framebuffer;
		}
	};


	struct RenderTargetHandle : public HandleBase
	{
		static constexpr uint32 invalidIndex = UINT32_MAX;

		RenderTargetHandle() : HandleBase(invalidIndex, 0) {}					// 默认构造函数构造无效句柄
		RenderTargetHandle(uint32 Index, uint32 Generation) : HandleBase(Index, Generation) {}

		const bool IsValid() const { return index != invalidIndex; }
	};
}