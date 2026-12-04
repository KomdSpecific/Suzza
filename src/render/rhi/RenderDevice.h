#pragma once

#include "RhiTypes.h"
#include "RenderBackendInfo.h"
#include "UIVulkanImpl.h"

namespace suz
{
	/* 渲染目标抽象类 */
	class IRenderDevice
	{
	public:
		virtual ~IRenderDevice() = default;

		virtual const char* GetBackendName() const = 0;

#pragma region SWAPCHAIN
		/* ----------------- 交换链属性 ----------------- */
		virtual RhiExtent2D GetSwapChainExtent() const = 0;
		virtual ERhiFormat GetSwapChainFormat() const = 0;
		virtual ERhiFormat GetDepthImageFormat() const = 0;

		virtual void ReSetSwapChainExtent(const RhiExtent2D& Extent) = 0;

#pragma endregion

#pragma region SCENE_VIEWPORT
		/* ----------------- 场景视口 ----------------- */
		virtual void SetSceneViewportExtent(const RhiExtent2D& Extent) = 0;

		virtual bool HasSceneViewportTarget() const = 0;

#pragma endregion

#pragma region RENDER_TARGET

		/* -------------- 渲染目标生命周期 -------------- */
		virtual RenderTargetHandle CreateRenderTarget(const RenderTargetDesc& Desc) = 0;
		virtual void DestroyRenderTarget(const RenderTargetHandle& Handle) = 0;
		virtual bool ResizeRenderTarget(const RenderTargetHandle& Handle, const RhiExtent2D& Extent) = 0;

		/* ----------------- 句柄查询 ----------------- */
		virtual bool RenderTargetValid(const RenderTargetHandle& Handle) = 0;
		virtual float GetRenderTargetAspect(const RenderTargetHandle& Handle) = 0;
		virtual RhiExtent2D GetRenderTargetExtent(const RenderTargetHandle& Handle) = 0;
		virtual UITextureId GetRenderTargetTextureId(const RenderTargetHandle& Handle) = 0;
		virtual RenderTargetInfo GetRenderTargetInfo(const RenderTargetHandle& Handle) = 0;

#pragma endregion

		/* ----------- 同步 / 后端初始化期信息 ----------- */
		virtual void WaitGPU() = 0;
		virtual RenderBackendInfo GetRenderBackendInfo() = 0;

		virtual void SetUIVulkanImpl(IUIVulkanImpl* UIVulkanImpl) = 0;
	};
}