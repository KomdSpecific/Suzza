#pragma once

#include "RhiTypes.h"
#include "RhiResource.h"
#include "RenderBackendInfo.h"
#include "SingleDelegateDeclareMacro.h"

DECLARE_SINGLE_DELEGATE_ONE_PARAM(RecordCommandBufferDelegate, void*)

namespace suz
{
	class IUIVulkanImpl;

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

		/* 通知后端窗口更改 */
		virtual void OnWindowResized(uint32 Width, uint32 Height) = 0;
		/* 覆盖抽象设备缓存的交换链大小 */
		virtual void ReSetSwapChainExtent(const RhiExtent2D& Extent) = 0;

#pragma endregion

#pragma region RECORD_COMMANDBUFFER
		virtual void BeginRecordCommandBuffer(void* CommandBuffer) = 0;
		virtual void RecordPassCommandBuffer(
			void* CommandBuffer,
			const RenderTargetInfo& RenderInfo,
			const ViewportConfig& Viewport,
			const Vector<uint64>& DescriptorSets,
			const Vector<DrawStageDesc>& Stages,
			const ClearValue& ClearValue,
			bool bDrawUI
		) = 0;
		virtual void EndRecordCommandBuffer(void* CommandBuffer) = 0;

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

		/* ---- 网格 ---- */
		virtual RhiMeshHandle CreateMesh(const MeshDesc& Desc) = 0;
		virtual void DestroyMesh(const RhiMeshHandle& Handle) = 0;

		/* ---- 纹理 ---- */
		virtual RhiTextureHandle CreateTexture(const TextureDesc& Desc) = 0;
		virtual void DestroyTexture(const RhiTextureHandle& Handle) = 0;
		virtual void UpdateTextureSlots(const RhiTextureHandle& Handle, uint32 SlotIndex) = 0;


#pragma region SINGLE_TIME_COMMAND
		/* ---- 每帧周期 ---- */
		virtual bool BeginFrame() = 0;
		virtual bool SubmitFrame() = 0;
		virtual bool PresentFrame() = 0;

		virtual uint32 GetFrameIndex() = 0;
		virtual uint32 GetImageIndex() = 0;

#pragma endregion

		virtual uint64 GetCurrentCameraDescriptorSet() = 0;
		virtual uint64 GetCurrentLightDescriptorSet() = 0;
		virtual uint64 GetBindlessDescriptorSets() = 0;

		virtual void UpdateCameraUniformBuffer(CameraViewportInfo& CameraInfo) = 0;
		virtual void UpdateLightUniformBuffer(IlluminateArrayInfo& Illuminate) = 0;

		virtual void* GetCurrentFrameBuffer() = 0;
		virtual void* GetCurrentCommandBuffer() = 0;


		/* ----------- 同步 / 后端初始化期信息 ----------- */
		virtual void WaitGPU() = 0;

		virtual RenderBackendInfo GetRenderBackendInfo() = 0;

		virtual void SetUIVulkanImpl(IUIVulkanImpl* UIVulkanImpl) = 0;

	protected:
		/* 命令缓冲区记录单播委托 */
		RecordCommandBufferDelegate m_commandBufferDelegate;

	public:
		inline RecordCommandBufferDelegate& GetRecordCommandBufferDelegate() { return m_commandBufferDelegate; }
	};
}