#pragma once

#include "RenderDevice.h"
#include "RenderDeviceFactory.h"
#include "D3D12Device.h"
#include "D3D12DescriptorHeap.h"
#include "D3D12SwapChain.h"
#include "D3D12CommandContext.h"
#include "D3D12Pipeline.h"

namespace suz
{
	class D3D12RenderDevice : public IRenderDevice
	{
	public:
		~D3D12RenderDevice() override;

		bool Init(const RenderDeviceDesc& Desc);

		virtual const char* GetBackendName() const override { return "d3d12"; }

#pragma region SWAPCHAIN
		/* ----------------- 交换链属性 ----------------- */
		virtual RhiExtent2D GetSwapChainExtent() const override;
		virtual ERhiFormat GetSwapChainFormat() const override;
		virtual ERhiFormat GetDepthImageFormat() const override;

		/* 通知后端窗口更改 */
		virtual void OnWindowResized(uint32 Width, uint32 Height) override;
		/* 覆盖抽象设备缓存的交换链大小 */
		virtual void ReSetSwapChainExtent(const RhiExtent2D& Extent) override;

#pragma endregion

#pragma region RECORD_COMMANDBUFFER
		virtual void BeginRecordCommandBuffer(void* CommandBuffer) override;
		virtual void RecordPassCommandBuffer(
			void* CommandBuffer,
			const RenderTargetInfo& RenderInfo,
			const ViewportConfig& Viewport,
			const Vector<uint64>& DescriptorSets,
			const Vector<DrawStageDesc>& Stages,
			const ClearValue& ClearValue,
			bool bDrawUI
		) override;
		virtual void EndRecordCommandBuffer(void* CommandBuffer) override;

#pragma endregion

#pragma region SCENE_VIEWPORT
		/* ----------------- 场景视口 ----------------- */
		virtual void SetSceneViewportExtent(const RhiExtent2D& Extent) override;

		virtual bool HasSceneViewportTarget() const override;

#pragma endregion

#pragma region RENDER_TARGET

		/* -------------- 渲染目标生命周期 -------------- */
		virtual RenderTargetHandle CreateRenderTarget(const RenderTargetDesc& Desc) override;
		virtual void DestroyRenderTarget(const RenderTargetHandle& Handle) override;
		virtual bool ResizeRenderTarget(const RenderTargetHandle& Handle, const RhiExtent2D& Extent) override;

		/* ----------------- 句柄查询 ----------------- */
		virtual bool RenderTargetValid(const RenderTargetHandle& Handle) override;
		virtual float GetRenderTargetAspect(const RenderTargetHandle& Handle) override;
		virtual RhiExtent2D GetRenderTargetExtent(const RenderTargetHandle& Handle) override;
		virtual UITextureId GetRenderTargetTextureId(const RenderTargetHandle& Handle) override;
		virtual RenderTargetInfo GetRenderTargetInfo(const RenderTargetHandle& Handle) override;

#pragma endregion

		/* ---- 网格 ---- */
		virtual RhiMeshHandle CreateMesh(const MeshDesc& Desc) override;
		virtual void DestroyMesh(const RhiMeshHandle& Handle) override;

		/* ---- 纹理 ---- */
		virtual RhiTextureHandle CreateTexture(const TextureDesc& Desc) override;
		virtual void DestroyTexture(const RhiTextureHandle& Handle) override;
		virtual void UpdateTextureSlots(const RhiTextureHandle& Handle, uint32 SlotIndex) override;


#pragma region SINGLE_TIME_COMMAND
		/* ---- 每帧周期 ---- */
		virtual bool BeginFrame() override;
		virtual bool SubmitFrame() override;
		virtual bool PresentFrame() override;

		virtual uint32 GetFrameIndex() override;
		virtual uint32 GetImageIndex() override;

#pragma endregion

		virtual uint64 GetCurrentCameraDescriptorSet() override;
		virtual uint64 GetCurrentLightDescriptorSet() override;
		virtual uint64 GetBindlessDescriptorSets() override;

		virtual void* GetCameraUniformBuffersMapped() override;
		virtual void* GetLightUniformBuffersMapped() override;

		virtual void* GetCurrentFrameBuffer() override;
		virtual void* GetCurrentCommandBuffer() override;


		/* ----------- 同步 / 后端初始化期信息 ----------- */
		virtual void WaitGPU() override;

		virtual RenderBackendInfo GetRenderBackendInfo() override;

		virtual void SetUIVulkanImpl(IUIVulkanImpl* UIVulkanImpl) override {};

	private:
		void ReCreateSwapChain();

		bool CreateUniformBuffers();
		bool CreateUniformBuffer(uint64 Size, ComRef<ID3D12Resource>& OutResource, void** OutMapped);
		RenderBackendInfo CreateRenderBackendInfo();

		GLFWwindow* m_window = nullptr;
		D3D12DeviceContext m_deviceContext{};
		RenderBackendInfo m_renderBackendInfo{};

		UniquePtr<D3D12Device> m_device = nullptr;
		UniquePtr<D3D12DescriptorHeap> m_descriptorHeap = nullptr;
		UniquePtr<D3D12SwapChain> m_swapChain = nullptr;
		UniquePtr<D3D12CommandContext> m_commandContext = nullptr;
		UniquePtr<D3D12Pipeline> m_pipeline = nullptr;

		ComRef<ID3D12Resource> m_cameraUniformBuffer = nullptr;
		ComRef<ID3D12Resource> m_lightUniformBuffer = nullptr;
		void* m_cameraUniformMapped = nullptr;
		void* m_lightUniformMapped = nullptr;

		uint32 m_frameIndex = 0;
		uint32 m_imageIndex = 0;

		bool m_bWindowSizeChanged = false;
	};
}