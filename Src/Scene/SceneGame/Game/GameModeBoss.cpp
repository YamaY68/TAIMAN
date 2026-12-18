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
#include"../../../Object/Actor/Charactor/Enemy/Boss/BossBase.h"
#include"../../../Object/Actor/Charactor/Player/PlayerBase.h"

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
	ActorManager* am = game_->GetActorManager();
	if (!am) return;
	auto* boss = dynamic_cast<BossBase*>(am->FindActorByKind(ENTITY_KIND::ENEMY));
	auto* player = dynamic_cast<PlayerBase*>(am->FindActorByKind(ENTITY_KIND::PLAYER));

	switch (phase_)
	{
	case PHASE::WAIT:
		// ボスとプレイヤーが出たら登場演出を始める
		if (!boss || !player || !cameraManager_) return;
		StartIntro(boss, player);
		phase_ = PHASE::INTRO;
		break;
	case PHASE::INTRO:
		// 登場カメラが終わると、CameraManager がいつものカメラへ補間で戻し始める
		if (!introCam_ || !introCam_->IsPlaying()) phase_ = PHASE::RETURN;
		break;
	case PHASE::RETURN:
		// 戻し切ったら戦闘開始
		if (cameraManager_ && cameraManager_->IsBlending()) return;
		if (boss) boss->StartBattle();
		if (player) player->SetInputLocked(false);
		phase_ = PHASE::FIGHT;
		break;
	default:
		break;
	}
}

void GameModeBoss::StartIntro(BossBase* boss, PlayerBase* player)
{
	player->SetInputLocked(true);

	// ボスの正面（プレイヤーのいる側）から、低い所で顔を見上げ、引きながら上がる
	const VECTOR bossPos = boss->GetTransform().pos;
	VECTOR dir = VSub(player->GetTransform().pos, bossPos);
	dir.y = 0.0f;
	dir = (VSquareSize(dir) > 0.0001f) ? VNorm(dir) : boss->GetTransform().GetForward();
	const VECTOR start = VAdd(bossPos, VAdd(VScale(dir, INTRO_START_DIST), VGet(0.0f, INTRO_START_HEIGHT, 0.0f)));
	const VECTOR end = VAdd(bossPos, VAdd(VScale(dir, INTRO_END_DIST), VGet(0.0f, INTRO_END_HEIGHT, 0.0f)));
	const VECTOR look = VAdd(bossPos, VGet(0.0f, INTRO_LOOK_HEIGHT, 0.0f));

	introCam_ = std::make_unique<EventPathVirtualCamera>(INTRO_CAM_PRIORITY);
	cameraManager_->AddCamera(introCam_.get());
	introCam_->Play(start, end, look, INTRO_SEC);
	cameraManager_->CutNextSwitch();	// 始まりは補間せず、すぐ登場カメラにする
}

void GameModeBoss::Exit(void)
{
	if (introCam_ && cameraManager_) cameraManager_->RemoveCamera(introCam_.get());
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
