#pragma once

#include "RenderDevice.h"
#include "ObjectManagerBase.h"
#include "VulkanRenderTarget.h"
#include "UIVulkanImpl.h"

namespace suz
{
	class VulkanResourceManager;

	class VulkanRenderTargetObjPool : public PointerPoolBase<VulkanRenderTarget>
	{
	public:
		VulkanRenderTargetObjPool() = default;

		/* -------------- 渲染目标生命周期 -------------- */
		RenderTargetHandle CreateRenderTarget(
			const DeviceContext& Context,
			const RenderTargetDesc& Desc,
			VkRenderPass RenderPass,
			VkCommandPool CommandPool = VK_NULL_HANDLE				// [[maybe_unused]]
		);
		void DestroyRenderTarget(const RenderTargetHandle& Handle);
		bool CheckRenderTargetValid(const RenderTargetHandle& Handle) const;
		bool CheckHasRenderTarget() const;

		VulkanRenderTarget* GetRenderTarget(const RenderTargetHandle& Handle);
		RhiExtent2D GetRenderTargetExtent(const RenderTargetHandle& Handle);

#pragma region UPDATE_RENDER_TARGET
		bool RecreateRenderTarget(const RenderTargetHandle& Handle, const RenderTargetDesc& Desc);
		/* 重置渲染目标大小
		*  版本1. 根据句柄重置指定渲染目标
		*  版本2. 重置所有渲染目标大小
		*/
		bool ResizeRenderTarget(const RenderTargetHandle& Handle, const RhiExtent2D& Extent, IUIVulkanImpl* UIVulkanImpl, VkSampler Sampler);
		bool ResizeRenderTarget(const RhiExtent2D& Extent, IUIVulkanImpl* UIVulkanImpl, VkSampler Sampler);

#pragma endregion

	private:
		VulkanRenderTargetObjPool(const VulkanRenderTargetObjPool&) = delete;
		VulkanRenderTargetObjPool& operator=(const VulkanRenderTargetObjPool&) = delete;
	};



	/* 渲染目标抽象类实现, 负责保存渲染配置信息和管理离屏渲染对象(VulkanRenderTarget) */
	class VulkanRenderDevice : public IRenderDevice
	{
	public:
		bool Init(VulkanResourceManager& ResourceManager);

		const char* GetBackendName() const override { return "vulkan"; }

#pragma region SWAPCHAIN
		/* ----------------- 交换链属性 ----------------- */
		RhiExtent2D GetSwapChainExtent() const override;
		ERhiFormat GetSwapChainFormat() const override;
		ERhiFormat GetDepthImageFormat() const override;

#pragma endregion

#pragma region SCENE_VIEWPORT
		/* ----------------- 场景视口 ----------------- */
		/* 重置所有渲染目标的宽高参数 */
		void SetSceneViewportExtent(const RhiExtent2D& Extent) override;

		bool HasSceneViewportTarget() const override;

#pragma endregion

#pragma region RENDER_TARGET

		/* -------------- 渲染目标生命周期 -------------- */
		RenderTargetHandle CreateRenderTarget(const RenderTargetDesc& Desc) override;
		void DestroyRenderTarget(const RenderTargetHandle& Handle) override;
		bool ResizeRenderTarget(const RenderTargetHandle& Handle, const RhiExtent2D& Extent) override;

		/* ----------------- 句柄查询 ----------------- */
		bool RenderTargetValid(const RenderTargetHandle& Handle) override;
		float GetRenderTargetAspect(const RenderTargetHandle& Handle) override;
		RhiExtent2D GetRenderTargetExtent(const RenderTargetHandle& Handle) override;
		UITextureId GetRenderTargetTextureId(const RenderTargetHandle& Handle) override;
		RenderTargetInfo GetRenderTargetInfo(const RenderTargetHandle& Handle) override;

#pragma endregion

		/* ----------- 同步 / 后端初始化期信息 ----------- */
		void WaitGPU() override;
		RenderBackendInfo GetRenderBackendInfo() override { return m_backendInfo; }

	private:
		VulkanResourceManager* m_resourceManager = nullptr;

		UniquePtr<IUIVulkanImpl> m_uiVulkanImpl{};						// VulkanUI资源创建抽象实现
		RenderBackendInfo m_backendInfo{};
		VulkanRenderTargetObjPool m_renderTargetPool = {};

		//RhiExtent2D m_sceneViewportExtent = { 0,0 };					// 缓存场景视图大小
	};
}