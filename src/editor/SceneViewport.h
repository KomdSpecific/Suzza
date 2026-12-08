#pragma once

#ifdef EDITOR

namespace suz
{
	class IRenderDevice;
	class IUIRender;
	class Render;

	/* --------------- 渲染视口面板 --------------- */
	class SceneViewport
	{
	public:
		SceneViewport() = default;

		bool Init(IRenderDevice* RenderDevice, Render* InRender, IUIRender* UIRender);
		void Draw();
		void Destroy();

	private:
		IRenderDevice* m_renderDevice = nullptr;			// 离屏渲染目标集
		Render* m_render = nullptr;							// 渲染层
		IUIRender* m_uiRender = nullptr;					// 编辑器UI
	};
}
#endif // EDITOR