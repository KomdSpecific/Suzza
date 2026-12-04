#pragma once

#include "SuzzaTypes.h"
#include "UIRender.h"
#include "UIVulkanImpl.h"
#include "SceneViewport.h"

#ifdef EDITOR
#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>

class SuzzaApplication;

namespace suz
{
	struct FieldInfo;

	class Actor;
	class IRenderDevice;
	class SceneViewport;
	
	class EditorUI
	{
	public:
		EditorUI();

		void Init(
			GLFWwindow* window,
			const uint32 ApiVersion,
			const VkInstance& Instance,
			const VkPhysicalDevice& PhysicalDevice, const VkDevice& Device,
			uint32 GraphicsFamily, const VkQueue& GraphicsQueue,
			const VkRenderPass& RenderPass,
			const VkCommandPool& CommandPool,
			IRenderDevice* RenderDevice
		);

		void BeginFrame();

		void DrawSurface(SuzzaApplication* Application);

		void RecordDrawCommandBuffer(const VkCommandBuffer& CommandBuffer);

		void Destroy();

	private:
		void DrawHierarchyPanel(SuzzaApplication* Application);
		void DrawInspectorPanel();
		void DrawSceneViewportPanel();

		void DrawActorTreeNode(Actor* TargetActor);

		void DrawObjField(void* TargetObj, const FieldInfo& TargetField);
		void DrawPrimitiveField(void* TargetObj, const FieldInfo& TargetField);
		void DrawContainerField(void* TargetObj, const FieldInfo& TargetField);

		UniquePtr<IUIRender> m_uiRender = nullptr;
		UniquePtr<IUIVulkanImpl> m_uiVulkanImpl = nullptr;

		Actor* m_selectedActor = nullptr;

		SceneViewport m_sceneViewport;

	public:
		inline IUIVulkanImpl* GetUIVulkanImpl() { return m_uiVulkanImpl.get(); }
	};
}
#endif