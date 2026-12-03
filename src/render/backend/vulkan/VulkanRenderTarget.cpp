#include "VulkanRenderTarget.h"
#include "vulkaninitialize/FrameBuffer.h"
#include "vulkaninitialize/functionLibrary/VulkanFunctionLibrary.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	VulkanRenderTarget::~VulkanRenderTarget()
	{
		Destroy();
	}

	bool VulkanRenderTarget::Init(
		const DeviceContext& Context,
		const RenderTargetDesc& Desc,
		VkRenderPass RenderPass,
		VkCommandPool CommandPool
	)
	{
		m_deviceContext = Context;
		m_renderPass = RenderPass;

		return CreateRenderTarget(Desc);
	}

	bool VulkanRenderTarget::Recreate(const RenderTargetDesc& Desc)
	{
		/* 上一帧GPU仍然在采样/绘制 等待设备完成再重建 */
		if (m_deviceContext.DeviceValid())
			vkDeviceWaitIdle(m_deviceContext.device);

		Destroy();

		return CreateRenderTarget(Desc);
	}

	bool VulkanRenderTarget::Resize(const RhiExtent2D& Extent)
	{
		if (m_renderDesc.extent == Extent)
			return true;

		RenderTargetDesc newDesc = m_renderDesc;
		m_renderDesc.extent = Extent;

		return Recreate(newDesc);
	}

	void VulkanRenderTarget::Destroy()
	{
		if (!m_deviceContext.DeviceValid())
		{
			SUZZA_LOG_ERROR("销毁失败, 逻辑设备device不合法!");
			return;
		}

		/* 1. 销毁帧缓冲 */
		if (m_frameBuffer != VK_NULL_HANDLE)
		{
			vkDestroyFramebuffer(m_deviceContext.device, m_frameBuffer, nullptr);
			m_frameBuffer = VK_NULL_HANDLE;
		}

		/* 2. 销毁深度图像资源 */
		if (m_depthImageView != VK_NULL_HANDLE)
		{
			vkDestroyImageView(m_deviceContext.device, m_depthImageView, nullptr);
			m_depthImageView = VK_NULL_HANDLE;
		}
		if (m_depthMemory != VK_NULL_HANDLE)
		{
			vkFreeMemory(m_deviceContext.device, m_depthMemory, nullptr);
			m_depthMemory = VK_NULL_HANDLE;
		}
		if (m_depthImage != VK_NULL_HANDLE)
		{
			vkDestroyImage(m_deviceContext.device, m_depthImage, nullptr);
			m_depthImage = VK_NULL_HANDLE;
		}

		/* 3. 销毁图像视图 */
		if (m_colorImageView != VK_NULL_HANDLE)
		{
			vkDestroyImageView(m_deviceContext.device, m_colorImageView, nullptr);
			m_colorImageView = VK_NULL_HANDLE;
		}
		if (m_colorMemory != VK_NULL_HANDLE)
		{
			vkFreeMemory(m_deviceContext.device, m_colorMemory, nullptr);
			m_colorMemory = VK_NULL_HANDLE;
		}
		if (m_colorImage != VK_NULL_HANDLE)
		{
			vkDestroyImage(m_deviceContext.device, m_colorImage, nullptr);
			m_colorImage = VK_NULL_HANDLE;
		}

		m_renderDesc = {};
		m_uiDescriptorSet = VK_NULL_HANDLE;
	}

	bool VulkanRenderTarget::CreateRenderTarget(const RenderTargetDesc& Desc)
	{
		VkFormat colorFormat = ConvertRhiToVulkanFormat(Desc.colorFormat);
		VkFormat depthFormat = ConvertRhiToVulkanFormat(Desc.depthFormat);

		/* -------------------- 创建颜色图像和视图 -------------------- */
		VulkanFunctionLibrary::CreateImage(
			m_deviceContext.physicalDevice,
			m_deviceContext.device,
			Desc.extent.Width, Desc.extent.Height,
			colorFormat,
			VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
			VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
			m_colorImage, m_colorMemory
		);

		m_colorImageView = VulkanFunctionLibrary::CreateImageView(
			m_deviceContext.device,
			m_colorImage,
			colorFormat,
			VK_IMAGE_ASPECT_COLOR_BIT
		);


		/* -------------------- 创建深度图像和视图 -------------------- */
		VulkanFunctionLibrary::CreateImage(
			m_deviceContext.physicalDevice,
			m_deviceContext.device,
			Desc.extent.Width, Desc.extent.Height,
			depthFormat,
			VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
			VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
			m_depthImage, m_depthMemory
		);

		m_depthImageView = VulkanFunctionLibrary::CreateImageView(
			m_deviceContext.device,
			m_depthImage,
			depthFormat,
			VK_IMAGE_ASPECT_DEPTH_BIT
		);

		/* 更新图像格式*/
		m_renderDesc = Desc;

		FrameBufferSpec spec(m_deviceContext, m_renderPass);
		spec.attachments = { m_colorImageView,m_depthImageView };
		spec.swapChainExtent = { Desc.extent.Width,Desc.extent.Height };

		VkFramebufferCreateInfo framebufferInfo = FrameBufferSpec::DefaultFrameBufferCreateInfo(spec);
		if (vkCreateFramebuffer(m_deviceContext.device, &framebufferInfo, nullptr, &m_frameBuffer) != VK_SUCCESS)
		{
			SUZZA_LOG_ERROR("创建帧缓冲失败!");
			return false;
		}

		return true;
	}

	RenderTargetInfo VulkanRenderTarget::GetRenderTargetInfo() const
	{
		RenderTargetInfo renderInfo{};
		renderInfo.renderPass = m_renderPass;
		renderInfo.framebuffer = m_frameBuffer;
		renderInfo.offset = m_renderDesc.offset;
		renderInfo.extent = m_renderDesc.extent;

		return renderInfo;
	}

	RhiExtent2D VulkanRenderTarget::GetRenderTargetExtent() const
	{
		return RhiExtent2D(m_renderDesc.extent);
	}
}