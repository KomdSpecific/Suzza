#include "VulkanResourceManager.h"
#include "file/FileSystem.h"
#include "macros/DrawingConfigMacro.h"
#include "factory/VulkanInstanceFactories.h"
#include "factory/DeviceFactories.h"
#include "factory/DescriptorSetLayoutFactories.h"
#include "factory/PipelineFactories.h"
#include "factory/RenderPassFactories.h"
#include "factory/CommandPoolFactories.h"
#include "factory/SwapChainFactories.h"
#include "functionLibrary/VulkanFunctionLibrary.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	bool VulkanResourceManager::InitVulkan(GLFWwindow* Window)
	{
		/* ==================Vulkan初始化================== */
		{
			m_vulkanInstance = std::make_unique<VulkanInstance>();
			VulkanInstanceSpec instanceSpec = suz_instance::CreateDefaultVulkanInstance(*this, Window);
			m_vulkanInstance->Create(instanceSpec);
		}

		/* ==================创建物理设备=================== */
		{
			m_physicalDevice = std::make_unique<PhysicalDevice>(
				m_vulkanInstance->GetVulkanInstance(),
				m_vulkanInstance->GetSurface(),
				DEVICE_EXTENSIONS
			);
			if (!m_physicalDevice->FindPhyscialDevice())
			{
				SUZZA_LOG_ERROR("Vulkan资源: 物理设备PhyscialDevice初始化失败!");
				return false;
			}
		}

		/* ===================创建逻辑设备=================== */
		{
			m_device = std::make_unique<Device>();
			DeviceSpec deviceSpec = suz_device::CreateDefaultDeviceSpec(*this);
			if (!m_device->CreateDevice(deviceSpec))
			{
				SUZZA_LOG_ERROR("Vulkan资源: 逻辑设备Device初始化失败!");
				return false;
			}
		}

		/* ==================构建设备上下文================= */
		m_deviceContext.device = m_device->GetDevice();
		m_deviceContext.physicalDevice = m_physicalDevice->GetPhysicalDevice();
		m_deviceContext.graphicsQueue = m_device->GetGraphicsQueue();
		m_deviceContext.presentQueue = m_device->GetPresentQueue();
		m_deviceContext.graphicsFamilyIndex = m_device->GetGraphicsFamily();
		m_deviceContext.presentFamilyIndex = m_device->GetPresentFamily();


		/* ==============渲染通道/管线缓存初始化============== */
		{
			m_renderPassCache = UniquePtr<RenderPassCache>(new RenderPassCache());
			m_renderPassCache->Init(m_deviceContext);

			m_pipelineCaches = UniquePtr<PipelineCache>(new PipelineCache());
			m_pipelineCaches->Init(m_deviceContext);
		}


		/* =================创建命令池上下文================ */
		{
			m_commandContext = std::make_unique<CommandContext>(m_deviceContext);
			m_commandContext->CreateCommandContext(MAX_FRAMES_IN_FLIGHT);
		}


		SwapChainSpec swapChainSpec = suz_swapchain::CreateDefaultSwapChain(*this, Window);
		m_swapChainFormat = swapChainSpec.surfaceFormat.format;
		m_depthFormat = VulkanFunctionLibrary::FindDepthFormat(m_deviceContext.physicalDevice);

		/* ===================渲染通道创建================== */
		{
			if (!GetDefaultRenderPass() || !GetSceneViewportRenderPass())
			{
				SUZZA_LOG_ERROR("Vulkan资源: 默认渲染通道创建失败!");
				return false;
			}
		}

		/* ===================创建交换链=================== */
		{
			m_swapChain = std::make_unique<SwapChain>(
				*this,
				Window,
				m_commandContext.get(),
				GetDefaultRenderPass()->GetRenderPass());
			m_swapChain->InitSwapChain(swapChainSpec);
		}

		/* ==================创建描述符布局================= */
		{
			DescriptorSetLayoutSpec vertexLayoutSpec = suz_descLayout::CreateDefaultVertexDescriptorSetLayoutSpec(m_deviceContext.device);
			m_descriptorLayouts.CreateResource<DescriptorSetLayoutSpec>("DefaultVertexDesc", vertexLayoutSpec);
			DescriptorSetLayoutSpec fragmentLayoutSpec = suz_descLayout::CreateDefaultFragmentDescriptorSetLayoutSpec(m_deviceContext.device);
			m_descriptorLayouts.CreateResource<DescriptorSetLayoutSpec>("DefaultFragmentDesc", fragmentLayoutSpec);

			DescriptorSetLayoutSpec bindlessLayoutSpec = suz_descLayout::CreateBindlessDescriptorSetLayoutSpec(m_deviceContext.device);
			m_descriptorLayouts.CreateResource<DescriptorSetLayoutSpec>("BindlessDesc", bindlessLayoutSpec);
		}

		/* =====管线资源创建 (包含管线布局, 主渲染管线、网格管线、场景视图管线)===== */
		{
			PipelineLayoutSpec layoutSpec = suz_pipeline::CreateDefaultPipelineLayoutSpec(*this);
			m_pipelineLayouts.CreateResource<PipelineLayoutSpec>("DefaultScenePipelineLayout", layoutSpec);

			if (!GetDefaultPipeline() || !GetGridPipeline() || !GetSceneViewportPipeline() || !GetSceneViewportGridPipeline())
			{
				SUZZA_LOG_ERROR("Vulkan资源: 管线创建失败!");
				return false;
			}
		}

		/* ==================创建缓冲上下文===================*/
		{
			m_bufferContext = std::make_unique<BufferContext>(m_deviceContext, m_commandContext.get());
			m_bufferContext->CreateBufferContext(MAX_FRAMES_IN_FLIGHT);
		}

		m_descriptor = std::make_unique<Descriptor>(m_device->GetDevice(), *this);
		m_descriptor->InitDescriptor();

		m_syncObject = std::make_unique<SyncObject>(
			m_device->GetDevice()
		);

		/* ===================创建图像采样器=================== */
		{
			TextureSamplerSpec textureSamplerSpec(m_deviceContext);
			
			m_textureSampler = std::make_unique<TextureSampler>();
			m_textureSampler->Create(textureSamplerSpec);
		}

		return true;
	}

	void VulkanResourceManager::Destroy()
	{
		if (!(*m_isAlive)) return;

		m_textureSampler->Destroy();
		m_syncObject->Destroy();
		m_descriptor->Destroy();
		m_bufferContext->Destroy();
		m_pipelineCaches->Destroy();
		m_pipelineLayouts.Destroy();
		m_descriptorLayouts.Destroy();
		m_swapChain->Destroy();
		m_renderPassCache->Destroy();
		m_commandContext->Destroy();
		m_device->Destroy();
		m_vulkanInstance->Destroy();

		*m_isAlive = false;
	}

	RenderPass* VulkanResourceManager::GetDefaultRenderPass()
	{
		RenderPassKey key{};
		key.colorFormat = m_swapChainFormat;
		key.depthFormat = m_depthFormat;
		key.samples = VK_SAMPLE_COUNT_1_BIT;
		key.bSampledColor = false;
		return m_renderPassCache->GetOrCreate(key);
	}

	RenderPass* VulkanResourceManager::GetSceneViewportRenderPass()
	{
		RenderPassKey key{};
		key.colorFormat = m_swapChainFormat;
		key.depthFormat = m_depthFormat;
		key.samples = VK_SAMPLE_COUNT_1_BIT;
		key.bSampledColor = true;
		return m_renderPassCache->GetOrCreate(key);
	}

	Pipeline* VulkanResourceManager::GetDefaultPipeline()
	{
		PipelineKey key{};
		key.renderPass = GetDefaultRenderPass()->GetRenderPass();
		key.pipelineLayout = GetPipelineLayout("DefaultScenePipelineLayout")->GetPipelineLayout();
		key.vertexShaderPath = std::filesystem::path(FileSystem::GetShadersFolder() / "simple_vertexshader.vert.spv").string();
		key.fragmentShaderPath = std::filesystem::path(FileSystem::GetShadersFolder() / "simple_fragmentshader.frag.spv").string();
		key.bGrid = false;
		return m_pipelineCaches->GetOrCreate(key);
	}

	Pipeline* VulkanResourceManager::GetGridPipeline()
	{
		PipelineKey key{};
		key.renderPass = GetDefaultRenderPass()->GetRenderPass();
		key.pipelineLayout = GetPipelineLayout("DefaultScenePipelineLayout")->GetPipelineLayout();
		key.vertexShaderPath = std::filesystem::path(FileSystem::GetShadersFolder() / "grid_vertexshader.vert.spv").string();
		key.fragmentShaderPath = std::filesystem::path(FileSystem::GetShadersFolder() / "grid_fragmentshader.frag.spv").string();
		key.bGrid = true;
		return m_pipelineCaches->GetOrCreate(key);
	}

	Pipeline* VulkanResourceManager::GetSceneViewportPipeline()
	{
		PipelineKey key{};
		key.renderPass = GetSceneViewportRenderPass()->GetRenderPass();
		key.pipelineLayout = GetPipelineLayout("DefaultScenePipelineLayout")->GetPipelineLayout();
		key.vertexShaderPath = std::filesystem::path(FileSystem::GetShadersFolder() / "simple_vertexshader.vert.spv").string();
		key.fragmentShaderPath = std::filesystem::path(FileSystem::GetShadersFolder() / "simple_fragmentshader.frag.spv").string();
		key.bGrid = false;
		return m_pipelineCaches->GetOrCreate(key);
	}

	Pipeline* VulkanResourceManager::GetSceneViewportGridPipeline()
	{
		PipelineKey key{};
		key.renderPass = GetSceneViewportRenderPass()->GetRenderPass();
		key.pipelineLayout = GetPipelineLayout("DefaultScenePipelineLayout")->GetPipelineLayout();
		key.vertexShaderPath = std::filesystem::path(FileSystem::GetShadersFolder() / "grid_vertexshader.vert.spv").string();
		key.fragmentShaderPath = std::filesystem::path(FileSystem::GetShadersFolder() / "grid_fragmentshader.frag.spv").string();
		key.bGrid = true;
		return m_pipelineCaches->GetOrCreate(key);
	}
}