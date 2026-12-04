#include "VulkanRenderDevice.h"
#include "functionLibrary/VulkanFunctionLibrary.h"
#include "macros/VkMacro.h"

#include "debug/SuzzaLog.h"

namespace suz
{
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



	bool VulkanRenderDevice::Init(const VulkanBackendContext& Context, IUIVulkanImpl* UIVulkanImpl)
	{
		if (Context.swapchain == VK_NULL_HANDLE)
			return false;

		/* 设置交换链信息 */
		m_backendInfo.swapChainExtent = { Context.swapChainExtent.width,Context.swapChainExtent.height };
		m_backendInfo.swapChainFormat = VulkanRenderTarget::ConvertVulkanToRhiFormat(Context.swapChainFormat);
		m_backendInfo.depthImageFormat = VulkanRenderTarget::ConvertVulkanToRhiFormat(Context.depthFormat);

		/* 设置Vulkan后端信息 */
		m_backendInfo.backendName = "vulkan";
		m_backendInfo.instance = Context.instance;

		m_backendInfo.physicalDevice = Context.physicalDevice;
		m_backendInfo.device = Context.device;
		m_backendInfo.graphicsQueue = Context.graphicsQueue;

		m_backendInfo.mainRenderPass = Context.mainRenderPass;
		m_backendInfo.commandPool = Context.commandPool;
		m_backendInfo.apiVersion = Context.apiVersion;

		m_backendInfo.imageCount = Context.imageCount;

		m_backendInfo.bDynamicRendering = false;

		m_backendContext = Context;

		/* 初始化构建设备上下文 */
		m_deviceContext.device = Context.device;
		m_deviceContext.physicalDevice = Context.physicalDevice;
		m_deviceContext.graphicsQueue = Context.graphicsQueue;
		m_deviceContext.graphicsFamilyIndex = Context.graphicsQueueFamily;

#ifdef EDITOR
		/* 初始化UI的Vulkan专属实现 */
		m_uiVulkanImpl = UIVulkanImpl;
#endif

		return true;
	}

	RhiExtent2D VulkanRenderDevice::GetSwapChainExtent() const
	{
		return m_backendInfo.swapChainExtent;
	}

	ERhiFormat VulkanRenderDevice::GetSwapChainFormat() const
	{
		return m_backendInfo.swapChainFormat;
	}

	ERhiFormat VulkanRenderDevice::GetDepthImageFormat() const
	{
		return m_backendInfo.depthImageFormat;
	}

	void VulkanRenderDevice::ReSetSwapChainExtent(const RhiExtent2D& Extent)
	{
		m_backendInfo.swapChainExtent = Extent;
		m_backendContext.swapChainExtent = { Extent.Width,Extent.Height };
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

	void VulkanRenderDevice::WaitGPU()
	{
		vkDeviceWaitIdle(m_deviceContext.device);
	}
}