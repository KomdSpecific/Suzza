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
	struct VulkanBackendContext;
	struct RenderBackendInfo;

	class Actor;
	class Render;
	class IRenderDevice;
	class SceneViewport;
	
	class EditorUI
	{
	public:
		EditorUI();

		void Init(
			GLFWwindow* window,
			const RenderBackendInfo& BackendInfo,
			Render* InRender,
			IRenderDevice* RenderDevice
		);

		void BeginFrame();

		void DrawSurface(SuzzaApplication* Application, float DeltaTime);

		void RecordDrawCommandBuffer(const VkCommandBuffer& CommandBuffer);

		void Destroy();

	private:
		void DrawPrimaryDockSpaceLayout();

		void DrawHierarchyPanel(SuzzaApplication* Application);
		void DrawInspectorPanel();
		void DrawSceneViewportPanel(float DeltaTime);

		void DrawActorTreeNode(Actor* TargetActor);

		void DrawObjField(void* TargetObj, const FieldInfo& TargetField);
		void DrawPrimitiveField(void* TargetObj, const FieldInfo& TargetField);
		void DrawContainerField(void* TargetObj, const FieldInfo& TargetField);

		UniquePtr<IUIRender> m_uiRender = nullptr;
		UniquePtr<IUIVulkanImpl> m_uiVulkanImpl = nullptr;

		Actor* m_selectedActor = nullptr;

		SceneViewport m_sceneViewport;

		String m_hierarchyPanelName = "Hierarchy";
		String m_inspectorPanelName = "Inspector";

	public:
		inline IUIVulkanImpl* GetUIVulkanImpl() { return m_uiVulkanImpl.get(); }
	};
}
#endif