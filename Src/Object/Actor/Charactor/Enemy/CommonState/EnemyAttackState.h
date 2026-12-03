#pragma once
#include "EnemyStateBase.h"

//攻撃：攻撃判定はNotify("Attack")から出る。終了で待機へ
class EnemyAttackState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
};
