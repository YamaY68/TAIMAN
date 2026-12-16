#pragma once
#include "../../CommonState/EnemyStateBase.h"

//ボス回避（ガード反撃）：無敵。開始で反撃スロー、終了で反撃技（ジャンプ攻撃）へ
class BossEvadeState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
};
