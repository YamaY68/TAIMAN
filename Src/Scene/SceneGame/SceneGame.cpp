#include "SceneGame.h"
#include"../../Manager/Scene/SceneManager.h"
#include"../../Manager/Input/KeyManager.h"
#include"../../Application.h"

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
#include"../../Object/Actor/Stage/StageBoundary/StageBoundary.h"
#include"../../Manager/Effect/EffectManager.h"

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
	eventHandlers_.push_back(std::make_unique<SkyEventHandler>());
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
	EffectManager::GetInstance().Clear();
	EffectManager::GetInstance().StartAmbient(EFFECT::MIASMA, 35.0f, 1500.0f, 30.0f);	// 床から湧くもや

	// フォグ（空間だけ。キャラとエフェクトにはかからない。SubRelease で止める）
	sk::FogSettings& fog = SceneManager::GetInstance().GetRenderer().Fog();
	fog.enabled = true;
	// 色は SkyEventHandler（空の種類ごと）
	fog.start = 100.0f;
	fog.end = 1200.0f;
	fog.maxAmount = 0.9f;
	fog.heightTop = 150.0f;		// 床（上面 y=30）の少し上まで
	fog.heightRange = 120.0f;
	fog.heightAmount = 0.75f;
}

void SceneGame::SubUpdate(void)
{
	// 操作方法の表示切替
	if (KEY::GetInstance().GetInfo(KEY::KEY_TYPE::TAB).down)
	{
		isShowControls_ = !isShowControls_;
	}

	timeManager_->Update();
	float timeScale = timeManager_->GetTimeScale();
	actorManager_->Update(timeScale);
	collisionManager_->Update();
	StageBoundary::Apply(*actorManager_);	// ステージの外に出さない（見えない円の壁）
	actorManager_->PostUpdate();
	cameraManager_->Update();
	// エフェクト（アクターが動いた後に進める。付いていく物の位置がずれないように）
	if (ActorBase* player = actorManager_->FindActorByKind(ENTITY_KIND::PLAYER))
	{
		EffectManager::GetInstance().SetAmbientCenter(player->GetTransform().pos);	// もやはプレイヤーの周りに出す
	}
	EffectManager::GetInstance().Update(timeScale, actorManager_.get());
	for (auto& handler : eventHandlers_)
	{
		handler->Update();	// 空の切り替えなど
	}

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

bool SceneGame::SubPrepare3D(VECTOR& camPos)
{
	cameraManager_->ApplyDxLib();
	camPos = cameraManager_->GetCurrentState().position;
	return true;
}

void SceneGame::SubDraw3D(void)
{
	actorManager_->Draw3D();
	EffectManager::GetInstance().Draw3D();
}

bool SceneGame::SubGetShadowCenter(VECTOR& center)
{
	ActorBase* player = actorManager_->FindActorByKind(ENTITY_KIND::PLAYER);
	if (!player) return false;
	center = player->GetTransform().pos;
	return true;
}

#ifdef _DEBUG
void SceneGame::SubDrawDebug3D(void)
{
	actorManager_->DrawDebug3D();
}
#endif

void SceneGame::SubDraw(void)
{
	// Effekseer の更新と描画は SceneManager が行う（ここでも呼ぶと 2 倍速・2 重に描かれるため）
	actorManager_->DrawUI();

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

	DrawControls();
}

void SceneGame::DrawControls(void)
{
	if (!isShowControls_) return;

	static const char* LINES[] =
	{
		"操作方法（TABで表示切替）",
		"移動        : W A S D",
		"カメラ      : ← ↑ → ↓",
		"弱攻撃      : J",
		"強攻撃      : H",
		"回避        : K（タイミングよく回避でスロー）",
		"ガード      : L（押し続け）",
		"パリィ      : ガード中に J",
		"ロックオン  : I",
		"ラッシュ    : スロー中に J",
		"ブレイク攻撃: ブレイク中の敵の近くで J",
		"ポーズ      : ESC",
	};
	constexpr int LINE_H = 20;
	constexpr int MARGIN = 20;
	constexpr int PAD = 8;
	constexpr int WIDTH = 380;
	const int count = (int)(sizeof(LINES) / sizeof(LINES[0]));
	const int height = count * LINE_H + PAD * 2;
	const int left = MARGIN;
	const int top = Application::SCREEN_HEIGHT - MARGIN - height;

	// 半透明の背景
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 150);
	DrawBox(left, top, left + WIDTH, top + height, GetColor(0, 0, 0), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	for (int i = 0; i < count; i++)
	{
		const unsigned int color = (i == 0) ? GetColor(255, 220, 0) : GetColor(255, 255, 255);
		DrawString(left + PAD, top + PAD + i * LINE_H, LINES[i], color);
	}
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
	EffectManager::GetInstance().StopAmbient();
	SceneManager::GetInstance().GetRenderer().Fog().enabled = false;
	EffectManager::GetInstance().Clear();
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