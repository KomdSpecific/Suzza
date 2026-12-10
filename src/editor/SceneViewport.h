#pragma once

#ifdef EDITOR
#include "SuzzaTypes.h"
#include "EditorCamera.h"

namespace suz
{
	class IRenderDevice;
	class IUIRender;
	class Render;

	/* --------------- 离屏渲染视口面板 --------------- */
	class SceneViewport
	{
	public:
		SceneViewport() = default;

		bool Init(IRenderDevice* RenderDevice, Render* InRender, IUIRender* UIRender);
		void Draw(float DeltaTime);
		void Destroy();

	private:
		/* 视图输入处理 */
		void UpdateViewportInput(float DeltaTime);

		IRenderDevice* m_renderDevice = nullptr;			// 离屏渲染目标集
		Render* m_render = nullptr;							// 渲染层
		IUIRender* m_uiRender = nullptr;					// 编辑器UI

		String m_sceneViewportName = "Scene Viewport";

		EditorCamera m_editorCamera;

	public:
		inline void SetSceneViewportName(const String& Name) { m_sceneViewportName = Name; }
		inline const String& GetSceneViewportName() const { return m_sceneViewportName; }
	};
}
#endif // EDITOR