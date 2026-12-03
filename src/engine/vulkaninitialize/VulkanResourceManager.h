#pragma once

#include "VulkanResourceBase.h"
#include "VulkanResourcePool.h"
#include "vulkaninitialize/VulkanInstance.h"
#include "vulkaninitialize/PhysicalDevice.h"
#include "vulkaninitialize/Device.h"
#include "vulkaninitialize/DescriptorSetLayout.h"
#include "vulkanInitialize/Pipeline.h"
#include "vulkanInitialize/SwapChain.h"
#include "vulkanInitialize/RenderPass.h"
#include "vulkaninitialize/CommandContext.h"
#include "vulkaninitialize/BufferContext.h"
#include "vulkaninitialize/FrameBuffer.h"
#include "vulkanInitialize/SyncObject.h"
#include "vulkanInitialize/Descriptor.h"
#include "vulkaninitialize/TextureSampler.h"

namespace suz
{
	class VulkanResourceManager : public VulkanResourceBase
	{
	public:
		VulkanResourceManager() = default;

		bool InitVulkan();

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

	private:
		VulkanResourceManager(const VulkanResourceManager&) = delete;
		VulkanResourceManager& operator=(const VulkanResourceManager&) = delete;

		UniquePtr<VulkanInstance> m_vulkanInstance = nullptr;
		UniquePtr<PhysicalDevice> m_physicalDevice = nullptr;
		UniquePtr<Device> m_device = nullptr;

		VulkanResourcePool<RenderPass> m_renderPasses = {};
		VulkanResourcePool<DescriptorSetLayout> m_descriptorLayouts = {};
		VulkanResourcePool<PipelineLayout> m_pipelineLayouts = {};
		VulkanResourcePool<Pipeline> m_pipelines = {};

		UniquePtr<SwapChain> m_swapChain = nullptr;
		UniquePtr<CommandContext> m_commandContext = nullptr;
		UniquePtr<BufferContext> m_bufferContext = nullptr;
		UniquePtr<Descriptor> m_descriptor = nullptr;
		UniquePtr<SyncObject> m_syncObject = nullptr;
		UniquePtr<TextureSampler> m_textureSampler = nullptr;

		DeviceContext m_deviceContext = {};

	public:
		inline VulkanInstance* GetVulkanInstance() { return m_vulkanInstance.get(); }
		inline PhysicalDevice* GetPhysicalDevice() { return m_physicalDevice.get(); }
		inline Device* GetDevice() { return m_device.get(); }

		inline SwapChain* GetSwapChain() { return m_swapChain.get(); }
		inline Descriptor* GetDescriptor() { return m_descriptor.get(); }
		inline SyncObject* GetSyncObject() { return m_syncObject.get(); }

		inline VulkanResourcePool<RenderPass>& GetRenderPasses() { return m_renderPasses; }
		inline VulkanResourcePool<DescriptorSetLayout>& GetDescriptorLayouts() { return m_descriptorLayouts; }
		inline VulkanResourcePool<PipelineLayout>& GetPipelineLayouts() { return m_pipelineLayouts; }
		inline VulkanResourcePool<Pipeline>& GetPipelines() { return m_pipelines; }

		inline RenderPass* GetRenderPass(const String& ResourceName) { return m_renderPasses.GetResource(ResourceName); }
		inline DescriptorSetLayout* GetDescriptorLayout(const String& ResourceName) { return m_descriptorLayouts.GetResource(ResourceName); }
		inline PipelineLayout* GetPipelineLayout(const String& ResourceName) { return m_pipelineLayouts.GetResource(ResourceName); }
		inline Pipeline* GetPipeline(const String& ResourceName) { return m_pipelines.GetResource(ResourceName); }

		inline CommandContext* GetCommandContext() { return m_commandContext.get(); }
		inline BufferContext* GetBufferContext() { return m_bufferContext.get(); }
		inline TextureSampler* GetTextureSampler() { return m_textureSampler.get(); }

		inline const DeviceContext& GetDeviceContext() const { return m_deviceContext; }
	};
}