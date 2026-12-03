#pragma once
#include "../../CommonState/EnemyStateBase.h"

//ボス追跡：歩きながら技が選べれば攻撃（遠距離技など）。怯まない
class BossChaseState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
};
