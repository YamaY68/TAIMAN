#pragma once
#include "../../CommonState/EnemyStateBase.h"

//ボスガード：予約したガード技。一定時間防ぐ（被弾はEnemyBase::TakeDamageで無効化）。終了で位置取りへ。怯まない
class BossGuardState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
	void OnExit(EnemyBase* enemy) override;
private:
	int duration_ = 0;
};
