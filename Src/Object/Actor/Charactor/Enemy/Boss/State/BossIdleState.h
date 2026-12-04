#pragma once
#include "../../CommonState/EnemyStateBase.h"

//ボス待機：一定時間待ってから技を予約→射程内なら攻撃/ガード、射程外なら移動。被弾で怯むのはこのステートだけ
class BossIdleState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
private:
	int waitFrames_ = 0;	// 待ち時間（攻撃前の溜めも兼ねる）
};
