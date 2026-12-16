#include "GameModeBoss.h"
#include "../SceneGame.h"
#include"../../../Object/Actor/Camera/CameraManager.h"
#include"../../../Object/Actor/Camera/DebugFreeVirtualCamera.h"
#include"../../../Object/Manager/ActorManager/ActorManager.h"
#include"../../../Object/Factory/ActorFactory/TestFactory.h"
#include"../../../Manager/Collision/CollisionManager.h"
#include"../../../Object/Factory/FactoryManager.h"
#include"../../../Manager/Event/EventManager.h"
#include"../../../Manager/Event/Events.h"

GameModeBoss::GameModeBoss(SceneGame* game)
	: GameModeBase(game)
{
}

void GameModeBoss::Enter(void)
{
	auto factory = std::make_unique<TestFactory>(cameraManager_);
	game_->GetFactoryManager()->RegisterFactory(FACTORY_TYPE::PLAYER, std::move(factory));
	auto actors = game_->GetFactoryManager()->Create(FACTORY_TYPE::PLAYER);
	auto entityIDs = game_->GetActorManager()->RegisterActors(std::move(actors));
	RegisterEvent();
}

void GameModeBoss::Update(void)
{
}

void GameModeBoss::Exit(void)
{
	EventManager::GetInstance().Unsubscribe(this);
}

bool GameModeBoss::IsCleared(void) const
{
	return result_ == RESULT::CLEAR;
}

bool GameModeBoss::IsFinished(void) const
{
	return result_ != RESULT::NONE;
}

void GameModeBoss::CreateActor(void)
{
}

void GameModeBoss::RegisterEvent(void)
{
	// 死亡アニメ終了で勝敗確定（先に届いた方）
	EventManager::GetInstance().Subscribe<ActorDeathEndEvent>(this, [this](const ActorDeathEndEvent& e)
		{
			if (result_ != RESULT::NONE) return;
			if (e.kind_ == ENTITY_KIND::PLAYER) result_ = RESULT::FAILED;
			else if (e.kind_ == ENTITY_KIND::ENEMY) result_ = RESULT::CLEAR;
		});

}
