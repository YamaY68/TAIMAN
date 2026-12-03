#pragma once
#include "EnemyStateBase.h"

//体幹ブレイク：大きく怯む。終了で体幹を回復して待機へ
class EnemyBreakState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
};
