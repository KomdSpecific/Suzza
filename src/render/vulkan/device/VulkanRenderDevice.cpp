#include "VulkanRenderDevice.h"
#include "RenderDeviceFactory.h"
#include "functionLibrary/VulkanFunctionLibrary.h"
#include "UIVulkanImpl.h"
#include "macros/DrawingConfigMacro.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	void VulkanMesh::Destroy(const VkDevice& Device)
	{
		vkDestroyBuffer(Device, vertexBuffer, nullptr);
		vkFreeMemory(Device, vertexBufferMemory, nullptr);

		vkDestroyBuffer(Device, indexBuffer, nullptr);
		vkFreeMemory(Device, indexBufferMemory, nullptr);
	}

	RhiMeshHandle VulkanMeshObjPool::CreateMesh(VulkanMesh* MeshObj)
	{
		HandleBase handle = Allocate(MeshObj);
		return RhiMeshHandle(handle.index, handle.generation);
	}

	void VulkanMeshObjPool::DestroyMesh(const RhiMeshHandle& Handle)
	{
		Free(HandleBase(Handle.index, Handle.generation));
	}

	bool VulkanMeshObjPool::CheckMeshValid(const RhiMeshHandle& Handle) const
	{
		if (!Handle.IsValid())
		{
			SUZZA_LOG_ERROR("Mesh句柄不合法, 获取失败!");
			return false;
		}

		return CheckValid(HandleBase(Handle.index, Handle.generation));
	}

	bool VulkanMeshObjPool::CheckHasMesh() const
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

	VulkanMesh* VulkanMeshObjPool::GetTargetMesh(const RhiMeshHandle& Handle)
	{
		if (!Handle.IsValid())
		{
			SUZZA_LOG_ERROR("Mesh句柄不合法, 获取失败!");
			return nullptr;
		}

		if (VulkanMesh* vkMesh = Find(HandleBase(Handle.index, Handle.generation)))
		{
			return vkMesh;
		}

		return nullptr;
	}

	void VulkanTexture::Destroy(const VkDevice& Device)
	{
		vkDestroyImageView(Device, textureImageView, nullptr);

		vkDestroyImage(Device, textureImage, nullptr);
		vkFreeMemory(Device, textureMemory, nullptr);
	}

	RhiTextureHandle VulkanTextureObjPool::CreateTexture(VulkanTexture* TextureObj)
	{
		HandleBase handle = Allocate(TextureObj);
		return RhiTextureHandle(handle.index, handle.generation);
	}

	void VulkanTextureObjPool::DestoryTexture(const RhiTextureHandle& Handle)
	{
		Free(HandleBase(Handle.index, Handle.generation));
	}

	bool VulkanTextureObjPool::CheckTextureValid(const RhiTextureHandle& Handle) const
	{
		if (!Handle.IsValid())
		{
			SUZZA_LOG_ERROR("Mesh句柄不合法, 获取失败!");
			return false;
		}

		return CheckValid(HandleBase(Handle.index, Handle.generation));
	}

	bool VulkanTextureObjPool::CheckHasTexture() const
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

	VulkanTexture* VulkanTextureObjPool::GetTargetTexture(const RhiTextureHandle& Handle)
	{
		if (!Handle.IsValid())
		{
			SUZZA_LOG_ERROR("Texture句柄不合法, 获取失败!");
			return nullptr;
		}

		if (VulkanTexture* texture = Find(HandleBase(Handle.index, Handle.generation)))
		{
			return texture;
		}

		return nullptr;
	}

	RenderTargetHandle VulkanRenderTargetObjPool::CreateRenderTarget(
		const DeviceContext& Context,
		const RenderTargetDesc& Desc,
		VkRenderPass RenderPass,
		VkCommandPool CommandPool
	)
	{
		VulkanRenderTarget* renderTarget = new VulkanRenderTarget();
		if (!renderTarget->Init(Context, Desc, RenderPass, CommandPool))
		{
			delete renderTarget;
			return RenderTargetHandle();
		}

		HandleBase handle = Allocate(renderTarget);

		return RenderTargetHandle(handle.index, handle.generation);
	}

	void VulkanRenderTargetObjPool::DestroyRenderTarget(const RenderTargetHandle& Handle)
	{
		if (VulkanRenderTarget* target = Find(HandleBase(Handle.index, Handle.generation)))
		{
			target->Destroy();
		}

		Free(HandleBase(Handle.index, Handle.generation));
	}

	bool VulkanRenderTargetObjPool::CheckRenderTargetValid(const RenderTargetHandle& Handle) const
	{
		return CheckValid(HandleBase(Handle.index, Handle.generation));
	}

	bool VulkanRenderTargetObjPool::CheckHasRenderTarget() const
	{
		for (const ObjectPtrInfo& info : m_ptrSlots)
		{
			if (info.isAlive)
			{
				return true;
			}
		}

		return false;
	}

	VulkanRenderTarget* VulkanRenderTargetObjPool::GetRenderTarget(const RenderTargetHandle& Handle)
	{
		if (!Handle.IsValid())
		{
			return nullptr;
		}

		if (VulkanRenderTarget* renderTarget = Find(HandleBase(Handle.index, Handle.generation)))
		{
			return renderTarget;
		}

		return nullptr;
	}

	RhiExtent2D VulkanRenderTargetObjPool::GetRenderTargetExtent(const RenderTargetHandle& Handle)
	{
		if (!Handle.IsValid()) return RhiExtent2D();

		if (VulkanRenderTarget* renderTarget = Find(HandleBase(Handle.index, Handle.generation)))
		{
			return renderTarget->GetRenderTargetExtent();
		}

		return RhiExtent2D();
	}

	bool VulkanRenderTargetObjPool::RecreateRenderTarget(const RenderTargetHandle& Handle, const RenderTargetDesc& Desc)
	{
		if (!Handle.IsValid())
		{
			SUZZA_LOG_ERROR("句柄不合法, 销毁失败!");
			return false;
		}

		if (VulkanRenderTarget* renderTarget = Find(HandleBase(Handle.index, Handle.generation)))
		{
			return renderTarget->Recreate(Desc);
		}

		SUZZA_LOG_ERROR("目标句柄对应的对象不存在, 重建失败!");
		return false;
	}

	bool VulkanRenderTargetObjPool::ResizeRenderTarget(const RenderTargetHandle& Handle, const RhiExtent2D& Extent, IUIVulkanImpl* UIVulkanImpl, VkSampler Sampler)
	{
		if (!Handle.IsValid())
		{
			SUZZA_LOG_ERROR("句柄不合法, 销毁失败!");
			return false;
		}

		if (VulkanRenderTarget* renderTarget = Find(HandleBase(Handle.index, Handle.generation)))
		{
			/* 清除旧纹理 */
			if (UIVulkanImpl && renderTarget->GetUIDescriptorSet() != VK_NULL_HANDLE)
			{
				UIVulkanImpl->RemoveTexture(renderTarget->GetUIDescriptorSet());
				renderTarget->SetUIDescriptorSet(VK_NULL_HANDLE);
			}

			RhiExtent2D targetExtent = renderTarget->GetRenderTargetExtent();
			if (targetExtent == Extent) return true;

			if (!renderTarget->Resize(Extent))
				return false;

			/* 重建新纹理 */
			if (UIVulkanImpl)
			{
				VkDescriptorSet descriptorSet = UIVulkanImpl->AddTexture(
					Sampler,
					renderTarget->GetColorImageView(),
					VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
				);
				renderTarget->SetUIDescriptorSet(descriptorSet);
			}
		}

		return false;
	}

	bool VulkanRenderTargetObjPool::ResizeRenderTarget(const RhiExtent2D& Extent, IUIVulkanImpl* UIVulkanImpl, VkSampler Sampler)
	{
		for (ObjectPtrInfo& info : m_ptrSlots)
		{
			/* 1. 判断渲染目标是否存在 */
			if (!info.isAlive || !info.ptr) continue;

			/* 2. 判断渲染目标大小是否和参数大小相等 */
			RhiExtent2D targetExtent = info.ptr->GetRenderTargetExtent();
			if (targetExtent == Extent) continue;

			/* 3. 目标纹理重建 */
			/* 清除旧纹理 */
			if (UIVulkanImpl && info.ptr->GetUIDescriptorSet() != VK_NULL_HANDLE)
			{
				UIVulkanImpl->RemoveTexture(info.ptr->GetUIDescriptorSet());
				info.ptr->SetUIDescriptorSet(VK_NULL_HANDLE);
			}

			if (!info.ptr->Resize(Extent))
			{
				return false;
			}

			/* 重建新纹理 */
			if(UIVulkanImpl)
			{
				VkDescriptorSet descriptorSet = UIVulkanImpl->AddTexture(
					Sampler,
					info.ptr->GetColorImageView(),
					VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
				);
				info.ptr->SetUIDescriptorSet(descriptorSet);
			}
		}

		return true;
	}



	VulkanRenderDevice::~VulkanRenderDevice()
	{
		/* 显式保证每帧上下文早于资源管理器销毁 */
		m_frameContext.reset();

		if (m_vulkanResourceManager)
		{
			m_vulkanResourceManager->Destroy();
		}
		m_vulkanResourceManager.reset();
	}

	bool VulkanRenderDevice::Init(const RenderDeviceDesc& Desc, IUIVulkanImpl* UIVulkanImpl)
	{
		if (Desc.enumBackend != ERenderBackend::VULKAN)
		{
			SUZZA_LOG_ERROR("VulkanRenderDevice 收到非后端请求!");
			return false;
		}

		if (!Desc.windowHandle)
		{
			SUZZA_LOG_ERROR("窗口句柄为空!");
			return false;
		}

		m_vulkanResourceManager = UniquePtr<VulkanResourceManager>(new VulkanResourceManager());
		if (!m_vulkanResourceManager->InitVulkan(static_cast<GLFWwindow*>(Desc.windowHandle)))
		{
			SUZZA_LOG_ERROR("Vulkan初始化失败!");
			return false;
		}

		/* 走原初始化路径 */
		VulkanBackendContext context = CreateVulkanBackendContext();
		if (context.swapchain == VK_NULL_HANDLE)
			return false;

		m_backendInfo = CreateRenderBackendInfo(context);

		/* 缓存渲染后端原信息 */
		m_backendContext = context;

		/* 初始化构建设备上下文 */
		m_deviceContext.device = context.device;
		m_deviceContext.physicalDevice = context.physicalDevice;
		m_deviceContext.graphicsQueue = context.graphicsQueue;
		m_deviceContext.graphicsFamilyIndex = context.graphicsQueueFamily;

		/* 初始化UI的Vulkan专属实现 */
		m_uiVulkanImpl = UIVulkanImpl;

		/* 初始化每帧上下文 */
		m_frameContext = UniquePtr<FrameContext>(new FrameContext(
			m_vulkanResourceManager->GetDevice(),
			m_vulkanResourceManager->GetSwapChain(),
			m_vulkanResourceManager->GetCommandContext(),
			m_vulkanResourceManager->GetSyncObject()));

		return true;
	}

	RhiExtent2D VulkanRenderDevice::GetSwapChainExtent() const
	{
		VkExtent2D extent = m_vulkanResourceManager->GetSwapChain()->GetSwapChainExtent();
		return { extent.width,extent.height };
	}

	ERhiFormat VulkanRenderDevice::GetSwapChainFormat() const
	{
		return m_backendInfo.swapChainFormat;
	}

	ERhiFormat VulkanRenderDevice::GetDepthImageFormat() const
	{
		return m_backendInfo.depthImageFormat;
	}

	void VulkanRenderDevice::OnWindowResized(uint32 Width, uint32 Height)
	{
		if (m_vulkanResourceManager)
		{
			if (SwapChain* swapChain = m_vulkanResourceManager->GetSwapChain())
			{
				swapChain->EnableBufferResized();
			}
		}

		ReSetSwapChainExtent({ Width,Height });
	}

	void VulkanRenderDevice::ReSetSwapChainExtent(const RhiExtent2D& Extent)
	{
		m_backendInfo.swapChainExtent = Extent;
		m_backendContext.swapChainExtent = { Extent.Width,Extent.Height };
	}

	void VulkanRenderDevice::BeginRecordCommandBuffer(void* CommandBuffer)
	{
		VkCommandBufferBeginInfo commandBegin{};
		commandBegin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		commandBegin.flags = 0;
		commandBegin.pInheritanceInfo = nullptr;

		if (vkBeginCommandBuffer(static_cast<VkCommandBuffer>(CommandBuffer), &commandBegin) != VK_SUCCESS)
		{
			SUZZA_LOG_ERROR("开始记录命令缓冲区失败!");
		}
	}

	void VulkanRenderDevice::RecordPassCommandBuffer(
		void* CommandBuffer,
		const RenderTargetInfo& RenderInfo,
		const ViewportConfig& Viewport,
		const Vector<uint64>& DescriptorSets,
		const Vector<DrawStageDesc>& Stages,
		const ClearValue& ClearValue,
		bool bDrawUI)
	{
		VkCommandBuffer commandBuffer = static_cast<VkCommandBuffer>(CommandBuffer);

		/* 转换清除值 (背景颜色等) */
		Vector<VkClearValue> clearValues = CreateClearValue(ClearValue);
		/* 配置渲染通道信息 */
		VkRenderPassBeginInfo renderPassBegin = CreateBeginRenderPass(RenderInfo, clearValues);
		/* 将命令缓冲区和渲染通道绑定 */
		vkCmdBeginRenderPass(commandBuffer, &renderPassBegin, VK_SUBPASS_CONTENTS_INLINE);

		ViewportConfigInfo viewportConfig = CreateViewportConfig(Viewport);
		/* 设置图形视口和裁剪矩形区域 */
		vkCmdSetViewport(commandBuffer, 0, 1, &viewportConfig.viewport);
		vkCmdSetScissor(commandBuffer, 0, 1, &viewportConfig.scissor);

		/* 将描述符集转换回Vulkan句柄 */
		Vector<VkDescriptorSet> descriptors(DescriptorSets.size());
		memcpy(descriptors.data(), DescriptorSets.data(), static_cast<usize>(sizeof(uint64) * DescriptorSets.size()));

		for (const DrawStageDesc& desc : Stages)
		{
			if (!desc.pipeline || !desc.pipelineLayout)
			{
				SUZZA_LOG_ERROR("当前DrawStage图形管线或管线布局不存在, 无法绘制命令缓冲区!");
				continue;
			}

			/* 绑定图形管线 */
			vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, static_cast<VkPipeline>(desc.pipeline));

			VkPipelineLayout layout = static_cast<VkPipelineLayout>(desc.pipelineLayout);
			/* 绑定描述符集合, 并从映射内存读取数据 */
			/* 绑定摄像机描述符和Bindless描述符 */
			vkCmdBindDescriptorSets(commandBuffer,
				VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0,
				static_cast<uint32>(descriptors.size()), descriptors.data(),
				0, nullptr
			);

			if (desc.pipelinePushConstant)
			{
				vkCmdPushConstants(commandBuffer, layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, desc.constantSize, desc.pipelinePushConstant);
			}

			if (desc.drawListCount == 0)
			{
				//SUZZA_LOG_ERROR("当前DrawList实例记录为零, 无法绘制!");
				vkCmdDraw(commandBuffer, 3, 1, 0, 0);
				continue;
			}

			for (const auto& [meshHandle, constants] : desc.drawList)
			{
				VulkanMesh* vkMesh = m_meshObjPool.GetTargetMesh(meshHandle);
				if (!vkMesh)
				{
					SUZZA_LOG_ERROR("当前meshHandle句柄不合法, 无法找到对应Mesh!");
					continue;
				}

				/* 绑定顶点缓冲 */
				VkDeviceSize offset = 0;											// 定义读取顶点数据的字节偏移量
				vkCmdBindVertexBuffers(commandBuffer, 0, 1, &vkMesh->vertexBuffer, &offset);
				vkCmdBindIndexBuffer(commandBuffer, vkMesh->indexBuffer, 0, VK_INDEX_TYPE_UINT32);

				if (constants.empty())
				{
					vkCmdDrawIndexed(commandBuffer, vkMesh->indexCount, 1, 0, 0, 0);
					continue;
				}

				for (const auto& constant : constants)
				{
					vkCmdPushConstants(commandBuffer, layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(ModelConstant), &constant);

					/* 发出绘制命令 */
					/* 告诉Vulkan使用索引缓冲区 */
					vkCmdDrawIndexed(commandBuffer, vkMesh->indexCount, 1, 0, 0, 0);
				}
			}
		}

		/* 广播执行命令缓冲区委托 */
		if (bDrawUI)
		{
			m_commandBufferDelegate.Execute(CommandBuffer);
		}

		/* 结束渲染通道 */
		vkCmdEndRenderPass(commandBuffer);
	}

	void VulkanRenderDevice::EndRecordCommandBuffer(void* CommandBuffer)
	{
		/* 结束记录命令缓冲区 */
		if (vkEndCommandBuffer(static_cast<VkCommandBuffer>(CommandBuffer)) != VK_SUCCESS)
		{
			SUZZA_LOG_ERROR("结束记录命令缓冲区失败!");
		}
	}

	void VulkanRenderDevice::SetSceneViewportExtent(const RhiExtent2D& Extent)
	{
		/* 保证纹理大小 <= 交换链大小 */
		RhiExtent2D finalExtent{};
		finalExtent.Width = std::min(Extent.Width, m_backendInfo.swapChainExtent.Width);
		finalExtent.Height = std::min(Extent.Height, m_backendInfo.swapChainExtent.Height);

		m_renderTargetPool.ResizeRenderTarget(finalExtent, m_uiVulkanImpl, m_backendContext.sampler);
	}

	bool VulkanRenderDevice::HasSceneViewportTarget() const
	{
		return m_renderTargetPool.CheckHasRenderTarget();
	}

	RenderTargetHandle VulkanRenderDevice::CreateRenderTarget(const RenderTargetDesc& Desc)
	{
		/* 保证纹理大小 <= 交换链大小 */
		RenderTargetDesc desc = Desc;
		desc.extent.Width = std::min(Desc.extent.Width, m_backendInfo.swapChainExtent.Width);
		desc.extent.Height = std::min(Desc.extent.Height, m_backendInfo.swapChainExtent.Height);

		/* 创建渲染目标 */
		RenderTargetHandle handle = m_renderTargetPool.CreateRenderTarget(
			m_deviceContext,
			desc,
			m_backendContext.sceneViewportRenderPass,
			reinterpret_cast<VkCommandPool>(m_backendInfo.commandPool)
		);

		VulkanRenderTarget* renderTarget = m_renderTargetPool.GetRenderTarget(handle);
		if (!renderTarget)
			return RenderTargetHandle();

		/* 注册纹理 */
		if (m_uiVulkanImpl && desc.bRegisterUI)
		{
			VkDescriptorSet descriptorSet = m_uiVulkanImpl->AddTexture(
				m_backendContext.sampler,
				renderTarget->GetColorImageView(),
				VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
			);
			renderTarget->SetUIDescriptorSet(descriptorSet);
		}

		return handle;
	}

	void VulkanRenderDevice::DestroyRenderTarget(const RenderTargetHandle& Handle)
	{
		VulkanRenderTarget* renderTarget = m_renderTargetPool.GetRenderTarget(Handle);
		if (!renderTarget)
			return;

		if (m_uiVulkanImpl)
		{
			m_uiVulkanImpl->RemoveTexture(renderTarget->GetUIDescriptorSet());
		}

		m_renderTargetPool.DestroyRenderTarget(Handle);
	}

	bool VulkanRenderDevice::ResizeRenderTarget(const RenderTargetHandle& Handle, const RhiExtent2D& Extent)
	{
		/* 1. 判断渲染目标是否存在 */
		VulkanRenderTarget* renderTarget = m_renderTargetPool.GetRenderTarget(Handle);
		if (!renderTarget) return false;

		/* 2. 判断渲染目标大小是否相同 */
		if (renderTarget->GetRenderTargetExtent() == Extent) return true;

		vkDeviceWaitIdle(renderTarget->GetDeviceContext().device);

		/* 3. 进行渲染目标重建 */
		if (!m_renderTargetPool.ResizeRenderTarget(Handle, Extent, m_uiVulkanImpl, m_backendContext.sampler)) return false;

		return true;
	}

	bool VulkanRenderDevice::RenderTargetValid(const RenderTargetHandle& Handle)
	{
		return m_renderTargetPool.CheckRenderTargetValid(Handle);
	}

	float VulkanRenderDevice::GetRenderTargetAspect(const RenderTargetHandle& Handle)
	{
		RhiExtent2D renderExtent = m_renderTargetPool.GetRenderTargetExtent(Handle);

		return renderExtent.Height != 0 ?
			static_cast<float>(renderExtent.Width) / static_cast<float>(renderExtent.Height) : 0.0f;
	}

	RhiExtent2D VulkanRenderDevice::GetRenderTargetExtent(const RenderTargetHandle& Handle)
	{
		return m_renderTargetPool.GetRenderTargetExtent(Handle);
	}

	UITextureId VulkanRenderDevice::GetRenderTargetTextureId(const RenderTargetHandle& Handle)
	{
		if (VulkanRenderTarget* renderTarget = m_renderTargetPool.GetRenderTarget(Handle))
		{
			return reinterpret_cast<UITextureId>(renderTarget->GetUIDescriptorSet());
		}

		return INVALID_TEXTURE_ID;
	}

	RenderTargetInfo VulkanRenderDevice::GetRenderTargetInfo(const RenderTargetHandle& Handle)
	{
		if (VulkanRenderTarget* renderTarget = m_renderTargetPool.GetRenderTarget(Handle))
		{
			return renderTarget->GetRenderTargetInfo();
		}

		return RenderTargetInfo();
	}

	RhiMeshHandle VulkanRenderDevice::CreateMesh(const MeshDesc& Desc)
	{
		VulkanMesh* vkMesh = new VulkanMesh();
		VkDeviceSize size = static_cast<uint64>(Desc.vertexStride * Desc.vertexCount);
		CreateVertexBuffer(Desc.vertexData, size, vkMesh->vertexBuffer, vkMesh->vertexBufferMemory);
		CreateIndexBuffer(Desc.indexData, Desc.indexCount, vkMesh->indexBuffer, vkMesh->indexBufferMemory);

		vkMesh->indexCount = Desc.indexCount;

		return m_meshObjPool.CreateMesh(vkMesh);
	}

	void VulkanRenderDevice::DestroyMesh(const RhiMeshHandle& Handle)
	{
		VulkanMesh* vkMesh = m_meshObjPool.GetTargetMesh(Handle);
		if (!vkMesh)
			return;

		/* 销毁mesh内的Vulkan句柄资源 */
		vkMesh->Destroy(m_backendContext.device);

		/* 释放mesh内存 */
		m_meshObjPool.DestroyMesh(Handle);
	}

	RhiTextureHandle VulkanRenderDevice::CreateTexture(const TextureDesc& Desc)
	{
		if (!Desc.IsValid())
		{
			SUZZA_LOG_ERROR("纹理信息不合法, 无法创建!");
			return RhiTextureHandle();
		}

		VulkanTexture* texture = new VulkanTexture();

		VkFormat textureFormat = VulkanRenderTarget::ConvertRhiToVulkanFormat(Desc.format);
		VkDeviceSize imageSize = static_cast<uint64>(Desc.width * Desc.height * 4);

		/* 创建暂存缓冲区, 用于临时存储 */
		VkBuffer stagingBuffer{};
		VkDeviceMemory stagingMemory{};

		m_vulkanResourceManager->GetBufferContext()->CreateBuffer(
			imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingMemory
		);

		/* 将显存拷贝到CPU可读取的内存中 */
		void* imageData;
		vkMapMemory(m_backendContext.device, stagingMemory, 0, imageSize, 0, &imageData);
		memcpy(imageData, Desc.imagePixels, static_cast<size_t>(imageSize));
		vkUnmapMemory(m_backendContext.device, stagingMemory);

		VulkanFunctionLibrary::CreateImage(
			m_backendContext.physicalDevice,
			m_backendContext.device,
			Desc.width, Desc.height,
			textureFormat,
			VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
			texture->textureImage, texture->textureMemory
		);

		m_vulkanResourceManager->GetCommandContext()->TransitionImageLayout(
			texture->textureImage, textureFormat, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
		);
		/* 复制缓冲区到图像 */
		m_vulkanResourceManager->GetCommandContext()->CopyBufferToImage(
			stagingBuffer, texture->textureImage, Desc.width, Desc.height
		);
		/* 转换图像格式以便于着色器访问 */
		m_vulkanResourceManager->GetCommandContext()->TransitionImageLayout(
			texture->textureImage, textureFormat, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		);

		/* 销毁临时缓冲区 */
		vkDestroyBuffer(m_backendContext.device, stagingBuffer, nullptr);
		vkFreeMemory(m_backendContext.device, stagingMemory, nullptr);

		texture->textureImageView = VulkanFunctionLibrary::CreateImageView(m_backendContext.device, texture->textureImage, textureFormat, VK_IMAGE_ASPECT_COLOR_BIT);

		return m_textureObjPool.CreateTexture(texture);
	}

	void VulkanRenderDevice::DestroyTexture(const RhiTextureHandle& Handle)
	{
		VulkanTexture* texture = m_textureObjPool.GetTargetTexture(Handle);
		if (!texture)
			return;

		/* 销毁texture内的Vulkan句柄资源 */
		texture->Destroy(m_backendContext.device);

		/* 释放texture内存 */
		m_textureObjPool.DestoryTexture(Handle);
	}

	void VulkanRenderDevice::UpdateTextureSlots(const RhiTextureHandle& Handle, uint32 SlotIndex)
	{
		VulkanTexture* texture = m_textureObjPool.GetTargetTexture(Handle);
		if (!texture)
			return;

		m_vulkanResourceManager->GetDescriptor()->UpdateBindlessDescriptor(
			texture->textureImageView, m_backendContext.sampler, SlotIndex
		);
	}

	bool VulkanRenderDevice::BeginFrame()
	{
		if (m_frameContext)
			return m_frameContext->BeginFrame();

		return false;
	}

	bool VulkanRenderDevice::SubmitFrame()
	{
		if (m_frameContext)
			return m_frameContext->SubmitFrame();

		return false;
	}

	bool VulkanRenderDevice::PresentFrame()
	{
		if (m_frameContext)
			return m_frameContext->PresentFrame();

		return false;
	}

	uint32 VulkanRenderDevice::GetFrameIndex()
	{
		return m_frameContext ? m_frameContext->GetFrameIndex() : 0;
	}

	uint32 VulkanRenderDevice::GetImageIndex()
	{
		return m_frameContext ? m_frameContext->GetImageIndex() : 0;
	}

	uint64 VulkanRenderDevice::GetCurrentCameraDescriptorSet()
	{
		return reinterpret_cast<uint64>(m_vulkanResourceManager->GetDescriptor()->GetCameraDescriptorSetElement(GetFrameIndex()));
	}

	uint64 VulkanRenderDevice::GetCurrentLightDescriptorSet()
	{
		return reinterpret_cast<uint64>(m_vulkanResourceManager->GetDescriptor()->GetLightDescriptorSetElement(GetFrameIndex()));
	}

	uint64 VulkanRenderDevice::GetBindlessDescriptorSets()
	{
		return reinterpret_cast<uint64>(m_vulkanResourceManager->GetDescriptor()->GetBindlessDescriptorSets());
	}

	void VulkanRenderDevice::UpdateCameraUniformBuffer(CameraViewportInfo& CameraInfo)
	{
		CameraInfo.projectionMatrix[1][1] *= -1.0f;
		/* 将摄像机数据传入映射内存 */
		memcpy(
			m_vulkanResourceManager->GetBufferContext()->GetCameraUniformBuffersMapped()[GetFrameIndex()],
			&CameraInfo,
			sizeof(CameraInfo)
		);
	}

	void VulkanRenderDevice::UpdateLightUniformBuffer(IlluminateArrayInfo& Illuminate)
	{
		/* 将光照数据传入映射内存 */
		memcpy(
			m_vulkanResourceManager->GetBufferContext()->GetLightUniformBuffersMapped()[GetFrameIndex()],
			&Illuminate,
			sizeof(Illuminate)
		);
	}

	void* VulkanRenderDevice::GetCurrentFrameBuffer()
	{
		return m_vulkanResourceManager->GetSwapChain()->GetFrameBuffer(GetImageIndex()).GetFrameBuffer();
	}

	void* VulkanRenderDevice::GetCurrentCommandBuffer()
	{
		return m_vulkanResourceManager->GetCommandContext()->GetCommandBuffer()[GetFrameIndex()];
	}

	void VulkanRenderDevice::WaitGPU()
	{
		vkDeviceWaitIdle(m_deviceContext.device);
	}

	VulkanBackendContext VulkanRenderDevice::CreateVulkanBackendContext()
	{
		VulkanBackendContext context{};
		context.instance = m_vulkanResourceManager->GetVulkanInstance()->GetVulkanInstance();

		/* 设备初始化 */
		const DeviceContext& device = m_vulkanResourceManager->GetDeviceContext();
		context.physicalDevice = device.physicalDevice;
		context.device = device.device;
		context.graphicsQueue = device.graphicsQueue;
		context.graphicsQueueFamily = device.graphicsFamilyIndex;

		context.commandPool = m_vulkanResourceManager->GetCommandContext()->GetCommandPool();

		context.apiVersion = m_vulkanResourceManager->API_VERSION;
		context.imageCount = MAX_FRAMES_IN_FLIGHT;
		context.frameCount = MAX_FRAMES_IN_FLIGHT;

		/* 交换链信息初始化 */
		SwapChain* swapChain = m_vulkanResourceManager->GetSwapChain();
		context.swapchain = swapChain->GetSwapChain();
		context.swapChainExtent = swapChain->GetSwapChainExtent();
		context.swapChainFormat = swapChain->GetSwapChainFormat();
		context.depthFormat = swapChain->GetDepthImageFormat();

		/* 设置主渲染通道 */
		context.mainRenderPass = m_vulkanResourceManager->GetDefaultRenderPass()->GetRenderPass();
		context.sampler = m_vulkanResourceManager->GetTextureSampler()->GetTextureSampler();

		/* 设置场景视口通道 */
		context.sceneViewportRenderPass = m_vulkanResourceManager->GetSceneViewportRenderPass()->GetRenderPass();

		/* 设置纹理插槽描述符集 */
		context.bindlessDescriptorSet = m_vulkanResourceManager->GetDescriptor()->GetBindlessDescriptorSets();

		/* 设置渲染管线布局和渲染管线 */
		context.defaultPipelineLayout = m_vulkanResourceManager->GetPipelineLayout("DefaultScenePipelineLayout")->GetPipelineLayout();
		context.defaultPipeline = m_vulkanResourceManager->GetDefaultPipeline()->GetGraphicsPipeline();
		context.gridPipeline = m_vulkanResourceManager->GetGridPipeline()->GetGraphicsPipeline();
		context.sceneViewportPipeline = m_vulkanResourceManager->GetSceneViewportPipeline()->GetGraphicsPipeline();
		context.sceneViewportGridPipeline = m_vulkanResourceManager->GetSceneViewportGridPipeline()->GetGraphicsPipeline();

		return context;
	}

	RenderBackendInfo VulkanRenderDevice::CreateRenderBackendInfo(const VulkanBackendContext& Context)
	{
		RenderBackendInfo backendInfo{};

		/* 设置交换链信息 */
		backendInfo.swapChainExtent = { Context.swapChainExtent.width,Context.swapChainExtent.height };
		backendInfo.swapChainFormat = VulkanRenderTarget::ConvertVulkanToRhiFormat(Context.swapChainFormat);
		backendInfo.depthImageFormat = VulkanRenderTarget::ConvertVulkanToRhiFormat(Context.depthFormat);

		/* 设置Vulkan后端信息 */
		backendInfo.backendName = "vulkan";
		backendInfo.instance = Context.instance;

		backendInfo.physicalDevice = Context.physicalDevice;
		backendInfo.device = Context.device;
		backendInfo.graphicsFamilyIndex = Context.graphicsQueueFamily;
		backendInfo.graphicsQueue = Context.graphicsQueue;

		backendInfo.mainRenderPass = Context.mainRenderPass;
		backendInfo.commandPool = Context.commandPool;
		backendInfo.apiVersion = Context.apiVersion;

		backendInfo.imageCount = Context.imageCount;

		backendInfo.bDynamicRendering = false;

		/* 填入不透明管线 */
		backendInfo.defaultPipelineLayout = Context.defaultPipelineLayout;
		backendInfo.defaultPipeline = Context.defaultPipeline;
		backendInfo.gridPipeline = Context.gridPipeline;
		backendInfo.sceneViewportPipeline = Context.sceneViewportPipeline;
		backendInfo.sceneViewportGridPipeline = Context.sceneViewportGridPipeline;

		return backendInfo;
	}

	void VulkanRenderDevice::CreateVertexBuffer(const void* Vertices, VkDeviceSize DataSize, VkBuffer& VertexBuffer, VkDeviceMemory& VertexMemory)
	{
		if (m_backendContext.commandPool == VK_NULL_HANDLE)
		{
			SUZZA_LOG_ERROR("命令池不合法, 创建顶点缓冲区失败!");
			return;
		}

		/* 1. 创建主机可见的缓冲作为临时缓冲 */
		VkBuffer stageBuffer = {};
		VkDeviceMemory stageMemory = {};
		m_vulkanResourceManager->GetBufferContext()->CreateBuffer(
			DataSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stageBuffer, stageMemory
		);

		/* 将缓冲内存映射到CPU可访问的内存 */
		void* data;
		vkMapMemory(m_deviceContext.device, stageMemory, 0, DataSize, 0, &data);
		/* 拷贝数据到映射的内存 */
		memcpy(data, Vertices, static_cast<usize>(DataSize));
		vkUnmapMemory(m_deviceContext.device, stageMemory);

		/* 2. 创建设备本地内存的缓冲区(内存类型最佳CPU无法直接访问) */
		m_vulkanResourceManager->GetBufferContext()->CreateBuffer(
			DataSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, VertexBuffer, VertexMemory
		);

		/* 3. 复制临时缓冲区的数据到顶点缓冲区 */
		m_vulkanResourceManager->GetCommandContext()->CopyBuffer(stageBuffer, VertexBuffer, DataSize);

		/* 4. 销毁旧的临时缓冲区 */
		vkDestroyBuffer(m_deviceContext.device, stageBuffer, nullptr);
		vkFreeMemory(m_deviceContext.device, stageMemory, nullptr);
	}

	void VulkanRenderDevice::CreateIndexBuffer(const uint32* Indices, usize IndexNum, VkBuffer& IndexBuffer, VkDeviceMemory& IndexMemory)
	{
		if (m_backendContext.commandPool == VK_NULL_HANDLE)
		{
			SUZZA_LOG_ERROR("命令池不合法, 创建索引缓冲区失败!");
			return;
		}

		VkDeviceSize dataSize = sizeof(uint32) * IndexNum;

		/* 1. 创建临时缓冲区 */
		VkBuffer stageBuffer = {};
		VkDeviceMemory stageMemory = {};

		m_vulkanResourceManager->GetBufferContext()->CreateBuffer(
			dataSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stageBuffer, stageMemory
		);

		/* 将缓冲内存映射到CPU可访问的内存 */
		void* data;
		vkMapMemory(m_deviceContext.device, stageMemory, 0, dataSize, 0, &data);
		memcpy(data, Indices, static_cast<usize>(dataSize));
		vkUnmapMemory(m_deviceContext.device, stageMemory);

		/* 2. 创建索引缓冲区 */
		m_vulkanResourceManager->GetBufferContext()->CreateBuffer(
			dataSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, IndexBuffer, IndexMemory
		);

		/* 3. 复制临时缓冲区到索引缓冲区 */
		m_vulkanResourceManager->GetCommandContext()->CopyBuffer(
			stageBuffer, IndexBuffer, dataSize
		);

		/* 4. 销毁旧的临时缓冲区 */
		vkDestroyBuffer(m_deviceContext.device, stageBuffer, nullptr);
		vkFreeMemory(m_deviceContext.device, stageMemory, nullptr);
	}

	Vector<VkClearValue> VulkanRenderDevice::CreateClearValue(const ClearValue& ClearValue)
	{
		Vector<VkClearValue> clearValues(2);
		clearValues[0].color = { ClearValue.color.r,ClearValue.color.g,ClearValue.color.b,ClearValue.color.a };
		clearValues[1].depthStencil = { ClearValue.depth,ClearValue.stencil };
		
		return clearValues;
	}

	VkRenderPassBeginInfo VulkanRenderDevice::CreateBeginRenderPass(const RenderTargetInfo& RenderConfig, const Vector<VkClearValue>& ClearValues)
	{
		/* 配置渲染通道信息 */
		VkRenderPassBeginInfo renderPassInfo{};
		renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		renderPassInfo.renderPass = static_cast<VkRenderPass>(RenderConfig.renderPass);
		renderPassInfo.framebuffer = static_cast<VkFramebuffer>(RenderConfig.framebuffer);

		renderPassInfo.renderArea.offset = { RenderConfig.offset.x,RenderConfig.offset.y };					// 定义加载原点 (加载矩形左上角)
		renderPassInfo.renderArea.extent = { RenderConfig.extent.Width,RenderConfig.extent.Height };

		/* 配置背景颜色 */
		renderPassInfo.clearValueCount = static_cast<uint32>(ClearValues.size());
		renderPassInfo.pClearValues = ClearValues.data();

		return renderPassInfo;
	}

	ViewportConfigInfo VulkanRenderDevice::CreateViewportConfig(const ViewportConfig& Viewport)
	{
		ViewportConfigInfo viewport{};
		/* 配置视口信息, 定义管线坐标映射到图像的输出坐标 */
		viewport.viewport.x = static_cast<float>(Viewport.viewport.offset.x);
		viewport.viewport.y = static_cast<float>(Viewport.viewport.offset.y);
		/* 定义视口宽度和高度 */
		viewport.viewport.width = static_cast<float>(Viewport.viewport.extent.Width);
		viewport.viewport.height = static_cast<float>(Viewport.viewport.extent.Height);
		viewport.viewport.minDepth = Viewport.viewportMinDepth;
		viewport.viewport.maxDepth = Viewport.viewportMaxDepth;

		/* 定义裁剪矩形, 在窗口裁剪出extent大小 */
		viewport.scissor.offset = { Viewport.scissor.offset.x,Viewport.scissor.offset.y };
		viewport.scissor.extent = { Viewport.scissor.extent.Width,Viewport.scissor.extent.Height };

		return viewport;
	}
}