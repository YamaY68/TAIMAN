#include "SceneGame.h"
#include"../../Manager/Scene/SceneManager.h"
#include"../../Manager/Input/KeyManager.h"

#include"../../Manager/Collision/CollisionManager.h"
#include"../../Manager/Event/EventManager.h"
#include"../../Manager/Event/Events.h"

#include"../../Manager/Event/Handler/Handlers.h"

#include"../../Object/Factory/FactoryManager.h"
#include"../../Object/Manager/ActorManager/ActorManager.h"
#include"../../Object/Manager/TimeManager/TimeManager.h"
#include"../../Object/Actor/Camera/CameraManager.h"

#include"../../Object/Actor/Camera/PlayerFollowVirtualCamera.h"
#include"../../Object/Actor/Camera/DebugFreeVirtualCamera.h"


#include"Game/GameModeBase.h"
#include"Game/GameModeBoss.h"

#include"../../Object/Actor/AttackObject/AttackObject.h"

SceneGame::SceneGame(void)
{
}

SceneGame::~SceneGame(void)
{
}

void SceneGame::SubLoad(void)
{
	cameraManager_ = std::make_unique<CameraManager>();
	actorManager_ = std::make_unique<ActorManager>();
	factoryManager_ = std::make_unique<FactoryManager>(cameraManager_.get());
	collisionManager_ = std::make_unique<CollisionManager>();
	timeManager_ = std::make_unique<TimeManager>();
	actorManager_->SetCollisionManager(collisionManager_.get());
	eventHandlers_.push_back(std::make_unique<BattleEventHandler>(timeManager_.get(), cameraManager_.get()));
	eventHandlers_.push_back(std::make_unique<CameraEventHandler>(actorManager_.get(), cameraManager_.get()));
	ChangeMode(std::make_unique<GameModeBoss>(this));
}


void SceneGame::SubInit(void)
{
	cameraManager_->ApplyDxLib();
	SceneManager::GetInstance().SetGameResult(SceneManager::GameResult::NONE);
	isResultShown_ = false;
	for (auto& handler : eventHandlers_)
	{
		handler->Init(nullptr);
	}
}

void SceneGame::SubUpdate(void)
{
	timeManager_->Update();
	float timeScale = timeManager_->GetTimeScale();
	actorManager_->Update(timeScale);
	collisionManager_->Update();
	actorManager_->PostUpdate();
	cameraManager_->Update();

	// テスト：Zキーでプレイヤーの前に攻撃を出す
	if (CheckHitKey(KEY_INPUT_Z))
	{
		if (ActorBase* player = actorManager_->FindActorByKind(ENTITY_KIND::PLAYER))
		{
			AttackParam p;
			actorManager_->RegisterActor(std::make_unique<AttackObject>(
				player->GetEntityID(), actorManager_.get(), p, ColliderLayer::PLAYER_ATTACK));
		}
	}

	if (currentMode_)
	{
		currentMode_->Update();

		// 決着したらポーズ画面をリザルトとして出す（ゲームは止まる）
		if (currentMode_->IsFinished() && !isResultShown_)
		{
			isResultShown_ = true;
			auto& sm = SceneManager::GetInstance();
			sm.SetGameResult(currentMode_->IsCleared()
				? SceneManager::GameResult::CLEAR : SceneManager::GameResult::FAILED);
			sm.PushScene(SCENE_ID::PAUSE);
			return;
		}
	}


	if (KEY::GetInstance().GetInfo(KEY::KEY_TYPE::DEBUG_KEY_0).down)
	{
		SceneManager::GetInstance().ChangeScene(SCENE_ID::GAMEOVER);
	}

	// 溜めたイベント（死亡アニメ終了など）を最後に発行
	EventManager::GetInstance().Flush();
}

void SceneGame::SubDraw(void)
{
	cameraManager_->ApplyDxLib();

	actorManager_->Draw();

	UpdateEffekseer3D();
	DrawEffekseer3D();

	DrawFormatString(0, 0, 0xffffff, "Game");

#ifdef _DEBUG
	if (timeManager_->IsBulletTime())
	{
		DrawFormatString(0, 240, GetColor(0, 220, 255), "BulletTime: ON  remain %.0ff  x%.2f",
			timeManager_->GetBulletTimer(), timeManager_->GetTimeScale());
	}
	else
	{
		DrawFormatString(0, 240, 0xffffff, "BulletTime: OFF");
	}
#endif
}

void SceneGame::SubRelease(void)
{
	// 溜まったイベントは破棄（解放済みの相手に届かないように）
	EventManager::GetInstance().ClearQueue();
	for (auto& handler : eventHandlers_)
	{
		handler->Release();
	}
	eventHandlers_.clear();
	if (currentMode_)
	{
		currentMode_->Exit();
		currentMode_.reset();
	}

	if (actorManager_)     actorManager_->Release();
	if (collisionManager_) collisionManager_->Clear();
	if (factoryManager_)   factoryManager_->Clear();
}

void SceneGame::ChangeMode(std::unique_ptr<GameModeBase> nextMode)
{
	if (currentMode_)
	{
		currentMode_->Exit();
	}
	currentMode_ = std::move(nextMode);
	if (currentMode_)
	{
		currentMode_->SetCameraManager(cameraManager_.get());
		currentMode_->Enter();
	}
}