#include "BattleEventHandler.h"
#include"../EventManager.h"
#include"../Events.h"
#include"../../../Object/Manager/TimeManager/TimeManager.h"
#include"../../../Object/Actor/Camera/CameraManager.h"

void BattleEventHandler::Init(GameContext* context)
{
	auto& ev = EventManager::GetInstance();
	ev.Subscribe<BulletTimeEvent>(this, [this](const BulletTimeEvent& e) {
		if (timeManager_)timeManager_->StartBulletTime(e.duration_, e.timeScale_);
		});
	ev.Subscribe<BulletTimeExtendEvent>(this, [this](const BulletTimeExtendEvent& e) {
		if (timeManager_)timeManager_->ExtendBulletTime(e.duration_);
		});
	ev.Subscribe<BulletTimeEndEvent>(this, [this](const BulletTimeEndEvent& e) {
		if (timeManager_)timeManager_->EndBulletTime();
		});
}

void BattleEventHandler::Release(void)
{
	EventManager::GetInstance().Unsubscribe(this);
}
