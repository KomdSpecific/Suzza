#include "Component.h"
#include "Actor.h"
#include "Scene.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	Component::Component()
		: m_isAlive(std::make_shared<bool>(true))
	{
	}

	Component::Component(const String& ComponentName)
		: m_componentName(ComponentName), m_isAlive(std::make_shared<bool>(true))
	{
	}

	Component::Component(Actor* OwnerActor, const String& ComponentName)
		: m_actorOwner(OwnerActor), m_componentName(ComponentName), m_isAlive(std::make_shared<bool>(true))
	{
	}

	Component::~Component()
	{
		*m_isAlive = false;
	}

	void Component::RegisterOwnerActor(Actor* OwnerActor)
	{
		m_actorOwner = OwnerActor;
	}

	Scene* Component::GetOwnerScene()
	{
		if (!m_actorOwner)
		{
			SUZZA_LOG_ERROR("组件未绑定Actor, 无法获取场景!");
			return nullptr;
		}

		return m_actorOwner->GetOwnerScene();
	}

	RenderContext* Component::GetEngineRenderContext()
	{
		if (RenderContext* context = GetOwnerScene()->GetRenderContext())
		{
			return context;
		}
		else
		{
			SUZZA_LOG_ERROR("获取引擎渲染上下文失败!");
			return nullptr;
		}
	}

	Render* Component::GetEngineRender()
	{
		if (Render* render = GetOwnerScene()->GetEngineRender())
		{
			return render;
		}
		else
		{
			SUZZA_LOG_ERROR("获取引擎渲染层模块失败!");
			return nullptr;
		}
	}

	InputManager* Component::GetEngineInputManager()
	{
		if (InputManager* inputManager = GetOwnerScene()->GetEngineInputManager())
		{
			return inputManager;
		}
		else
		{
			SUZZA_LOG_ERROR("获取引擎输入管理器失败!");
			return nullptr;
		}
	}
}