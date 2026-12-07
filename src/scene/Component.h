#pragma once

#include "SuzzaTypes.h"

#include <memory>
#include <string>

namespace suz
{
	struct RenderContext;
	struct ClassInfo;

	class Render;
	class InputManager;
	class Actor;
	class Scene;

	class Component
	{
	public:
		Component();
		Component(const String& ComponentName);
		Component(Actor* OwnerActor, const String& ComponentName);
		~Component();
		virtual uint16 GetComponentId() const = 0;

		virtual void BeginPlay() = 0;
		virtual void Update(float DeltaTime) = 0;
		virtual void Destroy() = 0;

		virtual const ClassInfo& GetClassInfo() const = 0;

		inline std::shared_ptr<bool> GetValidPtr() { return m_isAlive; }

		/* 单向让组件知道持有者Actor */
		void RegisterOwnerActor(Actor* OwnerActor);

		template<typename T>
		static uint16 GetStaticComponentId()
		{
			static const uint16 componentId = nextId++;
			return componentId;
		}

		Scene* GetOwnerScene();

	protected:
		Actor* m_actorOwner = nullptr;

		RenderContext* GetEngineRenderContext();
		Render* GetEngineRender();
		InputManager* GetEngineInputManager();

	private:
		static inline uint16 nextId = 0;
		std::shared_ptr<bool> m_isAlive;

		std::string m_componentName = {};

	public:
		inline Actor* GetOwnerActor() { return m_actorOwner; }
	};
}

#define COMPONENT(Comp) \
public: \
	static suz::uint16 GetComponentClassId() { return GetStaticComponentId<Comp>(); } \
	virtual suz::uint16 GetComponentId() const override { return GetStaticComponentId<Comp>(); }
