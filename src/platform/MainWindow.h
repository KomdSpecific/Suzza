#pragma once

#include "MarkAliveObject.h"
#include "InputManager.h"
#include "MultipleDelegateDeclareMacro.h"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <string>

DECLARE_MULTIPLE_DELEGATE_TWO_PARAMS(WindowSizeChangedDelegate, int, int)

namespace suz
{
	class MainWindow : public MarkAliveObject
	{
	public:
		MainWindow(int Width, int Height, const std::string& WindowName);
		~MainWindow();

		void InitWindow();

		virtual void Destroy() override;

		bool WindowShouldClose() { return glfwWindowShouldClose(m_window); }

		void ResetWindowExtent();

		static void OnFrameBufferResized(GLFWwindow* Window, int Width, int Height);

	private:
		int m_width = 0;
		int m_height = 0;
		std::string m_windowName = {};
		GLFWwindow* m_window = nullptr;

		WindowSizeChangedDelegate m_windowChangedDelegate;

		InputManager m_inputManager;

	public:
		inline GLFWwindow* GetMainWindow() { return m_window; }
		inline InputManager& GetInputManager() { return m_inputManager; }
		inline WindowSizeChangedDelegate& GetWindowSizeChangedDelegate() { return m_windowChangedDelegate; }
	};
}