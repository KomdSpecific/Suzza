#include "MainWindow.h"

#include "debug/SuzzaLog.h"

namespace
{
	/* 当前cpp的私有函数 */
	static suz::MainWindow* GetMainWindowSelf(GLFWwindow* Window)
	{
		return Window ? static_cast<suz::MainWindow*>(glfwGetWindowUserPointer(Window)) : nullptr;
	}
}

namespace suz
{
	void KeywordCallback(GLFWwindow* Window, int Key, int, int Action, int)
	{
		MainWindow* window = GetMainWindowSelf(Window);
		if (!window)
		{
			SUZZA_LOG_ERROR("KeywordCallback无法获取主窗口!");
			return;
		}

		InputManager& inputManager = window->GetInputManager();
		if (Action == GLFW_PRESS)
		{
			inputManager.SetKeywordKeyPressed(Key, true);
		}
		else if (Action == GLFW_RELEASE)
		{
			inputManager.SetKeywordKeyPressed(Key, false);
		}
	}

	void MouseKeyCallback(GLFWwindow* Window, int Key, int Action, int)
	{
		MainWindow* window = GetMainWindowSelf(Window);
		if (!window)
		{
			SUZZA_LOG_ERROR("MouseKeyCallback无法获取主窗口!");
			return;
		}

		InputManager& inputManager = window->GetInputManager();
		if (Action == GLFW_PRESS)
		{
			inputManager.SetMouseKeyPressed(Key, true);
		}
		else if (Action == GLFW_RELEASE)
		{
			inputManager.SetMouseKeyPressed(Key, false);
		}
	}

	void MouseLocationChangedCallback(GLFWwindow* Window, double XPosition, double YPosition)
	{
		MainWindow* window = GetMainWindowSelf(Window);
		if (!window)
		{
			SUZZA_LOG_ERROR("MouseLocationChangedCallback无法获取主窗口!");
			return;
		}

		InputManager& inputManager = window->GetInputManager();

		inputManager.SetMouseOldLocation(inputManager.GetMouseCurrentLocation());
		inputManager.SetMouseCurrentLocation(glm::vec2(XPosition, YPosition));
	}

	MainWindow::MainWindow(int Width, int Height, const std::string& WindowName)
		: m_width(Width), m_height(Height), m_windowName(WindowName)
	{
	}

	MainWindow::~MainWindow()
	{
		if (*m_isAlive)
		{
			SUZZA_LOG_ERROR("Class MainWindow Warning: 未调用Destroy手动销毁!");
			Destroy();
		}
	}

	void MainWindow::InitWindow()
	{
		glfwInit();
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);				// 禁止创建OpenGL上下文

		m_window = glfwCreateWindow(m_width, m_height, m_windowName.c_str(), nullptr, nullptr);

		/* 设置glfw输入回调函数 */
		glfwSetKeyCallback(m_window, KeywordCallback);
		glfwSetMouseButtonCallback(m_window, MouseKeyCallback);
		glfwSetCursorPosCallback(m_window, MouseLocationChangedCallback);
		glfwSetWindowUserPointer(m_window, this);					// 设置GLFW用户指针

		/* 显式处理窗口大小调整, 某些情况导致窗口大小更改但交换链没有重建导致无法渲染整个窗口 */
		/* 绑定窗口大小变化回调函数 */
		glfwSetFramebufferSizeCallback(m_window, OnFrameBufferResized);
	}

	void MainWindow::Destroy()
	{
		if (!(*m_isAlive)) return;

		m_windowChangedDelegate.RemoveAll();

		glfwDestroyWindow(m_window);
		glfwTerminate();

		*m_isAlive = false;
	}

	void MainWindow::ResetWindowExtent()
	{
		glfwGetFramebufferSize(m_window, &m_width, &m_height);
	}

	void MainWindow::OnFrameBufferResized(GLFWwindow* Window, int Width, int Height)
	{
		MainWindow* window = GetMainWindowSelf(Window);
		if (!window)
		{
			SUZZA_LOG_ERROR("OnFrameBufferResized无法获取主窗口!");
			return;
		}

		window->ResetWindowExtent();
		window->m_windowChangedDelegate.Broadcast(Width, Height);
	}
}