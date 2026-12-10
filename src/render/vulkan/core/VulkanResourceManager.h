#pragma once

#include "VulkanResourceBase.h"
#include "VulkanResourcePool.h"
#include "VulkanInstance.h"
#include "PhysicalDevice.h"
#include "Device.h"
#include "DescriptorSetLayout.h"
#include "Pipeline.h"
#include "SwapChain.h"
#include "RenderPass.h"
#include "CommandContext.h"
#include "BufferContext.h"
#include "FrameBuffer.h"
#include "SyncObject.h"
#include "Descriptor.h"
#include "TextureSampler.h"

#include "RenderPassCache.h"
#include "PipelineCache.h"

namespace suz
{
	class VulkanResourceManager : public VulkanResourceBase
	{
	public:
		VulkanResourceManager() = default;

		bool InitVulkan(GLFWwindow* Window);

		void Destroy();

		/* 请求的验证层列表 */
		const Vector<const char*> VALIDATION_LAYERS = { "VK_LAYER_KHRONOS_validation" };
		/* 需要支持的设备扩展 */
		const Vector<const char*> DEVICE_EXTENSIONS = {
			VK_KHR_SWAPCHAIN_EXTENSION_NAME,
			VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME
		};

		/* Vulkan API 版本 */
		const uint32 API_VERSION = VK_API_VERSION_1_2;

		/* 允许走缓存的资源 */
		RenderPass* GetDefaultRenderPass();
		RenderPass* GetSceneViewportRenderPass();
		Pipeline* GetDefaultPipeline();
		Pipeline* GetGridPipeline();
		Pipeline* GetSceneViewportPipeline();
		Pipeline* GetSceneViewportGridPipeline();

	private:
		VulkanResourceManager(const VulkanResourceManager&) = delete;
		VulkanResourceManager& operator=(const VulkanResourceManager&) = delete;

		UniquePtr<VulkanInstance> m_vulkanInstance = nullptr;
		UniquePtr<PhysicalDevice> m_physicalDevice = nullptr;
		UniquePtr<Device> m_device = nullptr;

		UniquePtr<RenderPassCache> m_renderPassCache = nullptr;							// 渲染通道缓存
		VulkanResourcePool<DescriptorSetLayout> m_descriptorLayouts = {};				// 描述符布局资源池
		VulkanResourcePool<PipelineLayout> m_pipelineLayouts = {};						// 管线布局资源池
		UniquePtr<PipelineCache> m_pipelineCaches = nullptr;							// 管线资源缓存

		UniquePtr<SwapChain> m_swapChain = nullptr;
		UniquePtr<CommandContext> m_commandContext = nullptr;
		UniquePtr<BufferContext> m_bufferContext = nullptr;
		UniquePtr<Descriptor> m_descriptor = nullptr;
		UniquePtr<SyncObject> m_syncObject = nullptr;
		UniquePtr<TextureSampler> m_textureSampler = nullptr;

		DeviceContext m_deviceContext = {};

		/* 缓存Vk格式, 在交换链创建好后初始化一次 */
		VkFormat m_swapChainFormat = VK_FORMAT_UNDEFINED;
		VkFormat m_depthFormat = VK_FORMAT_UNDEFINED;

	public:
		inline VulkanInstance* GetVulkanInstance() { return m_vulkanInstance.get(); }
		inline PhysicalDevice* GetPhysicalDevice() { return m_physicalDevice.get(); }
		inline Device* GetDevice() { return m_device.get(); }

		inline SwapChain* GetSwapChain() { return m_swapChain.get(); }
		inline Descriptor* GetDescriptor() { return m_descriptor.get(); }
		inline SyncObject* GetSyncObject() { return m_syncObject.get(); }

		inline VulkanResourcePool<DescriptorSetLayout>& GetDescriptorLayouts() { return m_descriptorLayouts; }
		inline VulkanResourcePool<PipelineLayout>& GetPipelineLayouts() { return m_pipelineLayouts; }

		inline DescriptorSetLayout* GetDescriptorLayout(const String& ResourceName) { return m_descriptorLayouts.GetResource(ResourceName); }
		inline PipelineLayout* GetPipelineLayout(const String& ResourceName) { return m_pipelineLayouts.GetResource(ResourceName); }

		inline CommandContext* GetCommandContext() { return m_commandContext.get(); }
		inline BufferContext* GetBufferContext() { return m_bufferContext.get(); }
		inline TextureSampler* GetTextureSampler() { return m_textureSampler.get(); }

		inline const DeviceContext& GetDeviceContext() const { return m_deviceContext; }
	};
}