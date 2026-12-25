#pragma once

#include "RenderDevice.h"
#include "ObjectManagerBase.h"
#include "RenderDeviceFactory.h"
#include "D3D12Device.h"
#include "D3D12DescriptorHeap.h"
#include "D3D12SwapChain.h"
#include "D3D12CommandContext.h"
#include "D3D12Pipeline.h"

namespace suz
{
	struct D3D12Mesh
	{
		ComRef<ID3D12Resource> vertexBuffer = nullptr;
		D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};

		ComRef<ID3D12Resource> indexBuffer = nullptr;
		D3D12_INDEX_BUFFER_VIEW indexBufferView = {};
		uint32 indexCount = 0;

		void Destroy();
	};

	class D3D12MeshObjPool : public PointerPoolBase<D3D12Mesh>
	{
	public:
		D3D12MeshObjPool() = default;

		RhiMeshHandle CreateMesh(D3D12Mesh* Mesh);
		void DestroyMesh(const RhiMeshHandle& Handle);
		bool CheckMeshValid(const RhiMeshHandle& Handle) const;
		bool CheckHasMesh() const;

		D3D12Mesh* GetTargetMesh(const RhiMeshHandle& Handle);

	private:
		D3D12MeshObjPool(const D3D12MeshObjPool&) = delete;
		D3D12MeshObjPool& operator=(const D3D12MeshObjPool&) = delete;
	};



	struct D3D12Texture
	{
		ComRef<ID3D12Resource> imageResource = nullptr;
		uint32 slotIndex = INVALID_SAMPLED_TEXTURE_SLOT;
		D3D12_CPU_DESCRIPTOR_HANDLE srvCPUHandle = {};
		D3D12_GPU_DESCRIPTOR_HANDLE srvGPUHandle = {};

		void Destroy();
	};

	class D3D12TextureObjPool : public PointerPoolBase<D3D12Texture>
	{
	public:
		D3D12TextureObjPool() = default;

		RhiTextureHandle CreateTexture(D3D12Texture* TextureObj);
		void DestoryTexture(const RhiTextureHandle& Handle);
		bool CheckTextureValid(const RhiTextureHandle& Handle) const;
		bool CheckHasTexture() const;

		D3D12Texture* GetTargetTexture(const RhiTextureHandle& Handle);

	private:
		D3D12TextureObjPool(const D3D12TextureObjPool&) = delete;
		D3D12TextureObjPool& operator=(const D3D12TextureObjPool&) = delete;
	};



	class D3D12RenderDevice : public IRenderDevice
	{
	public:
		~D3D12RenderDevice() override;

		bool Init(const RenderDeviceDesc& Desc);

		const char* GetBackendName() const override { return "d3d12"; }

#pragma region SWAPCHAIN
		/* ----------------- 交换链属性 ----------------- */
		RhiExtent2D GetSwapChainExtent() const override;
		ERhiFormat GetSwapChainFormat() const override;
		ERhiFormat GetDepthImageFormat() const override;

		/* 通知后端窗口更改 */
		void OnWindowResized(uint32 Width, uint32 Height) override;
		/* 覆盖抽象设备缓存的交换链大小 */
		void ReSetSwapChainExtent(const RhiExtent2D& Extent) override;

#pragma endregion

#pragma region RECORD_COMMANDBUFFER
		void BeginRecordCommandBuffer(void* CommandBuffer) override;
		void RecordPassCommandBuffer(
			void* CommandBuffer,
			const RenderTargetInfo& RenderInfo,
			const ViewportConfig& Viewport,
			const Vector<uint64>& DescriptorSets,
			const Vector<DrawStageDesc>& Stages,
			const ClearValue& ClearValue,
			bool bDrawUI
		) override;
		void EndRecordCommandBuffer(void* CommandBuffer) override;

#pragma endregion

#pragma region SCENE_VIEWPORT
		/* ----------------- 场景视口 ----------------- */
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

		/* ---- 网格 ---- */
		RhiMeshHandle CreateMesh(const MeshDesc& Desc) override;
		void DestroyMesh(const RhiMeshHandle& Handle) override;

		/* ---- 纹理 ---- */
		RhiTextureHandle CreateTexture(const TextureDesc& Desc) override;
		void DestroyTexture(const RhiTextureHandle& Handle) override;
		void UpdateTextureSlots(const RhiTextureHandle& Handle, uint32 SlotIndex) override;


#pragma region SINGLE_TIME_COMMAND
		/* ---- 每帧周期 ---- */
		bool BeginFrame() override;
		bool SubmitFrame() override;
		bool PresentFrame() override;

		uint32 GetFrameIndex() override;
		uint32 GetImageIndex() override;

#pragma endregion

		uint64 GetCurrentCameraDescriptorSet() override;
		uint64 GetCurrentLightDescriptorSet() override;
		uint64 GetBindlessDescriptorSets() override;

		void UpdateCameraUniformBuffer(CameraViewportInfo& CameraInfo) override;
		void UpdateLightUniformBuffer(IlluminateArrayInfo& Illuminate) override;

		void* GetCurrentFrameBuffer() override;
		void* GetCurrentCommandBuffer() override;


		/* ----------- 同步 / 后端初始化期信息 ----------- */
		void WaitGPU() override;

		RenderBackendInfo GetRenderBackendInfo() override;

		void SetUIVulkanImpl(IUIVulkanImpl* UIVulkanImpl) override {};

		static constexpr DXGI_FORMAT ConvertRhiToDXGIFormat(ERhiFormat Format);
		static constexpr ERhiFormat ConvertDXGIFormatToRhi(DXGI_FORMAT Format);

	private:
		void ReCreateSwapChain();

		bool CreateUniformBuffers();
		bool CreateUniformBuffer(uint64 Size, ComRef<ID3D12Resource>& OutResource, void** OutMapped);
		RenderBackendInfo CreateRenderBackendInfo();

		bool AllocateSrvSlot(uint32& OutSlot);
		void ReleaseSrvSlot(uint32 Slot);

		bool CreateTestResources();

		RhiMeshHandle m_testMesh = {};
		RhiTextureHandle m_testTexture = {};

		GLFWwindow* m_window = nullptr;
		D3D12DeviceContext m_deviceContext{};
		RenderBackendInfo m_renderBackendInfo{};

		D3D12MeshObjPool m_meshObjPool = {};
		D3D12TextureObjPool m_textureObjPool = {};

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

		uint32 m_nextSrvSlot = 0;
		Vector<uint32> m_freeSrvSlots = {};

		/* -------------------- 抽象层枚举映射 -------------------- */
		struct RhiFormatMapEntry
		{
			ERhiFormat rhiFormat;
			DXGI_FORMAT dxgiFormat;
		};

		static constexpr Array<RhiFormatMapEntry, static_cast<usize>(ERhiFormat::COUNT)> m_formatMapping =
		{ {
			{ERhiFormat::RHI_UNDEFINED, DXGI_FORMAT_UNKNOWN},
			{ERhiFormat::RHI_R8G8B8A8_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM},
			{ERhiFormat::RHI_R8G8B8A8_SNORM, DXGI_FORMAT_R8G8B8A8_SNORM},
			{ERhiFormat::RHI_R8G8B8A8_USCALED, DXGI_FORMAT_R8G8B8A8_UNORM},				// D3D12 不支持USCALED
			{ERhiFormat::RHI_R8G8B8A8_SSCALED, DXGI_FORMAT_R8G8B8A8_SNORM},				// D3D12 不支持SSCALED
			{ERhiFormat::RHI_R8G8B8A8_UINT, DXGI_FORMAT_R8G8B8A8_UINT},
			{ERhiFormat::RHI_R8G8B8A8_SINT, DXGI_FORMAT_R8G8B8A8_SINT},
			{ERhiFormat::RHI_R8G8B8A8_SRGB, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB},			// D3D12 不支持无UNORM

			{ERhiFormat::RHI_B8G8R8A8_UNORM, DXGI_FORMAT_B8G8R8A8_UNORM},
			{ERhiFormat::RHI_B8G8R8A8_SNORM, DXGI_FORMAT_B8G8R8A8_UNORM},				// D3D12 不支持SNORM
			{ERhiFormat::RHI_B8G8R8A8_USCALED, DXGI_FORMAT_B8G8R8A8_UNORM},				// D3D12 不支持USCALED
			{ERhiFormat::RHI_B8G8R8A8_SSCALED, DXGI_FORMAT_B8G8R8A8_UNORM},				// D3D12 不支持SSCALED
			{ERhiFormat::RHI_B8G8R8A8_UINT, DXGI_FORMAT_B8G8R8A8_UNORM},				// D3D12 不支持UINT
			{ERhiFormat::RHI_B8G8R8A8_SINT, DXGI_FORMAT_B8G8R8A8_UNORM},				// D3D12 不支持SINT
			{ERhiFormat::RHI_B8G8R8A8_SRGB, DXGI_FORMAT_B8G8R8A8_UNORM_SRGB},			// D3D12 不支持无UNORM

			{ERhiFormat::RHI_R16G16B16A16_UNORM, DXGI_FORMAT_R16G16B16A16_UNORM},
			{ERhiFormat::RHI_R16G16B16A16_SNORM, DXGI_FORMAT_R16G16B16A16_SNORM},
			{ERhiFormat::RHI_R16G16B16A16_USCALED, DXGI_FORMAT_R16G16B16A16_UNORM},		// D3D12 不支持USCALED
			{ERhiFormat::RHI_R16G16B16A16_SSCALED, DXGI_FORMAT_R16G16B16A16_SNORM},		// D3D12 不支持SSCALED
			{ERhiFormat::RHI_R16G16B16A16_UINT, DXGI_FORMAT_R16G16B16A16_UINT},
			{ERhiFormat::RHI_R16G16B16A16_SINT, DXGI_FORMAT_R16G16B16A16_SINT},
			{ERhiFormat::RHI_R16G16B16A16_SFLOAT, DXGI_FORMAT_R16G16B16A16_FLOAT},

			{ERhiFormat::RHI_D32_SFLOAT, DXGI_FORMAT_D32_FLOAT},
			{ERhiFormat::RHI_S8_UINT, DXGI_FORMAT_R8_UINT},
			{ERhiFormat::RHI_D16_UNORM, DXGI_FORMAT_D16_UNORM},
			{ERhiFormat::RHI_D16_UNORM_S8_UINT, DXGI_FORMAT_D24_UNORM_S8_UINT},			// D3D12 不支持D16_S8
			{ERhiFormat::RHI_D24_UNORM_S8_UINT, DXGI_FORMAT_D24_UNORM_S8_UINT},
			{ERhiFormat::RHI_D32_SFLOAT_S8_UINT, DXGI_FORMAT_D32_FLOAT_S8X24_UINT},
		} };
	};
}