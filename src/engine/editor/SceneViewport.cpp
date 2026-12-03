#ifdef EDITOR

#include "SceneViewport.h"
#include "RenderDevice.h"
#include "UIRender.h"
#include "model/Render.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	bool SceneViewport::Init(IRenderDevice* RenderDevice, Render* InRender, IUIRender* UIRender)
	{
		m_renderDevice = RenderDevice;
		m_render = InRender;
		m_uiRender = UIRender;

		RhiExtent2D swapChainExtent = RenderDevice->GetSwapChainExtent();

		/* 只报尺寸, RT 由 Render 自己创建/重建 */
		m_render->CreateSceneViewport(swapChainExtent);

		return true;
	}

	void SceneViewport::Draw()
	{
		if (!m_render || !m_renderDevice || !m_uiRender)
		{
			SUZZA_LOG_ERROR("渲染实例对象不合法, SceneViewport渲染失败!");
			return;
		}

		m_uiRender->BeginWindow("Scene Viewport");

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
		m_renderDevice = nullptr;
		m_render = nullptr;
		m_uiRender = nullptr;
	}
}
#endif // EDITOR