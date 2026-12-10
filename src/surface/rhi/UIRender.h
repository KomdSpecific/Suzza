#pragma once

#ifdef EDITOR
#include <vulkan/vulkan.h>

namespace suz
{
	enum UITreeNodeFlags
	{
		UITreeNodeFlags_Selected = 1 << 0,
		UITreeNodeFlags_Framed = 1 << 1,
		UITreeNodeFlags_OpenOnArrow = 1 << 7,
		UITreeNodeFlags_Leaf = 1 << 8,
		UITreeNodeFlags_SpanAvailWidth = 1 << 11
	};

	enum class UIDirFlags : uint32
	{
		UIDIRFLAGS_NONE = 0,
		UIDIRFLAGS_LEFT = 1,
		UIDIRFLAGS_RIGHT = 2,
		UIDIRFLAGS_UP = 3,
		UIDIRFLAGS_DOWN = 4,
		UIDIRFLAGS_COUNT
	};

	class IUIRender
	{
	public:
		~IUIRender() = default;

		virtual bool BeginWindow(const char* Title) = 0;
		virtual void EndWindow() = 0;

		virtual bool TreeNodeEx(const char* Label, uint32 flags) = 0;
		virtual void TreePop() = 0;

		virtual bool IsItemLeftClicked() = 0;
		virtual bool IsItemRightClicked() = 0;

		virtual bool BeginPopupContextItem() = 0;
		virtual void EndPopup() = 0;
		virtual bool MenuItem(const char* Label) = 0;

		/* 基础控件 */
		virtual void Text(const char* Format, ...) = 0;
		virtual void SeparatorText(const char* Label) = 0;
		virtual bool Button(const char* Label) = 0;

		virtual bool ShowFloat(const char* Label, float* Value, const float Speed = 1.0f) = 0;
		virtual bool ShowVector2Float(const char* Label, float* Vector, const float Speed = 1.0f) = 0;
		virtual bool ShowVector3Float(const char* Label, float* Vector, const float Speed = 1.0f) = 0;

		/* 鼠标查询 */
		virtual void GetMouseDelta(float* OutDeltaX, float* OutDeltaY) = 0;
		virtual bool IsMouseDragging(int Button) = 0;
		virtual float GetMouseWheel() = 0;

#pragma region SCENE_VIEWPORT_RENDER
		/* 视口渲染 */
		virtual uint32 GetMainViewportDockSpaceId() = 0;
		virtual void RecreateDockSpace(uint32 DockSpaceId) = 0;
		virtual uint32 DockBuilderSplitNode(uint32 NodeId, UIDirFlags SplitDirFlags, float BorderDistance, uint32* OutIdDir, uint32* OppositeDir) = 0;
		virtual void DockBuilderDockWindow(const char* WindowName, uint32 NodeId) = 0;
		virtual void DockBuilderFinish(uint32 DockSpaceId) = 0;

		virtual void Image(const uint64 TextureId, const float Width, const float Height) = 0;
		virtual void GetContentRegionAvail(float* OutWidth, float* OutHeight) = 0;
		virtual void GetFrameBufferScale(float* OutX, float* OutY) = 0;
		virtual bool IsWindowHovered() = 0;

#pragma endregion
	};
}
#endif
