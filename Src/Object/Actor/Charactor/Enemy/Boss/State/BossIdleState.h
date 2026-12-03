#pragma once
#include "../../CommonState/EnemyStateBase.h"

//ボス待機：技が選べれば攻撃、遠ければ追跡。被弾で怯むのはこのステートだけ
class BossIdleState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
};
