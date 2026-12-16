#pragma once
#include "EnemyStateBase.h"

//死亡：行動停止。死亡アニメ終了でActorDeathEndEventを通知し、除去される
class EnemyDeathState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
};
