#include "ImGuiUIRender.h"
#include "macros/DrawingConfigMacro.h"

#include <cstdarg>

#ifdef EDITOR
#include <imgui.h>
#include <imgui_internal.h>

namespace suz
{
	bool ImGuiUIRender::BeginWindow(const char* Title)
	{
		return ImGui::Begin(Title);
	}

	void ImGuiUIRender::EndWindow()
	{
		ImGui::End();
	}

	bool ImGuiUIRender::TreeNodeEx(const char* Label, uint32 flags)
	{
		return ImGui::TreeNodeEx(Label, flags);
	}

	void ImGuiUIRender::TreePop()
	{
		ImGui::TreePop();
	}

	bool ImGuiUIRender::IsItemLeftClicked()
	{
		return ImGui::IsItemClicked(ImGuiMouseButton_Left);
	}

	bool ImGuiUIRender::IsItemRightClicked()
	{
		return ImGui::IsItemClicked(ImGuiMouseButton_Right);
	}

	bool ImGuiUIRender::BeginPopupContextItem()
	{
		return ImGui::BeginPopupContextItem();
	}

	void ImGuiUIRender::EndPopup()
	{
		ImGui::EndPopup();
	}

	bool ImGuiUIRender::MenuItem(const char* Label)
	{
		return ImGui::MenuItem(Label);
	}

	void ImGuiUIRender::Text(const char* Format, ...)
	{
		va_list valueList{};
		va_start(valueList, Format);
		ImGui::TextV(Format, valueList);
		va_end(valueList);
	}

	void ImGuiUIRender::SeparatorText(const char* Label)
	{
		ImGui::SeparatorText(Label);
	}

	bool ImGuiUIRender::Button(const char* Label)
	{
		return ImGui::Button(Label);
	}

	bool ImGuiUIRender::ShowFloat(const char* Label, float* Value, const float Speed)
	{
		return ImGui::DragFloat(Label, Value, Speed);
	}

	bool ImGuiUIRender::ShowVector2Float(const char* Label, float* Vector, const float Speed)
	{
		return ImGui::DragFloat2(Label, Vector, Speed);
	}

	bool ImGuiUIRender::ShowVector3Float(const char* Label, float* Vector, const float Speed)
	{
		return ImGui::DragFloat3(Label, Vector, Speed);
	}

	void ImGuiUIRender::GetMouseDelta(float* OutDeltaX, float* OutDeltaY)
	{
		if (!OutDeltaX || !OutDeltaY) return;

		ImVec2 delta = ImGui::GetIO().MouseDelta;
		*OutDeltaX = delta.x;
		*OutDeltaY = delta.y;
	}

	bool ImGuiUIRender::IsMouseDragging(int Button)
	{
		return ImGui::IsMouseDragging(Button, 0.0f);
	}

	float ImGuiUIRender::GetMouseWheel()
	{
		return ImGui::GetIO().MouseWheel;
	}

#pragma region DOCKSPACE
	uint32 ImGuiUIRender::GetMainViewportDockSpaceId()
	{
		return ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());
	}

	void ImGuiUIRender::RecreateDockSpace(uint32 DockSpaceId)
	{
		/* 清理旧布局并重新创建根节点, 并占满当前窗口 */
		ImGui::DockBuilderRemoveNode(DockSpaceId);
		ImGui::DockBuilderAddNode(DockSpaceId, ImGuiDockNodeFlags_DockSpace);
		ImGui::DockBuilderSetNodeSize(DockSpaceId, ImGui::GetWindowViewport()->Size);
	}

	uint32 ImGuiUIRender::DockBuilderSplitNode(uint32 NodeId, UIDirFlags SplitDirFlags, float BorderDistance, uint32* OutIdDir, uint32* OppositeDir)
	{
		return ImGui::DockBuilderSplitNode(NodeId, ConvertRhiToImGuiDir(SplitDirFlags), BorderDistance, OutIdDir, OppositeDir);
	}

	void ImGuiUIRender::DockBuilderDockWindow(const char* WindowName, uint32 NodeId)
	{
		ImGui::DockBuilderDockWindow(WindowName, NodeId);
	}

	void ImGuiUIRender::DockBuilderFinish(uint32 DockSpaceId)
	{
		ImGui::DockBuilderFinish(DockSpaceId);
	}

#pragma endregion

#pragma region SCENE_VIEWPORT_RENDER
	void ImGuiUIRender::Image(const uint64 TextureId, const float Width, const float Height)
	{
		ImGui::Image(static_cast<ImTextureID>(TextureId), ImVec2(Width, Height));
	}

	void ImGuiUIRender::GetContentRegionAvail(float* OutWidth, float* OutHeight)
	{
		ImVec2 avail = ImGui::GetContentRegionAvail();
		*OutWidth = avail.x;
		*OutHeight = avail.y;
	}

	void ImGuiUIRender::GetFrameBufferScale(float* OutX, float* OutY)
	{
		ImVec2 scale = ImGui::GetIO().DisplayFramebufferScale;
		*OutX = scale.x;
		*OutY = scale.y;
	}

	bool ImGuiUIRender::IsWindowHovered()
	{
		return ImGui::IsWindowHovered();
	}

#pragma endregion

	const Array<RhiUIDirMapping, static_cast<usize>(UIDirFlags::UIDIRFLAGS_COUNT)> ImGuiUIRender::m_UIToImGuiDirFlagsMapping =
	{ {
		{suz::UIDirFlags::UIDIRFLAGS_NONE, ImGuiDir_None},
		{suz::UIDirFlags::UIDIRFLAGS_LEFT, ImGuiDir_Left},
		{suz::UIDirFlags::UIDIRFLAGS_RIGHT, ImGuiDir_Right},
		{suz::UIDirFlags::UIDIRFLAGS_UP, ImGuiDir_Up},
		{suz::UIDirFlags::UIDIRFLAGS_DOWN, ImGuiDir_Down}
	} };

	ImGuiDir ImGuiUIRender::ConvertRhiToImGuiDir(UIDirFlags RhiFlags)
	{
		for (const RhiUIDirMapping& entry : m_UIToImGuiDirFlagsMapping)
		{
			if (entry.rhiUIDirFlags == RhiFlags)
				return entry.imguiDirFlags;
		}

		return ImGuiDir_None;
	}
}
#endif
