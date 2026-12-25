#include "D3D12RenderDevice.h"
#include "functionLibrary/D3D12FunctionLibrary.h"
#include "file/FileSystem.h"

#include "Vertex.h"
#include <glm/gtc/matrix_transform.hpp>

#include "debug/SuzzaLog.h"

#include <GLFW/glfw3.h>

namespace suz
{
	static uint64 AlignUp(uint64 Value, uint64 Alignment)
	{
		return (Value + Alignment - 1) / Alignment * Alignment;
	}
}

namespace suz
{
	void D3D12Mesh::Destroy()
	{
		if (indexBuffer)
		{
			indexBuffer.Reset();
		}
		indexBufferView = {};
		indexCount = 0;

		if (vertexBuffer)
		{
			vertexBuffer.Reset();
		}
		vertexBufferView = {};
	}

	RhiMeshHandle D3D12MeshObjPool::CreateMesh(D3D12Mesh* Mesh)
	{
		if (!Mesh)
			return RhiMeshHandle();

		HandleBase handle = Allocate(Mesh);
		return RhiMeshHandle(handle.index, handle.generation);
	}

	void D3D12MeshObjPool::DestroyMesh(const RhiMeshHandle& Handle)
	{
		Free(HandleBase(Handle.index, Handle.generation));
	}

	bool D3D12MeshObjPool::CheckMeshValid(const RhiMeshHandle& Handle) const
	{
		CHECK_BOOL(Handle.IsValid(), "Mesh句柄不合法, 获取失败!");

		return CheckValid(HandleBase(Handle.index, Handle.generation));
	}

	bool D3D12MeshObjPool::CheckHasMesh() const
	{
		for (const ObjectPtrInfo& info : m_ptrSlots)
		{
			if (info.isAlive && info.ptr)
			{
				return true;
			}
		}

		return false;
	}

	D3D12Mesh* D3D12MeshObjPool::GetTargetMesh(const RhiMeshHandle& Handle)
	{
		CHECK_NULLPTR(Handle.IsValid(), "Mesh句柄不合法, 获取失败!");

		if (D3D12Mesh* mesh = Find(HandleBase(Handle.index, Handle.generation)))
		{
			return mesh;
		}

		return nullptr;
	}

	void D3D12Texture::Destroy()
	{
		if (imageResource)
		{
			imageResource.Reset();
			imageResource = nullptr;
		}
	}

	RhiTextureHandle D3D12TextureObjPool::CreateTexture(D3D12Texture* TextureObj)
	{
		if(!TextureObj)
			return RhiTextureHandle();

		HandleBase handle = Allocate(TextureObj);
		return RhiTextureHandle(handle.index, handle.generation);
	}

	void D3D12TextureObjPool::DestoryTexture(const RhiTextureHandle& Handle)
	{
		Free(HandleBase(Handle.index, Handle.generation));
	}

	bool D3D12TextureObjPool::CheckTextureValid(const RhiTextureHandle& Handle) const
	{
		CHECK_BOOL(Handle.IsValid(), "Mesh句柄不合法, 获取失败!");

		return CheckValid(HandleBase(Handle.index, Handle.generation));
	}

	bool D3D12TextureObjPool::CheckHasTexture() const
	{
		for (const ObjectPtrInfo& info : m_ptrSlots)
		{
			if (info.isAlive && info.ptr)
			{
				return true;
			}
		}

		return false;
	}

	D3D12Texture* D3D12TextureObjPool::GetTargetTexture(const RhiTextureHandle& Handle)
	{
		CHECK_NULLPTR(Handle.IsValid(), "Mesh句柄不合法, 获取失败!");

		if (D3D12Texture* texture = Find(HandleBase(Handle.index, Handle.generation)))
		{
			return texture;
		}

		return nullptr;
	}

	D3D12RenderDevice::~D3D12RenderDevice()
	{
		WaitGPU();

		if (m_testTexture.IsValid())
		{
			DestroyTexture(m_testTexture);
			m_testTexture = RhiTextureHandle();
		}

		if (m_testMesh.IsValid())
		{
			DestroyMesh(m_testMesh);
			m_testMesh = RhiMeshHandle();
		}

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
		CHECK_BOOL(m_swapChain->Init(static_cast<GLFWwindow*>(Desc.windowHandle), m_descriptorHeap->GetRTVDescriptorHeap(), m_descriptorHeap->GetDSVDescriptorHeap()), "D3D12SwapChain: 创建D3D12交换链失败!");

		m_commandContext = UniquePtr<D3D12CommandContext>(new D3D12CommandContext(m_deviceContext));
		CHECK_BOOL(m_commandContext->Init(), "D3D12CommandContext: 创建D3D12命令上下文失败!");

		m_pipeline = UniquePtr<D3D12Pipeline>(new D3D12Pipeline(m_deviceContext));
		CHECK_BOOL(m_pipeline->Init((FileSystem::GetShadersFolder() / "mesh.hlsl").wstring()), "创建D3D12图形管线失败!");

		m_renderBackendInfo = CreateRenderBackendInfo();

		CHECK_BOOL(CreateUniformBuffers(), "初始化 D3D12 描述符失败!");

		CHECK_BOOL(CreateTestResources(), "创建 D3D12 测试网格/纹理失败!");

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
		return ERhiFormat::RHI_D32_SFLOAT;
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
		if (!commandList || !backBuffer)
			return;

		const D3D12_CPU_DESCRIPTOR_HANDLE& rtvHandle = m_swapChain->GetRTVHandle(m_imageIndex);
		const D3D12_CPU_DESCRIPTOR_HANDLE& dsvHandleBase = m_swapChain->GetDSVHandleBase();

		/* 从呈现(Present)转换到渲染目标(Render_Target) */
		m_swapChain->TransitionRenderTarget(commandList, m_imageIndex, D3D12_RESOURCE_STATE_RENDER_TARGET);

		commandList->OMSetRenderTargets(1, &rtvHandle, 1, &dsvHandleBase);

		/* 设置颜色清除值 */
		const float clearColor[4] = {
			ClearValue.color.r,
			ClearValue.color.g,
			ClearValue.color.b,
			ClearValue.color.a
		};
		commandList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);
		commandList->ClearDepthStencilView(dsvHandleBase, D3D12_CLEAR_FLAG_DEPTH, static_cast<FLOAT>(ClearValue.depth), static_cast<UINT8>(ClearValue.stencil), 0, nullptr);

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

		ID3D12DescriptorHeap* descriptorHeaps[] = { m_descriptorHeap->GetSRVDescriptorHeap() };
		commandList->SetDescriptorHeaps(1, descriptorHeaps);

		commandList->SetGraphicsRootSignature(m_pipeline->GetRootSignature());
		commandList->SetPipelineState(m_pipeline->GetPipeline());
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		if (m_testMesh.IsValid() && m_testTexture.IsValid())
		{
			D3D12Mesh* mesh = m_meshObjPool.GetTargetMesh(m_testMesh);
			D3D12Texture* texture = m_textureObjPool.GetTargetTexture(m_testTexture);

			if (mesh && texture)
			{
				ModelConstant constant{};
				constant.modelMatrix = glm::rotate(
					glm::scale(glm::mat4(1.0f), glm::vec3(0.6f)),
					glm::radians(30.0f),
					glm::vec3(0.4f, 1.0f, 0.2f)
				);
				constant.specularColor = glm::vec3(1.0f);
				constant.shininess = 32.0f;
				constant.slotIndex = 0;

				commandList->SetGraphicsRoot32BitConstants(
					0,
					static_cast<UINT>(sizeof(ModelConstant) / sizeof(uint32)),
					&constant,
					0
				);

				commandList->SetGraphicsRootConstantBufferView(
					1,
					m_cameraUniformBuffer->GetGPUVirtualAddress()
				);

				commandList->SetGraphicsRootDescriptorTable(2, texture->srvGPUHandle);

				commandList->IASetVertexBuffers(0, 1, &mesh->vertexBufferView);
				commandList->IASetIndexBuffer(&mesh->indexBufferView);
				commandList->DrawIndexedInstanced(mesh->indexCount, 1, 0, 0, 0);
			}
		}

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
		if (!Desc.IsValid())
		{
			SUZZA_LOG_ERROR("MeshDesc 不合法!");
			return RhiMeshHandle();
		}

		uint64 vertexSize = static_cast<uint64>(Desc.vertexStride) * Desc.vertexCount;
		uint64 indexSize = static_cast<uint64>(sizeof(uint32)) * Desc.indexCount;

		/* 1. 创建GPU资源 */
		D3D12Mesh* mesh = new D3D12Mesh();
		D3D12FunctionLibrary::CreateResource(m_deviceContext.device, vertexSize, D3D12_HEAP_TYPE_DEFAULT, D3D12_RESOURCE_STATE_COMMON, mesh->vertexBuffer.GetAddressOf());
		D3D12FunctionLibrary::CreateResource(m_deviceContext.device, indexSize, D3D12_HEAP_TYPE_DEFAULT, D3D12_RESOURCE_STATE_COMMON, mesh->indexBuffer.GetAddressOf());
		if (!mesh->vertexBuffer || !mesh->indexBuffer)
		{
			mesh->Destroy();
			delete mesh;
			return RhiMeshHandle();
		}

		/* 2. 临时上传堆, CPU可写临时缓冲, 出作用域销毁 */
		ID3D12Resource* uploadVertexBuffer = nullptr;
		ID3D12Resource* uploadIndexBuffer = nullptr;
		
		auto resourceCreateFailed = [&]() -> RhiMeshHandle
			{
				if (uploadVertexBuffer)
				{
					uploadVertexBuffer->Release();
				}
				if (uploadIndexBuffer)
				{
					uploadIndexBuffer->Release();
				}

				mesh->Destroy();
				delete mesh;
				return RhiMeshHandle();
			};

		D3D12FunctionLibrary::CreateResource(m_deviceContext.device, vertexSize, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ, &uploadVertexBuffer);
		D3D12FunctionLibrary::CreateResource(m_deviceContext.device, indexSize, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ, &uploadIndexBuffer);
		if (!uploadVertexBuffer || !uploadIndexBuffer)
			return resourceCreateFailed();

		/* 3. 映射上传缓冲区, 上传GPU数据 */
		void* vertexMapped = nullptr;
		void* indexMapped = nullptr;
		D3D12_RANGE readRange = { 0,0 };

		if (FAILED(uploadVertexBuffer->Map(0, &readRange, &vertexMapped)))
			return resourceCreateFailed();
		if (FAILED(uploadIndexBuffer->Map(0, &readRange, &indexMapped)))
			return resourceCreateFailed();

		memcpy(vertexMapped, Desc.vertexData, static_cast<usize>(vertexSize));
		memcpy(indexMapped, Desc.indexData, static_cast<usize>(indexSize));

		uploadVertexBuffer->Unmap(0, nullptr);
		uploadIndexBuffer->Unmap(0, nullptr);

		/* 4. 资源屏障, 缓冲区状态转换 + Copy */
		ID3D12GraphicsCommandList* commandList = m_commandContext->BeginSingleGraphicsCommandList();
		if (!commandList)
			return resourceCreateFailed();

		/* 顶点缓冲拷贝 */
		D3D12FunctionLibrary::TransitionResource(mesh->vertexBuffer.Get(), commandList, D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_COPY_DEST);
		commandList->CopyResource(mesh->vertexBuffer.Get(), uploadVertexBuffer);
		D3D12FunctionLibrary::TransitionResource(mesh->vertexBuffer.Get(), commandList, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

		/* 索引缓冲拷贝 */
		D3D12FunctionLibrary::TransitionResource(mesh->indexBuffer.Get(), commandList, D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_COPY_DEST);
		commandList->CopyResource(mesh->indexBuffer.Get(), uploadIndexBuffer);
		D3D12FunctionLibrary::TransitionResource(mesh->indexBuffer.Get(), commandList, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_INDEX_BUFFER);

		m_commandContext->EndSingleGraphicsCommandList(commandList);

		mesh->vertexBufferView.BufferLocation = mesh->vertexBuffer->GetGPUVirtualAddress();
		mesh->vertexBufferView.StrideInBytes = static_cast<UINT>(Desc.vertexStride);
		mesh->vertexBufferView.SizeInBytes = static_cast<UINT>(vertexSize);

		mesh->indexBufferView.BufferLocation = mesh->indexBuffer->GetGPUVirtualAddress();
		mesh->indexBufferView.Format = DXGI_FORMAT_R32_UINT;
		mesh->indexBufferView.SizeInBytes = static_cast<UINT>(indexSize);

		mesh->indexCount = Desc.indexCount;

		return m_meshObjPool.CreateMesh(mesh);
	}

	void D3D12RenderDevice::DestroyMesh(const RhiMeshHandle& Handle)
	{
		D3D12Mesh* mesh = m_meshObjPool.GetTargetMesh(Handle);
		if (!mesh)
			return;

		mesh->Destroy();

		m_meshObjPool.DestroyMesh(Handle);
	}

	RhiTextureHandle D3D12RenderDevice::CreateTexture(const TextureDesc& Desc)
	{
		if (!Desc.IsValid())
		{
			SUZZA_LOG_ERROR("TextureDesc 不合法!");
			return RhiTextureHandle();
		}

		if (Desc.format != ERhiFormat::RHI_R8G8B8A8_UNORM &&
			Desc.format != ERhiFormat::RHI_R8G8B8A8_SRGB)
		{
			SUZZA_LOG_ERROR("当前只支持 RGBA8 纹理!");
			return RhiTextureHandle();
		}

		const DXGI_FORMAT format = ConvertRhiToDXGIFormat(Desc.format);
		uint32 SlotIndex = 0;
		if (!AllocateSrvSlot(SlotIndex))
			return RhiTextureHandle();

		/* 1. 创建堆纹理资源 */
		D3D12Texture* texture = new D3D12Texture();
		texture->slotIndex = SlotIndex;
		texture->srvCPUHandle = m_descriptorHeap->GetSRVCPUHandle(SlotIndex);
		texture->srvGPUHandle = m_descriptorHeap->GetSRVGPUHandle(SlotIndex);

		uint64 rowPitch = (static_cast<uint64>(Desc.width) * 4) + (D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1) + D3D12_TEXTURE_DATA_PITCH_ALIGNMENT * D3D12_TEXTURE_DATA_PITCH_ALIGNMENT;
		uint64 uploadSize = rowPitch * Desc.height;

		/* 2. 创建上传缓冲区 */
		ID3D12Resource* uploadBuffer = nullptr;

		auto textureCreateFailed = [&]() -> RhiTextureHandle
			{
				if (uploadBuffer)
				{
					uploadBuffer->Release();
				}
				ReleaseSrvSlot(SlotIndex);
				delete texture;
				return RhiTextureHandle();
			};

		D3D12FunctionLibrary::CreateResource(
			m_deviceContext.device,
			uploadSize,
			D3D12_HEAP_TYPE_UPLOAD,
			D3D12_RESOURCE_STATE_GENERIC_READ,
			&uploadBuffer
		);
		if (!uploadBuffer)
			return textureCreateFailed();
		
		/* 3. 拷贝纹理资源到上传缓冲区 */
		void* mapped = nullptr;
		D3D12_RANGE range{ 0,0 };

		if (FAILED(uploadBuffer->Map(0, &range, &mapped)))
			return textureCreateFailed();

		const uint8* source = static_cast<const uint8*>(Desc.imagePixels);
		const uint64 sourceRowPitch = static_cast<uint64>(Desc.width) * 4;

		for (uint32 rowIndex = 0; rowIndex < Desc.height; ++rowIndex)
		{
			memcpy(
				static_cast<uint8*>(mapped) + rowPitch * rowIndex,
				source + sourceRowPitch * rowIndex,
				static_cast<usize>(sourceRowPitch)
			);
		}

		uploadBuffer->Unmap(0, nullptr);

		/* 4. 创建纹理GPU资源 */
		D3D12FunctionLibrary::CreateResource(
			m_deviceContext.device,
			Desc.width, Desc.height,
			D3D12_RESOURCE_DIMENSION_TEXTURE2D,
			format,
			D3D12_TEXTURE_LAYOUT_UNKNOWN,
			D3D12_RESOURCE_FLAG_NONE,
			D3D12_HEAP_TYPE_DEFAULT,
			D3D12_RESOURCE_STATE_COPY_DEST,
			nullptr,
			texture->imageResource.ReleaseAndGetAddressOf()
		);
		if (!texture->imageResource)
			return textureCreateFailed();

		/* 4. 缓冲区状态转换 + Copy */
		ID3D12GraphicsCommandList* commandList = m_commandContext->BeginSingleGraphicsCommandList();
		if (!commandList)
			return textureCreateFailed();

		D3D12FunctionLibrary::CopyBufferToTexture(commandList, uploadBuffer, texture->imageResource.Get(), D3D12_RESOURCE_STATE_COPY_DEST, format, Desc.width, Desc.height, rowPitch);

		m_commandContext->EndSingleGraphicsCommandList(commandList);

		/* 5. 创建着色器视图资源 */
		D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
		srvDesc.Format = format;
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srvDesc.Texture2D.MipLevels = 1;

		m_deviceContext.device->CreateShaderResourceView(
			texture->imageResource.Get(),
			&srvDesc,
			texture->srvCPUHandle
		);

		return m_textureObjPool.CreateTexture(texture);
	}

	void D3D12RenderDevice::DestroyTexture(const RhiTextureHandle& Handle)
	{
		D3D12Texture* texture = m_textureObjPool.GetTargetTexture(Handle);
		if (!texture)
			return;

		texture->Destroy();
		ReleaseSrvSlot(texture->slotIndex);
		m_textureObjPool.DestoryTexture(Handle);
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

	void D3D12RenderDevice::UpdateCameraUniformBuffer(CameraViewportInfo& CameraInfo)
	{
		/* 将摄像机数据传入映射内存 */
		memcpy(m_cameraUniformMapped, &CameraInfo, sizeof(CameraInfo));
	}

	void D3D12RenderDevice::UpdateLightUniformBuffer(IlluminateArrayInfo& Illuminate)
	{
		/* 将光照数据传入映射内存 */
		memcpy(m_lightUniformMapped, &Illuminate, sizeof(Illuminate));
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

	constexpr DXGI_FORMAT D3D12RenderDevice::ConvertRhiToDXGIFormat(ERhiFormat Format)
	{
		for (const RhiFormatMapEntry& entry : m_formatMapping)
		{
			if (entry.rhiFormat == Format)
				return entry.dxgiFormat;
		}

		return DXGI_FORMAT_UNKNOWN;
	}

	constexpr ERhiFormat D3D12RenderDevice::ConvertDXGIFormatToRhi(DXGI_FORMAT Format)
	{
		for (const RhiFormatMapEntry& entry : m_formatMapping)
		{
			if (entry.dxgiFormat == Format)
				return entry.rhiFormat;
		}

		return ERhiFormat::RHI_UNDEFINED;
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
		if (!m_swapChain->ReCreate(width, height, m_descriptorHeap->GetRTVDescriptorHeap(), m_descriptorHeap->GetDSVDescriptorHeap()))
		{
			SUZZA_LOG_ERROR("重建交换链失败!");
			return;
		}

		m_bWindowSizeChanged = false;
	}

	bool D3D12RenderDevice::CreateUniformBuffers()
	{
		CHECK_BOOL(CreateUniformBuffer(AlignUp(sizeof(CameraViewportInfo), 256), m_cameraUniformBuffer, &m_cameraUniformMapped));
		CHECK_BOOL(CreateUniformBuffer(AlignUp(sizeof(IlluminateArrayInfo), 256), m_lightUniformBuffer, &m_lightUniformMapped));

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

		memset(*OutMapped, 0, sizeof(Size));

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
		info.depthImageFormat = ERhiFormat::RHI_D32_SFLOAT;

		info.bDynamicRendering = false;

		return info;
	}

	bool D3D12RenderDevice::AllocateSrvSlot(uint32& OutSlot)
	{
		if (!m_freeSrvSlots.empty())
		{
			OutSlot = m_freeSrvSlots.back();
			m_freeSrvSlots.pop_back();
			return true;
		}

		if (m_nextSrvSlot >= INVALID_SAMPLED_TEXTURE_SLOT)
		{
			SUZZA_LOG_ERROR("纹理槽位已耗尽!");
			return false;
		}
		OutSlot = m_nextSrvSlot++;

		return true;
	}

	void D3D12RenderDevice::ReleaseSrvSlot(uint32 Slot)
	{
		if (Slot < INVALID_SAMPLED_TEXTURE_SLOT)
		{
			m_freeSrvSlots.push_back(Slot);
		}
	}

	bool D3D12RenderDevice::CreateTestResources()
	{
		Vector<ModelVertexData> vertices;
		Vector<uint32> indices;

		auto AddQuad = [&](const glm::vec3& p0,
			const glm::vec3& p1,
			const glm::vec3& p2,
			const glm::vec3& p3,
			const glm::vec3& normal)
			{
				const uint32 baseIndex = static_cast<uint32>(vertices.size());

				const glm::vec3 positions[4] = { p0, p1, p2, p3 };
				const glm::vec2 uvs[4] =
				{
					{ 0.0f, 1.0f },
					{ 1.0f, 1.0f },
					{ 1.0f, 0.0f },
					{ 0.0f, 0.0f }
				};

				for (int i = 0; i < 4; ++i)
				{
					ModelVertexData vertex{};
					vertex.location = positions[i];
					vertex.color = { 1.0f, 1.0f, 1.0f };
					vertex.normal = normal;
					vertex.texCoord = uvs[i];
					vertices.push_back(vertex);
				}

				indices.push_back(baseIndex + 0);
				indices.push_back(baseIndex + 1);
				indices.push_back(baseIndex + 2);
				indices.push_back(baseIndex + 0);
				indices.push_back(baseIndex + 2);
				indices.push_back(baseIndex + 3);
			};

		// 单位立方体，六个面
		AddQuad({ -1, -1, -1 }, { -1,  1, -1 }, { 1,  1, -1 }, { 1, -1, -1 }, { 0,  0, -1 });
		AddQuad({ -1, -1,  1 }, { -1,  1,  1 }, { 1,  1,  1 }, { 1, -1,  1 }, { 0,  0,  1 });
		AddQuad({ -1, -1, -1 }, { -1, -1,  1 }, { -1,  1,  1 }, { -1,  1, -1 }, { -1,  0,  0 });
		AddQuad({ 1, -1, -1 }, { 1, -1,  1 }, { 1,  1,  1 }, { 1,  1, -1 }, { 1,  0,  0 });
		AddQuad({ -1, -1, -1 }, { 1, -1, -1 }, { 1, -1,  1 }, { -1, -1,  1 }, { 0, -1,  0 });
		AddQuad({ -1,  1, -1 }, { 1,  1, -1 }, { 1,  1,  1 }, { -1,  1,  1 }, { 0,  1,  0 });

		MeshDesc meshDesc{};
		meshDesc.vertexData = vertices.data();
		meshDesc.vertexStride = sizeof(ModelVertexData);
		meshDesc.vertexCount = static_cast<uint32>(vertices.size());
		meshDesc.indexData = indices.data();
		meshDesc.indexCount = static_cast<uint32>(indices.size());

		m_testMesh = CreateMesh(meshDesc);
		if (!m_testMesh.IsValid())
		{
			SUZZA_LOG_ERROR("创建测试 Mesh 失败!");
			return false;
		}

		constexpr uint32 textureSize = 64;
		Vector<uint8> pixels(textureSize * textureSize * 4);

		for (uint32 y = 0; y < textureSize; ++y)
		{
			for (uint32 x = 0; x < textureSize; ++x)
			{
				const bool checker = (((x / 8) + (y / 8)) & 1) != 0;

				const size_t offset = (static_cast<size_t>(y) * textureSize + x) * 4;
				pixels[offset + 0] = checker ? 230 : 40;
				pixels[offset + 1] = checker ? 80 : 200;
				pixels[offset + 2] = checker ? 40 : 230;
				pixels[offset + 3] = 255;
			}
		}

		TextureDesc textureDesc{};
		textureDesc.imagePixels = pixels.data();
		textureDesc.width = textureSize;
		textureDesc.height = textureSize;
		textureDesc.format = ERhiFormat::RHI_R8G8B8A8_UNORM;

		m_testTexture = CreateTexture(textureDesc);
		if (!m_testTexture.IsValid())
		{
			SUZZA_LOG_ERROR("创建测试 Texture 失败!");
			return false;
		}

		return true;
	}
}