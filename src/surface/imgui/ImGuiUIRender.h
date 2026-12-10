#pragma once

#include "SuzzaTypes.h"
#include "UIRender.h"

#ifdef EDITOR

enum ImGuiDir : int;

namespace suz
{
	struct RhiUIDirMapping
	{
		UIDirFlags rhiUIDirFlags;
		ImGuiDir imguiDirFlags;
	};

	class ImGuiUIRender : public IUIRender
	{
	public:
		bool BeginWindow(const char* Title) override;
		void EndWindow() override;

		bool TreeNodeEx(const char* Label, uint32 flags) override;
		void TreePop() override;

		bool IsItemLeftClicked() override;
		bool IsItemRightClicked() override;

		bool BeginPopupContextItem() override;
		void EndPopup() override;
		bool MenuItem(const char* Label) override;

		/* 基础控件 */
		void Text(const char* Format, ...) override;
		void SeparatorText(const char* Label) override;
		bool Button(const char* Label) override;

		bool ShowFloat(const char* Label, float* Value, const float Speed = 1.0f) override;
		bool ShowVector2Float(const char* Label, float* Vector, const float Speed = 1.0f) override;
		bool ShowVector3Float(const char* Label, float* Vector, const float Speed = 1.0f) override;

		/* 鼠标查询 */
		virtual void GetMouseDelta(float* OutDeltaX, float* OutDeltaY) override;
		virtual bool IsMouseDragging(int Button) override;
		virtual float GetMouseWheel() override;

#pragma region DOCKSPACE
		uint32 GetMainViewportDockSpaceId() override;
		void RecreateDockSpace(uint32 DockSpaceId) override;
		virtual uint32 DockBuilderSplitNode(uint32 NodeId, UIDirFlags SplitDirFlags, float BorderDistance, uint32* OutIdDir, uint32* OppositeDir) override;
		virtual void DockBuilderDockWindow(const char* WindowName, uint32 NodeId) override;
		void DockBuilderFinish(uint32 DockSpaceId) override;

#pragma endregion

#pragma region SCENE_VIEWPORT_RENDER
		void Image(const uint64 TextureId, const float Width, const float Height) override;
		void GetContentRegionAvail(float* OutWidth, float* OutHeight) override;
		void GetFrameBufferScale(float* OutX, float* OutY) override;
		bool IsWindowHovered() override;

#pragma endregion
	private:
		static const Array<RhiUIDirMapping, static_cast<usize>(UIDirFlags::UIDIRFLAGS_COUNT)> m_UIToImGuiDirFlagsMapping;

		static ImGuiDir ConvertRhiToImGuiDir(UIDirFlags RhiFlags);
	};
}
#endif
