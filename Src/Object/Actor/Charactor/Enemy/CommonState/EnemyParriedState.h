#pragma once
#include "EnemyStateBase.h"

//パリィされた：よろける。終了で待機へ
class EnemyParriedState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
};
