#pragma once
#include "EnemyStateBase.h"

//ブレイク攻撃を受けた：大きく怯む。終了で待機へ（体幹は受けた時点で完全回復済み）
class EnemyBreakHitState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
};
