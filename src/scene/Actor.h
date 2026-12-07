#pragma once

#include "Component.h"
#include "macros/ReflectMacros.h"
#include "ReflectionInfo.h"
#include "Actor.generated.h"

#define GLM_FORCE_RADIANS
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/vec3.hpp>
#include <glm/gtc/quaternion.hpp>
#include <type_traits>
#include <vector>
#include <string>

namespace suz
{
	class Scene;
	class Mesh;

	enum class ActorStatus
	{
		Active,
		PendingDestroy,
		Destroyed
	};

	class Actor
	{
		SUZZA_REFLECT_CLASS();
	public:
		Actor();
		Actor(const std::string& Name);
		Actor(Scene* OwnerScene, const std::string& Name = {});

		virtual void BeginPlay();
		virtual void Update(float DeltaTime);
		virtual void Destroy();

		/* 创建默认场景Actor */
		template<typename TActor>
		static TActor* CreateDefaultActor(Vector<Component*>& Components, Scene* OwnerScene, const std::string& Name = {});

		/* 为当前Actor创建组件 */
		template<typename TComp,typename ...TArgs>
		TComp* CreateDefaultSubComponent(const String& ComponentName = {}, TArgs&& ...Args);

		void SetActorName(const std::string& Name);
		const std::string& GetActorName() const;

		void SetOwnerScene(Scene* OwnerScene);

		void SetParentActor(Actor* ParentActor);
		Actor* GetParentActor();

		void SetActorStatus(ActorStatus Status);
		const ActorStatus& GetActorStatus() const;

		/* 注册子Actor */
		template<typename Child>
		bool RegisterChildActor(Child* TargetActor);
		bool RemoveChildActor(Actor* ChildActor);
		const std::vector<Actor*>& GetChildActorList() const;
		/* 注册Actor组件 */
		template<typename Comp>
		bool RegisterComponent(Comp* TargetComponent);
		/* 获取Actor组件 */
		template<typename Comp>
		Comp* GetActorComponent();
		std::vector<Component*> &GetAllActorComponents();

#pragma region Transform
		SUZZA_FUNCTION(m_location, EFunctionType::SetterFunc)
		void SetActorLocation(const glm::vec3& NewLocation);
		SUZZA_FUNCTION(m_location, EFunctionType::GetterFunc)
		const glm::vec3& GetActorLocation() const;
		void SetActorWorldLocation(const glm::vec3& NewWorldLocation);
		const glm::vec3 GetActorWorldLocation() const;

		SUZZA_FUNCTION(m_rotation, EFunctionType::SetterFunc)
		void SetActorRotation(const glm::vec3& NewRotation);
		SUZZA_FUNCTION(m_rotation, EFunctionType::GetterFunc)
		const glm::vec3 GetActorRotation() const;
		void SetActorQuatRotation(const glm::quat& NewRotation);
		const glm::quat& GetActorQuatRotation() const;

		SUZZA_FUNCTION(m_scale, EFunctionType::SetterFunc)
		void SetActorScale(const glm::vec3& NewScale);
		SUZZA_FUNCTION(m_scale, EFunctionType::GetterFunc)
		const glm::vec3& GetActorScale() const;

		glm::vec3 GetActorForwardVector() const;
		glm::vec3 GetActorRightVector() const;
		glm::vec3 GetActorUpVector() const;

		const glm::mat4 GetActorLocalTransform() const;
		const glm::mat4 GetActorWorldTransform() const;
#pragma endregion

		const glm::mat4 GetActorModelMatrix() const;

		Scene* GetOwnerScene();

	protected:
		Scene* m_scene = nullptr;

	private:
		std::string m_actorName = "DefaultActor";

		std::vector<UniquePtr<Component>> m_components = {};
		Vector<Component*> m_exposedComponents = {};

		Actor* m_parentActor = nullptr;
		std::vector<Actor*> m_childActors = {};

		ActorStatus m_status = ActorStatus::Active;

		SUZZA_PROPERTY(Editability::Editable)
		glm::vec3 m_location = glm::vec3(0.0f);
		SUZZA_PROPERTY(Editability::Editable)
		glm::quat m_rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
		SUZZA_PROPERTY(Editability::Editable)
		glm::vec3 m_scale = glm::vec3(1.0f);
	};

	template<typename TActor>
	inline TActor* Actor::CreateDefaultActor(Vector<Component*>& Components, Scene* OwnerScene, const std::string& Name)
	{
		if constexpr (!std::is_base_of_v<Actor, TActor>) return nullptr;

		TActor* actor = new TActor(OwnerScene, Name);
		/* 给Actor注册组件, 同时组件也注册当前Actor */
		for (Component* comp : Components)
		{
			actor->RegisterComponent(comp);
		}

		return actor;
	}

	template<typename TComp, typename ...TArgs>
	inline TComp* Actor::CreateDefaultSubComponent(const String& ComponentName, TArgs && ...Args)
	{
		if constexpr (!std::is_base_of_v<Component, TComp>) return nullptr;

		/* 如果参数包为空, 调用2参数构造 */
		if constexpr (sizeof...(TArgs) == 0)
		{
			/* 让组件知道当前Actor, 也让当前Actor知道组件 */
			TComp* component = new TComp(this, ComponentName);
			if (!this->RegisterComponent<TComp>(component))
			{
				delete component;
				return nullptr;
			}
			return component;
		}
		else
		{
			/* 让组件知道当前Actor, 也让当前Actor知道组件 */
			TComp* component = new TComp(this, ComponentName, (std::forward<TArgs>(Args), ...));
			if (!this->RegisterComponent<TComp>(component))
			{
				delete component;
				return nullptr;
			}
			return component;
		}
	}

	template<typename Child>
	inline bool Actor::RegisterChildActor(Child* TargetActor)
	{
		if constexpr (!std::is_base_of_v<Actor, Child>) return false;

		Actor* targetActor = static_cast<Actor*>(TargetActor);
		for (auto it = m_childActors.begin(); it != m_childActors.end(); it++)
		{
			if (*it == targetActor)
			{
				return false;
			}
		}

		m_childActors.push_back(targetActor);
		return true;
	}

	template<typename Comp>
	inline bool Actor::RegisterComponent(Comp* TargetComponent)
	{
		if constexpr (std::is_base_of_v<Component, Comp>)
		{
			Component* comp = static_cast<Component*>(TargetComponent);
			m_components.push_back(UniquePtr<Component>(comp));
			m_exposedComponents.push_back(comp);

			return true;
		}

		return false;
	}

	template<typename Comp>
	inline Comp* Actor::GetActorComponent()
	{
		if constexpr (!std::is_base_of_v<Component, Comp>) return nullptr;

		/* 获取组件对应的ID */
		uint16 typeId = Component::GetStaticComponentId<Comp>();

		for (UniquePtr<Component>& comp : m_components)
		{
			if (comp->GetComponentId() == typeId)
			{
				return comp.get();
			}
		}

		return nullptr;
	}
}
