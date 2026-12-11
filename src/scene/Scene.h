#pragma once

#include "actor/PlayerController.h"

#include <vector>
#include <memory>
#include <string>

namespace suz
{
	struct RenderContext;

	class IRenderDevice;
	class Render;
	class InputManager;

	class Scene
	{
	public:
		void InitContext(RenderContext* Context, IRenderDevice* RenderDevice, Render* InRender, InputManager* InInputManager);

		bool RegisterActor(Actor* TargetActor);
		bool RegisterActor(Actor* TargetActor, Actor* ParentActor, bool bRegisterComponents = false);
		void MarkedActorDestroy(Actor* TargetActor);

		bool RegisterDefaultPlayer(PlayerController* DefaultPlayer);

		void LoadModel(const std::string& FilePath);

		void BeginPlay();
		void Update(float DeltaTime);
		void Destroy();

	private:
		bool CheckWouldCreateCycle(Actor* TargetActor, Actor* ParentActor);

		RenderContext* m_renderContext = nullptr;
		IRenderDevice* m_renderDevice = nullptr;
		Render* m_render = nullptr;
		InputManager* m_inputManager = nullptr;

		std::vector<std::unique_ptr<Actor>> m_actorList = {};		// 存放场景所有Actor对象
		std::vector<Actor*> m_rootActorList = {};					// 存放场景所有根Actor对象

		std::unique_ptr<PlayerController> m_defaultPlayer = nullptr;

	public:
		inline const std::vector<std::unique_ptr<Actor>>& GetSceneActorList() const { return m_actorList; }
		inline const std::vector<Actor*>& GetSceneRootActorList() const { return m_rootActorList; }

		inline PlayerController* GetDefaultPlayer() { return m_defaultPlayer.get(); }

		inline RenderContext* GetRenderContext() { return m_renderContext; }
		inline IRenderDevice* GetRenderDevice() { return m_renderDevice; }
		inline Render* GetEngineRender() { return m_render; }
		inline InputManager* GetEngineInputManager() { return m_inputManager; }
	};
}