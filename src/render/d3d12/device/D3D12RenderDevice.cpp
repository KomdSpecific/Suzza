#include "D3D12RenderDevice.h"
#include "file/FileSystem.h"

#include "debug/SuzzaLog.h"

#include <GLFW/glfw3.h>

namespace suz
{
	D3D12RenderDevice::~D3D12RenderDevice()
	{
		WaitGPU();

		if (m_cameraUniformBuffer)
		{
			m_cameraUniformBuffer->Unmap(0, nullptr);
			m_cameraUniformBuffer.Reset();
			m_cameraUniformMapped = nullptr;
		}
		if (m_lightUniformBuffer)
		{
			m_lightUniformBuffer->Unmap(0, nullptr);
			m_lightUniformBuffer.Reset();
			m_lightUniformMapped = nullptr;
		}

		if (m_pipeline)
		{
			m_pipeline->Destroy();
		}
		if (m_commandContext)
		{
			m_commandContext->Destroy();
		}
		if (m_swapChain)
		{
			m_swapChain->Destroy();
		}
		if (m_descriptorHeap)
		{
			m_descriptorHeap->Destroy();
		}
		if (m_device)
		{
			m_device->Destroy();
		}
	}

	bool D3D12RenderDevice::Init(const RenderDeviceDesc& Desc)
	{
		if (Desc.enumBackend != ERenderBackend::D3D12)
		{
			SUZZA_LOG_ERROR("接收到渲染后端非法请求, 当前请求后端: D3D12");
			return false;
		}
		
		m_device = UniquePtr<D3D12Device>(new D3D12Device());
		CHECK_BOOL(m_device->Init(), "D3D12Device: 创建D3D12设备失败!");

		/* 构建设备上下文 */
		m_deviceContext.factory = m_device->GetFactory();
		m_deviceContext.adapter = m_device->GetAdapter();
		m_deviceContext.device = m_device->GetDevice();
		m_deviceContext.directQueue = m_device->GetDirectQueue();

		/* 缓存GLFW窗口 */
		m_window = static_cast<GLFWwindow*>(Desc.windowHandle);

		m_descriptorHeap = UniquePtr<D3D12DescriptorHeap>(new D3D12DescriptorHeap(m_deviceContext));
		CHECK_BOOL(m_descriptorHeap->Init(), "D3D12DescriptorHeap: 创建D3D12描述符堆失败!");

		m_swapChain = UniquePtr<D3D12SwapChain>(new D3D12SwapChain(m_deviceContext));
		CHECK_BOOL(m_swapChain->Init(static_cast<GLFWwindow*>(Desc.windowHandle), m_descriptorHeap->GetRTVDescriptorHeap()), "D3D12SwapChain: 创建D3D12交换链失败!");

		m_commandContext = UniquePtr<D3D12CommandContext>(new D3D12CommandContext(m_deviceContext));
		CHECK_BOOL(m_commandContext->Init(), "D3D12CommandContext: 创建D3D12命令上下文失败!");

		m_pipeline = UniquePtr<D3D12Pipeline>(new D3D12Pipeline(m_deviceContext));
		CHECK_BOOL(m_pipeline->Init((FileSystem::GetShadersFolder() / "triangle.hlsl").wstring()), "创建D3D12图形管线失败!");

		m_renderBackendInfo = CreateRenderBackendInfo();

		CHECK_BOOL(CreateUniformBuffers(), "初始化 D3D12 描述符失败!");

		return true;
	}

	RhiExtent2D D3D12RenderDevice::GetSwapChainExtent() const
	{
		D3D12SwapChainExtent extent = m_swapChain->GetSwapChainExtent();
		return RhiExtent2D(extent.width, extent.height);
	}

	ERhiFormat D3D12RenderDevice::GetSwapChainFormat() const
	{
		return ERhiFormat::RHI_R8G8B8A8_UNORM;
	}

	ERhiFormat D3D12RenderDevice::GetDepthImageFormat() const
	{
		return ERhiFormat::RHI_UNDEFINED;
	}

	void D3D12RenderDevice::OnWindowResized(uint32 Width, uint32 Height)
	{
		if (Width == 0 || Height == 0)
			return;

		m_bWindowSizeChanged = true;
		ReSetSwapChainExtent({ Width,Height });
	}

	void D3D12RenderDevice::ReSetSwapChainExtent(const RhiExtent2D& Extent)
	{
	}

	void D3D12RenderDevice::BeginRecordCommandBuffer(void* CommandBuffer)
	{
		ID3D12GraphicsCommandList* commandList = static_cast<ID3D12GraphicsCommandList*>(CommandBuffer);
		if (FAILED(commandList->Reset(m_commandContext->GetCurrentCommandAllocator(m_frameIndex), nullptr)))
		{
			SUZZA_LOG_ERROR("重置 D3D12 命令列表失败!");
		}
	}

	void D3D12RenderDevice::RecordPassCommandBuffer(
		void* CommandBuffer,
		const RenderTargetInfo& RenderInfo,
		const ViewportConfig& Viewport,
		const Vector<uint64>& DescriptorSets,
		const Vector<DrawStageDesc>& Stages,
		const ClearValue& ClearValue,
		bool bDrawUI
	)
	{
		ID3D12GraphicsCommandList* commandList = static_cast<ID3D12GraphicsCommandList*>(CommandBuffer);
		ID3D12Resource* backBuffer = m_swapChain->GetCurrentRenderTarget(m_imageIndex);
		if (!backBuffer)
			return;

		const D3D12_CPU_DESCRIPTOR_HANDLE& rtvHandleBase = m_swapChain->GetRTVHandle(m_imageIndex);

		/* 从呈现(Present)转换到渲染目标(Render_Target) */
		m_swapChain->TransitionRenderTarget(commandList, m_imageIndex, D3D12_RESOURCE_STATE_RENDER_TARGET);

		commandList->OMSetRenderTargets(1, &rtvHandleBase, FALSE, nullptr);

		/* 设置颜色清除值 */
		const float clearColor[4] = {
			ClearValue.color.r,
			ClearValue.color.g,
			ClearValue.color.b,
			ClearValue.color.a
		};
		commandList->ClearRenderTargetView(rtvHandleBase, clearColor, 0, nullptr);

		D3D12_VIEWPORT viewport{};
		viewport.TopLeftX = Viewport.viewport.offset.x;
		viewport.TopLeftY = Viewport.viewport.offset.y;
		viewport.Width = Viewport.viewport.extent.Width;
		viewport.Height = Viewport.viewport.extent.Height;
		viewport.MinDepth = Viewport.viewportMinDepth;
		viewport.MaxDepth = Viewport.viewportMaxDepth;
		commandList->RSSetViewports(1, &viewport);

		D3D12_RECT scissor{};
		scissor.left = Viewport.scissor.offset.x;
		scissor.top = Viewport.scissor.offset.y;
		scissor.right = Viewport.scissor.offset.x + static_cast<LONG>(Viewport.scissor.extent.Width);
		scissor.bottom = Viewport.scissor.offset.y + static_cast<LONG>(Viewport.scissor.extent.Height);
		commandList->RSSetScissorRects(1, &scissor);

		commandList->SetGraphicsRootSignature(m_pipeline->GetRootSignature());
		commandList->SetPipelineState(m_pipeline->GetPipeline());
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		commandList->DrawInstanced(3, 1, 0, 0);

		/* 从渲染目标(Render_Target)转换到呈现(Present) */
		m_swapChain->TransitionRenderTarget(commandList, m_imageIndex, D3D12_RESOURCE_STATE_PRESENT);
	}

	void D3D12RenderDevice::EndRecordCommandBuffer(void* CommandBuffer)
	{
		ID3D12GraphicsCommandList* commandList = static_cast<ID3D12GraphicsCommandList*>(CommandBuffer);
		if (FAILED(commandList->Close()))
		{
			SUZZA_LOG_ERROR("关闭 D3D12 命令列表失败!");
		}
	}

	void D3D12RenderDevice::SetSceneViewportExtent(const RhiExtent2D& Extent)
	{
	}

	bool D3D12RenderDevice::HasSceneViewportTarget() const
	{
		return false;
	}

	RenderTargetHandle D3D12RenderDevice::CreateRenderTarget(const RenderTargetDesc& Desc)
	{
		return RenderTargetHandle();
	}

	void D3D12RenderDevice::DestroyRenderTarget(const RenderTargetHandle& Handle)
	{
	}

	bool D3D12RenderDevice::ResizeRenderTarget(const RenderTargetHandle& Handle, const RhiExtent2D& Extent)
	{
		return false;
	}

	bool D3D12RenderDevice::RenderTargetValid(const RenderTargetHandle& Handle)
	{
		return false;
	}

	float D3D12RenderDevice::GetRenderTargetAspect(const RenderTargetHandle& Handle)
	{
		return 0.0f;
	}

	RhiExtent2D D3D12RenderDevice::GetRenderTargetExtent(const RenderTargetHandle& Handle)
	{
		return RhiExtent2D();
	}

	UITextureId D3D12RenderDevice::GetRenderTargetTextureId(const RenderTargetHandle& Handle)
	{
		return UITextureId();
	}

	RenderTargetInfo D3D12RenderDevice::GetRenderTargetInfo(const RenderTargetHandle& Handle)
	{
		return RenderTargetInfo();
	}

	RhiMeshHandle D3D12RenderDevice::CreateMesh(const MeshDesc& Desc)
	{
		return RhiMeshHandle();
	}

	void D3D12RenderDevice::DestroyMesh(const RhiMeshHandle& Handle)
	{
	}

	RhiTextureHandle D3D12RenderDevice::CreateTexture(const TextureDesc& Desc)
	{
		return RhiTextureHandle();
	}

	void D3D12RenderDevice::DestroyTexture(const RhiTextureHandle& Handle)
	{
	}

	void D3D12RenderDevice::UpdateTextureSlots(const RhiTextureHandle& Handle, uint32 SlotIndex)
	{
	}

	bool D3D12RenderDevice::BeginFrame()
	{
		if (!m_commandContext || !m_swapChain)
			return false;

		/* 在帧开始时检测并重建交换链 */
		if (m_bWindowSizeChanged)
		{
			SUZZA_LOG_INFO("检测到窗口大小变化, 将重建交换链");
			ReCreateSwapChain();
		}

		m_commandContext->WaitForFenceValue(m_frameIndex);
		CHECK_BOOL(m_commandContext->ReSetCurrentCommandAllocator(m_frameIndex), "重置 D3D12 命令分配器失败!");

		m_imageIndex = static_cast<uint32>(m_swapChain->GetSwapChain()->GetCurrentBackBufferIndex());

		return true;
	}

	bool D3D12RenderDevice::SubmitFrame()
	{
		if (!m_commandContext || !m_deviceContext.DirectQueueValid())
			return false;

		ID3D12GraphicsCommandList* commandList = m_commandContext->GetCurrnetGraphicsCommandList(m_frameIndex);
		if (!commandList)
			return false;

		const Array<ID3D12CommandList*, 1> commandListArray = { commandList };
		m_deviceContext.directQueue->ExecuteCommandLists(static_cast<UINT>(commandListArray.size()), commandListArray.data());

		return true;
	}

	bool D3D12RenderDevice::PresentFrame()
	{
		if (!m_swapChain)
			return false;

		if (!m_swapChain->Present(1))
		{
			SUZZA_LOG_ERROR("呈现交换链失败, 将重建交换链!");
			m_bWindowSizeChanged = true;
		}

		uint64 fenceValue = m_commandContext->SignalFence(m_deviceContext.directQueue, m_frameIndex);
		if (fenceValue == NO_WORKING_FENCE_VALUE)
		{
			SUZZA_LOG_ERROR("发送 D3D12 围栏信号失败!");
		}

		m_frameIndex = (m_frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
		return true;
	}

	uint32 D3D12RenderDevice::GetFrameIndex()
	{
		return m_frameIndex;
	}

	uint32 D3D12RenderDevice::GetImageIndex()
	{
		return m_imageIndex;
	}

	uint64 D3D12RenderDevice::GetCurrentCameraDescriptorSet()
	{
		return uint64();
	}

	uint64 D3D12RenderDevice::GetCurrentLightDescriptorSet()
	{
		return uint64();
	}

	uint64 D3D12RenderDevice::GetBindlessDescriptorSets()
	{
		return uint64();
	}

	void* D3D12RenderDevice::GetCameraUniformBuffersMapped()
	{
		return m_cameraUniformMapped;
	}

	void* D3D12RenderDevice::GetLightUniformBuffersMapped()
	{
		return m_lightUniformMapped;
	}

	void* D3D12RenderDevice::GetCurrentFrameBuffer()
	{
		if (!m_swapChain)
			return nullptr;
		return m_swapChain->GetCurrentRenderTarget(m_imageIndex);
	}

	void* D3D12RenderDevice::GetCurrentCommandBuffer()
	{
		if (!m_commandContext)
			return nullptr;
		return m_commandContext->GetCurrnetGraphicsCommandList(m_frameIndex);
	}

	void D3D12RenderDevice::WaitGPU()
	{
		if (!m_commandContext) return;

		m_commandContext->WaitAllFenceValue();

		if (m_deviceContext.DirectQueueValid())
		{
			m_commandContext->WaitQueueIdle(m_deviceContext.directQueue);
		}
	}

	RenderBackendInfo D3D12RenderDevice::GetRenderBackendInfo()
	{
		return m_renderBackendInfo;
	}

	void D3D12RenderDevice::ReCreateSwapChain()
	{
		/* 窗口最小化处理 */
		int width = 0, height = 0;
		glfwGetFramebufferSize(m_window, &width, &height);
		if (width == 0 || height == 0)
			return;

		/* 等待设备完成工作 */
		WaitGPU();

		/* 正式重建交换链 */
		if (!m_swapChain->ReCreate(width, height, m_descriptorHeap->GetRTVDescriptorHeap()))
		{
			SUZZA_LOG_ERROR("重建交换链失败!");
			return;
		}

		m_bWindowSizeChanged = false;
	}

	bool D3D12RenderDevice::CreateUniformBuffers()
	{
		CHECK_BOOL(CreateUniformBuffer(sizeof(CameraViewportInfo), m_cameraUniformBuffer, &m_cameraUniformMapped));
		CHECK_BOOL(CreateUniformBuffer(sizeof(IlluminateArrayInfo), m_lightUniformBuffer, &m_lightUniformMapped));

		return true;
	}

	bool D3D12RenderDevice::CreateUniformBuffer(uint64 Size, ComRef<ID3D12Resource>& OutResource, void** OutMapped)
	{
		D3D12_HEAP_PROPERTIES properties{};
		properties.Type = D3D12_HEAP_TYPE_UPLOAD;
		properties.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
		properties.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
		properties.CreationNodeMask = 0;
		properties.VisibleNodeMask = 0;

		D3D12_RESOURCE_DESC desc{};
		desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
		desc.Alignment = 0;
		desc.Width = Size;
		desc.Height = 1;
		desc.DepthOrArraySize = 1;
		desc.MipLevels = 1;
		desc.Format = DXGI_FORMAT_UNKNOWN;
		desc.SampleDesc.Count = 1;
		desc.SampleDesc.Quality = 0;
		desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
		desc.Flags = D3D12_RESOURCE_FLAG_NONE;

		if (FAILED(m_deviceContext.device->CreateCommittedResource(
			&properties,
			D3D12_HEAP_FLAG_NONE,
			&desc,
			D3D12_RESOURCE_STATE_GENERIC_READ,
			nullptr,
			IID_PPV_ARGS(&OutResource)
		)))
		{
			SUZZA_LOG_ERROR("创建 D3D12 上传缓冲失败!");
			return false;
		}

		if (FAILED(OutResource->Map(0, nullptr, OutMapped)))
		{
			SUZZA_LOG_ERROR("映射 D3D12 上传缓冲失败!");
			return false;
		}

		return true;
	}

	RenderBackendInfo D3D12RenderDevice::CreateRenderBackendInfo()
	{
		RenderBackendInfo info{};
		info.backendName = "d3d12";
		info.instance = m_device->GetFactory();
		info.physicalDevice = m_device->GetAdapter();
		info.device = m_device->GetDevice();
		info.graphicsQueue = m_device->GetDirectQueue();

		info.imageCount = MAX_FRAMES_IN_FLIGHT;
		info.swapChainExtent = { m_swapChain->GetSwapChainExtent().width,m_swapChain->GetSwapChainExtent().height };
		info.swapChainFormat = ERhiFormat::RHI_R8G8B8A8_UNORM;
		info.depthImageFormat = ERhiFormat::RHI_UNDEFINED;

		info.bDynamicRendering = false;

		return info;
	}
}