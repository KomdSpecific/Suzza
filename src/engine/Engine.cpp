#include "Engine.h"
#include "EngineService.h"
#include "file/Filesystem.h"
#include "Render.h"
#include "SuzzaApplication.h"
#ifdef EDITOR
#include "EditorUI.h"
#endif
#include "RenderDevice.h"

#include "debug/SuzzaLog.h"

#include <glm/gtc/matrix_transform.hpp>

namespace suz
{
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

		/* 绑定窗口大小更改导致交换链重建委托 */
		m_mainWindow->GetWindowSizeChangedDelegate().Bind([this](int Width, int Height)
			{
				/* 窗口大小更改立即更新抽象设备缓存的窗口大小, 交换链未重建 */
				if (this->m_renderDevice)
				{
					m_renderDevice->OnWindowResized(static_cast<uint32>(Width), static_cast<uint32>(Height));
				}
			});

		/* 缓存引擎层的资源服务 */
		m_renderContext = CreateRenderContext();

		/* 初始化网格和材质加载器 */
		m_engineServices->meshResourceManager.Init(m_renderContext);
		m_engineServices->materialResourceManager.Init(m_renderContext);

		/* 渲染设备初始化 */
		if (!InitEngineRenderDevice())
		{
			SUZZA_LOG_ERROR("渲染后端初始化失败!");
			return false;
		}

		m_renderContext.renderDevice = m_renderDevice.get();
		/* 渲染每帧实例初始化 */
		m_render = std::make_unique<Render>(&m_renderContext);
		
#ifdef EDITOR
		m_editorUI = UniquePtr<EditorUI>(new EditorUI());
		m_renderDevice->SetUIVulkanImpl(m_editorUI->GetUIVulkanImpl());
		m_editorUI->Init(
			m_mainWindow->GetMainWindow(),
			m_renderDevice->GetRenderBackendInfo(),
			m_render.get(),
			m_renderDevice.get()
		);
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
		m_renderDevice->WaitGPU();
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
		/* 销毁离屏渲染设备, Vulkan资源管理器也在其中 */
		m_renderDevice.reset();

		m_mainWindow->Destroy();
	}

	bool Engine::InitEngineRenderDevice()
	{
		RenderDeviceDesc desc{};
		desc.enumBackend = m_eRenderBackend;
		desc.windowHandle = m_mainWindow->GetMainWindow();
		desc.width = WIDTH;
		desc.height = HEIGHT;

#ifdef EDITOR
		desc.bEditor = true;

#endif
		SUZZA_LOG_ERROR("当前渲染后端: ", ToString(m_eRenderBackend));

		m_renderDevice = UniquePtr<IRenderDevice>(std::move(CreateRenderDevice(desc)));
		if (!m_renderDevice)
		{
			SUZZA_LOG_ERROR("渲染设备初始化失败!");
			return false;
		}

		return true;
	}

	RenderContext Engine::CreateRenderContext()
	{
		RenderContext context{};
		context.renderDevice = nullptr;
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