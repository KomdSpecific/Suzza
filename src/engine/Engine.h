#pragma once

#include "MainWindow.h"
#include "RenderContext.h"
#include "RenderDeviceFactory.h"

#include <memory>
#include <chrono>

class SuzzaApplication;

namespace suz
{
	struct VulkanBackendContext;
	struct EngineServices;

	class IRenderDevice;
	class Render;
	class EditorUI;

	class Engine
	{
	public:
		Engine();
		~Engine();

	private:
		Engine(Engine&&) = delete;
		Engine(const Engine&) = delete;
		Engine& operator=(Engine&&) = delete;
		Engine& operator=(const Engine&) = delete;

	public:
		 bool Init();

		 void Run();

		 void Destroy();

		 int WIDTH = 800;
		 int HEIGHT = 600;

	private:
		bool InitEngineRenderDevice();
		RenderContext CreateRenderContext();

		/* 引擎渲染后端 */
		ERenderBackend m_eRenderBackend = SUZZA_RENDER_BACKEND;
		/* 引擎服务: 存放引擎的模型、纹理、插槽资源管理器, 反射系统等 */
		std::unique_ptr<EngineServices> m_engineServices = nullptr;
		/* 引擎窗口 */
		std::unique_ptr<MainWindow> m_mainWindow = nullptr;
		/* 游戏应用 */
		std::unique_ptr<SuzzaApplication> m_suzzaApplication = nullptr;
		/* 存储上一次记录的时间 */
		std::chrono::steady_clock::time_point m_lastTime;
		/* 渲染设备 */
		std::unique_ptr<IRenderDevice> m_renderDevice = nullptr;
		/* 渲染每帧 */
		std::unique_ptr<Render> m_render = nullptr;

		RenderContext m_renderContext;

#ifdef EDITOR
		/* 编辑器UI */
		std::unique_ptr<EditorUI> m_editorUI = nullptr;
#endif

	public:
		void SetApplication(SuzzaApplication* gameApp);
		SuzzaApplication* GetApplication();

		Render* GetRender();
		IRenderDevice* GetRenderDevice();

		inline MainWindow* GetMainWindow() { return m_mainWindow.get(); }

		inline RenderContext& GetRenderContext() { return m_renderContext; }
	};
}