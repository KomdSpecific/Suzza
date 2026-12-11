#include "Engine.h"
#include "EngineService.h"
#include "file/Filesystem.h"
#include "Render.h"
#include "SuzzaApplication.h"
#include "EditorUI.h"
#include "VulkanRenderDevice.h"

#include "debug/SuzzaLog.h"

#include <glm/gtc/matrix_transform.hpp>

namespace suz
{
	IUIVulkanImpl* CreateUIVulkanImpl();

	Engine::Engine()
		: m_engineServices(UniquePtr<EngineServices>(new EngineServices()))
	{
	}

	Engine::~Engine()
	{
	}

	bool Engine::Init()
	{
		/* 注册全部反射类的元数据 */
		ReflectionSystem::RegisterAllReflectionClass(m_engineServices->reflectionSystem);
		/* 图像加载管理器创建调度器 */
		m_engineServices->imageLoaderManager.CreateImageDispatcher();
		/* 模型加载管理器创建调度器 */
		m_engineServices->modelLoaderManager.CreateModelLoaderDispatcher();

		/* 创建主窗口 */
		m_mainWindow = std::make_unique<MainWindow>(WIDTH, HEIGHT, "Suzza Engine");
		m_mainWindow->InitWindow();

		/* Vulkan初始化 */
		if (!m_engineServices->vulkanResourceManager.InitVulkan(m_mainWindow->GetMainWindow()))
		{
			SUZZA_LOG_ERROR("Vulkan资源初始化失败!");
			return false;
		}

		/* 绑定窗口大小更改导致交换链重建委托 */
		m_mainWindow->GetWindowSizeChangedDelegate().Bind([this](int Width, int Height)
			{
				if (SwapChain* swapChain = this->m_engineServices->vulkanResourceManager.GetSwapChain())
				{
					swapChain->EnableBufferResized();
				}

				/* 窗口大小更改立即更新抽象设备缓存的窗口大小, 交换链未重建 */
				if (this->m_renderDevice)
				{
					m_renderDevice->ReSetSwapChainExtent({ static_cast<uint32>(Width),static_cast<uint32>(Height) });
				}
			});

		m_renderContext = CreateRenderContext();

		/* 初始化网格和材质加载器 */
		m_engineServices->meshResourceManager.Init(m_renderContext);
		m_engineServices->materialResourceManager.Init(m_renderContext);

		/* 渲染设备初始化 */
		UniquePtr<VulkanRenderDevice> vulkanRenderDevice = UniquePtr<VulkanRenderDevice>(new VulkanRenderDevice());
		VulkanBackendContext backendContext = CreateVulkanBackendContext();
		if (!vulkanRenderDevice->Init(backendContext, &m_engineServices->vulkanResourceManager))
		{
			SUZZA_LOG_ERROR("渲染设备初始化失败!");
			return false;
		}
		m_renderDevice = std::move(vulkanRenderDevice);

		m_renderContext.renderDevice = m_renderDevice.get();       // 设备建好后再回填

		/* 渲染每帧实例初始化 */
		m_render = std::make_unique<Render>(&m_renderContext);

#ifdef EDITOR
		m_editorUI = UniquePtr<EditorUI>(new EditorUI());
		m_renderDevice->SetUIVulkanImpl(m_editorUI->GetUIVulkanImpl());
		m_editorUI->Init(
			m_mainWindow->GetMainWindow(),
			backendContext,
			m_render.get(),
			m_renderDevice.get()
		);
#else
		m_renderDevice->SetUIVulkanImpl(CreateUIVulkanImpl());
#endif

		m_suzzaApplication->GetScene()->InitContext(&m_renderContext, m_renderDevice.get(), m_render.get(), &m_mainWindow->GetInputManager());

		return m_suzzaApplication->Init();
	}

	void Engine::Run()
	{
		m_lastTime = std::chrono::high_resolution_clock::now();
		InputManager& inputManager = m_mainWindow->GetInputManager();

		m_suzzaApplication->BeginPlay();

		while (!m_mainWindow->WindowShouldClose())
		{
			/* 自动检查和处理窗口事件 */
			glfwPollEvents();

#ifdef EDITOR
			/* 编辑器开始新的一帧 */
			m_editorUI->BeginFrame();
#endif

			auto now = std::chrono::high_resolution_clock::now();
			float deltaTime = std::chrono::duration<float>(now - m_lastTime).count();
			m_lastTime = now;

			m_suzzaApplication->Update(deltaTime);

#ifdef EDITOR
			/* 编辑器上传程序信息 */
			m_editorUI->DrawSurface(m_suzzaApplication.get(), deltaTime);
#endif

			m_render->Draw();

			/* 保证鼠标旧坐标和当前坐标相等 */
			inputManager.SetMouseOldLocation(inputManager.GetMouseCurrentLocation());
		}

		/* 等待逻辑设备完成收尾操作 */
		vkDeviceWaitIdle(m_engineServices->vulkanResourceManager.GetDevice()->GetDevice());
	}

	void Engine::Destroy()
	{
		m_suzzaApplication->Destroy();

#ifdef EDITOR
		if (m_editorUI)
		{
			m_editorUI->Destroy();
		}
		m_editorUI.reset();
#endif
		m_render.reset();

		m_renderContext = {};

		/* 网格资源管理器统一销毁 */
		m_engineServices->meshResourceManager.Destroy();
		/* 材质资源管理器统一销毁 */
		m_engineServices->materialResourceManager.Destroy();
		/* 图像Bindless插槽统一释放 */
		m_engineServices->bindlessSlotsAllocator.Destroy();
		/* 销毁离屏渲染设备 */
		m_renderDevice.reset();
		/* 调用Vulkan资源管理器统一销毁 */
		m_engineServices->vulkanResourceManager.Destroy();

		m_mainWindow->Destroy();
	}

	VulkanBackendContext Engine::CreateVulkanBackendContext()
	{
		VulkanBackendContext context{};
		context.instance = m_engineServices->vulkanResourceManager.GetVulkanInstance()->GetVulkanInstance();

		/* 设备初始化 */
		const DeviceContext& device = m_engineServices->vulkanResourceManager.GetDeviceContext();
		context.physicalDevice = device.physicalDevice;
		context.device = device.device;
		context.graphicsQueue = device.graphicsQueue;
		context.graphicsQueueFamily = device.graphicsFamilyIndex;

		context.commandPool = m_engineServices->vulkanResourceManager.GetCommandContext()->GetCommandPool();

		context.apiVersion = m_engineServices->vulkanResourceManager.API_VERSION;
		context.imageCount = MAX_FRAMES_IN_FLIGHT;
		context.frameCount = MAX_FRAMES_IN_FLIGHT;

		/* 交换链信息初始化 */
		SwapChain* swapChain = m_engineServices->vulkanResourceManager.GetSwapChain();
		context.swapchain = swapChain->GetSwapChain();
		context.swapChainExtent = swapChain->GetSwapChainExtent();
		context.swapChainFormat = swapChain->GetSwapChainFormat();
		context.depthFormat = swapChain->GetDepthImageFormat();

		/* 设置主渲染通道 */
		context.mainRenderPass = m_engineServices->vulkanResourceManager.GetDefaultRenderPass()->GetRenderPass();
		context.sampler = m_engineServices->vulkanResourceManager.GetTextureSampler()->GetTextureSampler();

		/* 设置场景视口通道 */
		context.sceneViewportRenderPass = m_engineServices->vulkanResourceManager.GetSceneViewportRenderPass()->GetRenderPass();

		/* 设置纹理插槽描述符集 */
		context.bindlessDescriptorSet = m_engineServices->vulkanResourceManager.GetDescriptor()->GetBindlessDescriptorSets();

		/* 设置渲染管线布局和渲染管线 */
		context.defaultPipelineLayout = m_engineServices->vulkanResourceManager.GetPipelineLayout("DefaultScenePipelineLayout")->GetPipelineLayout();
		context.defaultPipeline = m_engineServices->vulkanResourceManager.GetDefaultPipeline()->GetGraphicsPipeline();
		context.gridPipeline = m_engineServices->vulkanResourceManager.GetGridPipeline()->GetGraphicsPipeline();
		context.sceneViewportPipeline = m_engineServices->vulkanResourceManager.GetSceneViewportPipeline()->GetGraphicsPipeline();
		context.sceneViewportGridPipeline = m_engineServices->vulkanResourceManager.GetSceneViewportGridPipeline()->GetGraphicsPipeline();

		return context;
	}

	RenderContext Engine::CreateRenderContext()
	{
		RenderContext context{};
		context.renderDevice = nullptr;
		context.vulkanResourceManager = &m_engineServices->vulkanResourceManager;
		context.meshResourceManager = &m_engineServices->meshResourceManager;
		context.materialResourceManager = &m_engineServices->materialResourceManager;
		context.bindlessSlotsAllocator = &m_engineServices->bindlessSlotsAllocator;
		context.imageLoaderManager = &m_engineServices->imageLoaderManager;
		context.modelLoaderManager = &m_engineServices->modelLoaderManager;

		return context;
	}

	void Engine::SetApplication(SuzzaApplication* gameApp)
	{
		m_suzzaApplication.reset(gameApp);
	}

	SuzzaApplication* Engine::GetApplication()
	{
		return m_suzzaApplication.get();
	}

	Render* Engine::GetRender()
	{
		return m_render.get();
	}

	IRenderDevice* Engine::GetRenderDevice()
	{
		return m_renderDevice.get();
	}
}