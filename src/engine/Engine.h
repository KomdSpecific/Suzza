#pragma once

#include "MainWindow.h"
#include "RenderContext.h"

#include <memory>
#include <chrono>

class SuzzaApplication;

namespace suz
{
	struct VulkanBackendContext;

	class VulkanResourceManager;
	class MeshResourceManager;
	class MaterialResourceManager;
	class ImageLoaderManager;
	class ModelLoaderManager;
	class BindlessSlotsAllocator;
	class ReflectionSystem;

	class IRenderDevice;
	class Render;
	class EditorUI;

	class Engine
	{
	public:
		static Engine& GetEngineInstance();
		static VulkanResourceManager& GetVulkanResourceManager();
		static MeshResourceManager& GetMeshResourceManager();
		static MaterialResourceManager& GetMaterialResourceManager();
		static ImageLoaderManager& GetImageLoaderManager();
		static ModelLoaderManager& GetModelLoaderManager();
		static BindlessSlotsAllocator& GetBindlessSlotsAllocator();
		static ReflectionSystem& GetReflectionSystem();

	private:
		Engine() = default;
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
		VulkanBackendContext CreateVulkanBackendContext();
		RenderContext CreateRenderContext();

		/* Vulkan资源管理器, 负责管理Vulkan的资源(交换链、管线、缓冲区等)生命周期 */
		static VulkanResourceManager m_vkResourceManager;
		/* 模型资源管理器 */
		static MeshResourceManager m_meshResourceManager;
		/* 材质资源管理器 */
		static MaterialResourceManager m_materialResourceManager;
		/* 图像加载管理器 */
		static ImageLoaderManager m_imageLoaderManager;
		/* 模型加载管理器 */
		static ModelLoaderManager m_modelLoaderManager;
		/* 图像Bindless插槽管理器 */
		static BindlessSlotsAllocator m_bindlessSlotsAllocator;

		/* 反射系统 */
		static ReflectionSystem m_reflectionSystem;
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