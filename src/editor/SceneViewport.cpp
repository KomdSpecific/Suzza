#ifdef EDITOR

#include "SceneViewport.h"
#include "RenderDevice.h"
#include "UIRender.h"
#include "Render.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	bool SceneViewport::Init(IRenderDevice* RenderDevice, Render* InRender, IUIRender* UIRender)
	{
		m_renderDevice = RenderDevice;
		m_render = InRender;
		m_uiRender = UIRender;

		m_editorCamera.Init(InRender);

		RhiExtent2D swapChainExtent = RenderDevice->GetSwapChainExtent();

		/* 只报尺寸, RT 由 Render 自己创建/重建 */
		m_render->CreateSceneViewport(swapChainExtent);

		return true;
	}

	void SceneViewport::Draw(float DeltaTime)
	{
		if (!m_render || !m_renderDevice || !m_uiRender)
		{
			SUZZA_LOG_ERROR("渲染实例对象不合法, SceneViewport渲染失败!");
			return;
		}

		if (!m_uiRender->BeginWindow(m_sceneViewportName.c_str()))
		{
			m_uiRender->EndWindow();
			return;
		}

		UpdateViewportInput(DeltaTime);

		float availWidth = 0.0f, availHeight = 0.0f;
		m_uiRender->GetContentRegionAvail(&availWidth, &availHeight);

		float scaleX = 0.0f, scaleY = 0.0f;
		m_uiRender->GetFrameBufferScale(&scaleX, &scaleY);

		if (availWidth >= 1.0f && availHeight >= 1.0f)
		{
			const uint32 targetWidth = static_cast<uint32>(availWidth * scaleX);
			const uint32 targetHeight = static_cast<uint32>(availHeight * scaleY);

			/* 只报尺寸, RT 由 Render 自己创建/重建 */
			m_render->ReCreateSceneViewport({ targetWidth,targetHeight });

			const UITextureId textureId = m_render->GetSceneViewportTextureId();
			if (textureId != INVALID_TEXTURE_ID && availWidth > 0.0f && availHeight > 0.0f)
			{
				m_uiRender->Image(textureId, availWidth, availHeight);
			}
			else
			{
				m_uiRender->Text("等待渲染目标...");
			}
		}

		m_uiRender->EndWindow();
	}

	void SceneViewport::Destroy()
	{
		/* 必须在 ImGui 关停之前释放 RT/纹理 */
		if (m_render)
			m_render->DestroySceneViewport();

		m_renderDevice = nullptr;
		m_render = nullptr;
		m_uiRender = nullptr;
	}

	void SceneViewport::UpdateViewportInput(float DeltaTime)
	{
		bool bIsHovered = m_uiRender->IsWindowHovered();
		if (!bIsHovered)
			return;

		float deltaX = 0.0f, deltaY = 0.0f;
		m_uiRender->GetMouseDelta(&deltaX, &deltaY);

		/* 右键, 旋转 */
		if (m_uiRender->IsMouseDragging(1))
		{
			m_editorCamera.Rotate(deltaX * 0.25f, deltaY * 0.25f);
		}

		/* 中键, 平移 */
		if (m_uiRender->IsMouseDragging(2))
		{
			m_editorCamera.MoveOrbitCenter(deltaX, deltaY);
		}

		/* 滚轮, 推拉 */
		const float wheel = m_uiRender->GetMouseWheel();
		if (wheel != 0.0f)
		{
			m_editorCamera.ZoomByWheel(wheel);
		}

		m_editorCamera.Update(DeltaTime, bIsHovered);
	}
}
#endif