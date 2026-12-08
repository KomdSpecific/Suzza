#include "ImGuiUIRender.h"
#include "macros/VkMacro.h"

#include <cstdarg>

#ifdef EDITOR
#include <imgui.h>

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

#pragma region SCENE_VIEWPORT_RENDER
	void ImGuiUIRender::DockSpace()
	{
		ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());
	}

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
}
#endif
