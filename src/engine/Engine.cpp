#include "Engine.h"
#include "file/Filesystem.h"
#include "VulkanResourceManager.h"
#include "ModelResourceManager.h"
#include "Render.h"
#include "ImageLoaderManager.h"
#include "ModelLoaderManager.h"
#include "macros/VkMacro.h"
#include "SuzzaApplication.h"
#include "editor/EditorUI.h"
#include "ReflectionInfo.h"
#include "VulkanRenderDevice.h"

#include "debug/SuzzaLog.h"

#include <glm/gtc/matrix_transform.hpp>

namespace suz
{
	IUIVulkanImpl* CreateUIVulkanImpl();

	/* Vulkan资源管理器分配内存 */
	VulkanResourceManager Engine::m_vkResourceManager;
	/* 模型资源管理器分配内存 */
	MeshResourceManager Engine::m_meshResourceManager;
	/* 材质资源管理器分配内存 */
	MaterialResourceManager Engine::m_materialResourceManager;
	/* 图像加载管理器分配内存 */
	ImageLoaderManager Engine::m_imageLoaderManager;
	/* 模型加载管理器分配内存 */
	ModelLoaderManager Engine::m_modelLoaderManager;
	/* 图像Bindless插槽管理器分配内存 */
	BindlessSlotsAllocator Engine::m_bindlessSlotsAllocator;
	/* 反射系统分配内存 */
	ReflectionSystem Engine::m_reflectionSystem;

	Engine& Engine::GetEngineInstance()
	{
		static Engine instance;
		return instance;
	}

	VulkanResourceManager& Engine::GetVulkanResourceManager()
	{
		return m_vkResourceManager;
	}

	MeshResourceManager& Engine::GetMeshResourceManager()
	{
		return m_meshResourceManager;
	}

	MaterialResourceManager& Engine::GetMaterialResourceManager()
	{
		return m_materialResourceManager;
	}

	ImageLoaderManager& Engine::GetImageLoaderManager()
	{
		return m_imageLoaderManager;
	}

	ModelLoaderManager& Engine::GetModelLoaderManager()
	{
		return m_modelLoaderManager;
	}

	BindlessSlotsAllocator& Engine::GetBindlessSlotsAllocator()
	{
		return m_bindlessSlotsAllocator;
	}

	ReflectionSystem& Engine::GetReflectionSystem()
	{
		return m_reflectionSystem;
	}

	bool Engine::Init()
	{
		/* 注册全部反射类的元数据 */
		ReflectionSystem::RegisterAllReflectionClass(m_reflectionSystem);
		/* 图像加载管理器创建调度器 */
		m_imageLoaderManager.CreateImageDispatcher();
		/* 模型加载管理器创建调度器 */
		m_modelLoaderManager.CreateModelLoaderDispatcher();

		/* 创建主窗口 */
		m_mainWindow = std::make_unique<MainWindow>(WIDTH, HEIGHT, "Suzza Engine");

		/* Vulkan初始化 */
		if (!m_vkResourceManager.InitVulkan(m_mainWindow->GetMainWindow()))
		{
			SUZZA_LOG_ERROR("Vulkan资源初始化失败!");
			return false;
		}

		/* 显式处理窗口大小调整, 某些情况导致窗口大小更改但交换链没有重建导致无法渲染整个窗口 */
		m_mainWindow->BindOnFrameBufferResizeCallback();
		/* 绑定窗口大小更改导致交换链重建委托 */
		m_mainWindow->GetWindowSizeChangedDelegate().Bind([this](int Width, int Height)
			{
				if (SwapChain* swapChain = this->m_vkResourceManager.GetSwapChain())
				{
					swapChain->EnableBufferResized();
				}

				if (this->m_renderDevice)
				{
					m_renderDevice->ReSetSwapChainExtent({ static_cast<uint32>(Width),static_cast<uint32>(Height) });
				}
			});

		m_renderContext = CreateRenderContext();

		/* 初始化网格和材质加载器 */
		m_meshResourceManager.Init(m_renderContext);
		m_materialResourceManager.Init(m_renderContext);

		/* 渲染设备初始化 */
		UniquePtr<VulkanRenderDevice> vulkanRenderDevice = UniquePtr<VulkanRenderDevice>(new VulkanRenderDevice());
		if (!vulkanRenderDevice->Init(CreateVulkanBackendContext()))
		{
			SUZZA_LOG_ERROR("渲染设备初始化失败!");
			return false;
		}
		m_renderDevice = std::move(vulkanRenderDevice);

		m_renderContext.renderDevice = m_renderDevice.get();       // 设备建好后再回填

		/* 渲染每帧实例初始化 */
		m_render = std::make_unique<Render>(m_renderContext);

#ifdef EDITOR
		m_editorUI = UniquePtr<EditorUI>(new EditorUI());
		m_renderDevice->SetUIVulkanImpl(m_editorUI->GetUIVulkanImpl());
		m_editorUI->Init(
			m_mainWindow->GetMainWindow(),
			m_vkResourceManager.API_VERSION,
			m_vkResourceManager.GetVulkanInstance()->GetVulkanInstance(),
			m_vkResourceManager.GetPhysicalDevice()->GetPhysicalDevice(),
			m_vkResourceManager.GetDevice()->GetDevice(),
			m_vkResourceManager.GetDevice()->GetGraphicsFamily(),
			m_vkResourceManager.GetDevice()->GetGraphicsQueue(),
			m_vkResourceManager.GetRenderPasses().GetResource("DefaultRenderPass")->GetRenderPass(),
			m_vkResourceManager.GetCommandContext()->GetCommandPool(),
			m_renderDevice.get()
		);
#else
		m_renderDevice->SetUIVulkanImpl(CreateUIVulkanImpl());
#endif

		m_suzzaApplication->GetScene()->InitContext(m_renderContext, m_render.get(), &m_mainWindow->GetInputManager());

		return m_suzzaApplication->Init();
	}

	void Engine::Run()
	{
		m_lastTime = std::chrono::high_resolution_clock::now();
		InputManager& inputManager = Engine::GetEngineInstance().GetMainWindow()->GetInputManager();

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

#ifdef EDITOR
			/* 编辑器上传程序信息 */
			m_editorUI->DrawSurface(m_suzzaApplication.get());
#endif

			m_suzzaApplication->Update(deltaTime);

			m_render->Draw();

			/* 保证鼠标旧坐标和当前坐标相等 */
			inputManager.SetMouseOldLocation(inputManager.GetMouseCurrentLocation());
		}

		/* 等待逻辑设备完成收尾操作 */
		vkDeviceWaitIdle(m_vkResourceManager.GetDevice()->GetDevice());
	}

	void Engine::Destroy()
	{
		m_suzzaApplication->Destroy();

		/* 必须在 ImGui 关停之前释放 RT/纹理 */
		if (m_render)
		{
			m_render->DestroySceneViewport();
		}
		m_render.reset();
#ifdef EDITOR
		if (m_editorUI)
		{
			m_editorUI->Destroy();
		}
		m_editorUI.reset();
#endif

		m_renderContext = {};

		/* 模型资源管理器统一销毁 */
		m_meshResourceManager.Destroy();
		/* 材质资源管理器统一销毁 */
		m_materialResourceManager.Destroy();
		/* 图像Bindless插槽统一释放 */
		m_bindlessSlotsAllocator.Destroy();
		/* 销毁离屏渲染设备 */
		m_renderDevice.reset();
		/* 调用Vulkan资源管理器统一销毁 */
		m_vkResourceManager.Destroy();

		m_mainWindow->Destroy();
	}

	VulkanBackendContext Engine::CreateVulkanBackendContext()
	{
		VulkanBackendContext context{};
		context.instance = m_vkResourceManager.GetVulkanInstance()->GetVulkanInstance();

		/* 设备初始化 */
		const DeviceContext& device = m_vkResourceManager.GetDeviceContext();
		context.physicalDevice = device.physicalDevice;
		context.device = device.device;
		context.graphicsQueue = device.graphicsQueue;
		context.graphicsQueueFamily = device.graphicsFamilyIndex;

		context.commandPool = m_vkResourceManager.GetCommandContext()->GetCommandPool();

		context.apiVersion = m_vkResourceManager.API_VERSION;
		context.imageCount = MAX_FRAMES_IN_FLIGHT;
		context.frameCount = MAX_FRAMES_IN_FLIGHT;

		/* 交换链信息初始化 */
		SwapChain* swapChain = m_vkResourceManager.GetSwapChain();
		context.swapchain = swapChain->GetSwapChain();
		context.swapChainExtent = swapChain->GetSwapChainExtent();
		context.swapChainFormat = swapChain->GetSwapChainFormat();
		context.depthFormat = swapChain->GetDepthImageFormat();

		/* 设置主渲染通道 */
		context.mainRenderPass = m_vkResourceManager.GetRenderPass("DefaultRenderPass")->GetRenderPass();
		context.sampler = m_vkResourceManager.GetTextureSampler()->GetTextureSampler();

		/* 设置场景视口通道 */
		context.sceneViewportRenderPass = m_vkResourceManager.GetRenderPass("SceneViewportRenderPass")->GetRenderPass();

		return context;
	}

	RenderContext Engine::CreateRenderContext()
	{
		RenderContext context{};
		context.renderDevice = nullptr;
		context.vulkanResourceManager = &m_vkResourceManager;
		context.meshResourceManager = &m_meshResourceManager;
		context.materialResourceManager = &m_materialResourceManager;
		context.bindlessSlotsAllocator = &m_bindlessSlotsAllocator;
		context.imageLoaderManager = &m_imageLoaderManager;
		context.modelLoaderManager = &m_modelLoaderManager;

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