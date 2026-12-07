#include "PlayerController.h"
#include "Scene.h"
#include "components/MovementComponent.h"

namespace suz
{
	PlayerController::PlayerController()
	{
		if (GetActorName().empty())
		{
			SetActorName("DefaultPlayer");
		}
	}

	PlayerController::PlayerController(Scene* OwnerScene)
	{
		SetOwnerScene(OwnerScene);
		if (GetActorName().empty())
		{
			SetActorName("DefaultPlayer");
		}
	}

	PlayerController::PlayerController(Scene* OwnerScene, const String& Name)
		: Super(OwnerScene, Name)
	{
	}

	PlayerController* PlayerController::CreateDefaultPlayerController(Scene* OwnerScene, const String& Name)
	{
		Vector<Component*> components = {};
		PlayerController* player = CreateDefaultActor<PlayerController>(components, OwnerScene, Name);
		player->CreateDefaultSubComponent<MovementComponent>("MovementComponent", OwnerScene->GetEngineInputManager());
		return player;
	}

	void PlayerController::BeginPlay()
	{
		Super::BeginPlay();
	}

	void PlayerController::Update(float DeltaTime)
	{
		Super::Update(DeltaTime);
	}

	void PlayerController::Destroy()
	{
		Super::Destroy();
	}
}