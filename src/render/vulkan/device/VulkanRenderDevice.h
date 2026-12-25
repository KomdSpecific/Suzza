#pragma once

#include "RenderDevice.h"
#include "ObjectManagerBase.h"
#include "VulkanRenderTarget.h"
#include "VulkanBackendContext.h"
#include "VulkanResourceManager.h"
#include "FrameContext.h"

namespace suz
{
	struct ViewportConfigInfo
	{
		VkViewport viewport;
		VkRect2D scissor;
	};

	struct VulkanMesh
	{
		VkBuffer vertexBuffer = VK_NULL_HANDLE;
		VkDeviceMemory vertexBufferMemory = VK_NULL_HANDLE;

		VkBuffer indexBuffer = VK_NULL_HANDLE;
		VkDeviceMemory indexBufferMemory = VK_NULL_HANDLE;
		uint32 indexCount = 0;

		void Destroy(const VkDevice& Device);
	};

	/* 存储所有网格的指针 */
	class VulkanMeshObjPool : public PointerPoolBase<VulkanMesh>
	{
	public:
		VulkanMeshObjPool() = default;

		RhiMeshHandle CreateMesh(VulkanMesh* MeshObj);
		void DestroyMesh(const RhiMeshHandle& Handle);
		bool CheckMeshValid(const RhiMeshHandle& Handle) const;
		bool CheckHasMesh() const;

		VulkanMesh* GetTargetMesh(const RhiMeshHandle& Handle);

	private:
		VulkanMeshObjPool(const VulkanMeshObjPool&) = delete;
		VulkanMeshObjPool& operator=(const VulkanMeshObjPool&) = delete;
	};



	struct VulkanTexture
	{
		VkImage textureImage = VK_NULL_HANDLE;
		VkDeviceMemory textureMemory = VK_NULL_HANDLE;
		VkImageView textureImageView = VK_NULL_HANDLE;
		VkDescriptorSet bindlessSlot = VK_NULL_HANDLE;

		void Destroy(const VkDevice& Device);
	};

	/* 存储所有纹理指针 */
	class VulkanTextureObjPool: public PointerPoolBase<VulkanTexture>
	{
	public:
		VulkanTextureObjPool() = default;

		RhiTextureHandle CreateTexture(VulkanTexture* TextureObj);
		void DestoryTexture(const RhiTextureHandle& Handle);
		bool CheckTextureValid(const RhiTextureHandle& Handle) const;
		bool CheckHasTexture() const;

		VulkanTexture* GetTargetTexture(const RhiTextureHandle& Handle);

	private:
		VulkanTextureObjPool(const VulkanTextureObjPool&) = delete;
		VulkanTextureObjPool& operator=(const VulkanTextureObjPool&) = delete;
	};



	/* 存储所有离屏渲染目标的指针 */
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


	struct RenderDeviceDesc;

	/* 渲染目标抽象类实现, 负责保存渲染配置信息和管理离屏渲染对象(VulkanRenderTarget),
	*  渲染层同样通过调用它进行渲染
	*/
	class VulkanRenderDevice : public IRenderDevice
	{
	public:
		~VulkanRenderDevice() override;

		bool Init(const RenderDeviceDesc& Desc, IUIVulkanImpl* UIVulkanImpl = nullptr);

		const char* GetBackendName() const override { return "vulkan"; }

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

		/* ---- 网格 ---- */
		virtual RhiMeshHandle CreateMesh(const MeshDesc& Desc) override;
		virtual void DestroyMesh(const RhiMeshHandle& Handle) override;

		/* ---- 纹理 ---- */
		virtual RhiTextureHandle CreateTexture(const TextureDesc& Desc) override;
		virtual void DestroyTexture(const RhiTextureHandle& Handle) override;
		virtual void UpdateTextureSlots(const RhiTextureHandle& Handle, uint32 SlotIndex) override;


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

	private:
		VulkanBackendContext CreateVulkanBackendContext();
		RenderBackendInfo CreateRenderBackendInfo(const VulkanBackendContext& Context);

		/* 转换图像布局到期望值 */
		void TransitionImageLayout(const VkImage& Image, const VkFormat& Format, const VkImageLayout& OldLayout, const VkImageLayout& NewLayout);

#pragma region SINGLE_TIME_COMMAND
		VkCommandBuffer BeginSingleTimeCommands();
		void EndSingleTimeCommands(const VkCommandBuffer& CommandBuffer);

#pragma endregion

#pragma region Copy
		/* 复制缓冲区 */
		void CopyBuffer(const VkBuffer& SrcBuffer, const VkBuffer& DstBuffer, const VkDeviceSize& BufferSize);
		/* 复制缓冲区到图像 */
		void CopyBufferToImage(const VkBuffer& SrcBuffer, const VkImage& DstImage, uint32 Width, uint32 Height);

#pragma endregion

		/* 创建特定的缓冲区
		*  1. 缓冲区大小
		*  2. 将要定义缓冲的数据(顶点缓冲或片段缓冲等)
		*  3. 缓冲区内存类型的变量
		*/
		bool CreateBuffer(const VkDeviceSize& DeviceSize, const VkBufferUsageFlags& Usage, const VkMemoryPropertyFlags& Property, VkBuffer& OutBuffer, VkDeviceMemory& OutBufferMemory);

#pragma region GEOMETRY_UPLOAD
		void CreateVertexBuffer(const void* Vertices, VkDeviceSize DataSize, VkBuffer& VertexBuffer, VkDeviceMemory& VertexMemory);
		void CreateIndexBuffer(const uint32* Indices, usize IndexNum, VkBuffer& IndexBuffer, VkDeviceMemory& IndexMemory);

#pragma endregion

		void UpdateBindlessDescriptor(const VkImageView& ImageView, const VkSampler& Sampler, uint32 SlotIndex);

		Vector<VkClearValue> CreateClearValue(const ClearValue& ClearValue);
		VkRenderPassBeginInfo CreateBeginRenderPass(const RenderTargetInfo& RenderConfig, const Vector<VkClearValue>& ClearValues);
		ViewportConfigInfo CreateViewportConfig(const ViewportConfig& Viewport);

		VulkanBackendContext m_backendContext{};
		DeviceContext m_deviceContext{};

		/* Vulkan资源管理器, 负责管理Vulkan的资源(交换链、管线、缓冲区等)生命周期 */
		UniquePtr<VulkanResourceManager> m_vulkanResourceManager = nullptr;
		IUIVulkanImpl* m_uiVulkanImpl = nullptr;						// VulkanUI资源创建抽象实现
		RenderBackendInfo m_backendInfo{};								// Rhi渲染抽象层信息

		VulkanMeshObjPool m_meshObjPool = {};
		VulkanTextureObjPool m_textureObjPool = {};
		VulkanRenderTargetObjPool m_renderTargetPool = {};

		UniquePtr<FrameContext> m_frameContext = nullptr;

	public:
		inline RenderBackendInfo GetRenderBackendInfo() override { return m_backendInfo; }

		inline void SetUIVulkanImpl(IUIVulkanImpl* UIVulkanImpl) override { m_uiVulkanImpl = UIVulkanImpl; }
	};
}