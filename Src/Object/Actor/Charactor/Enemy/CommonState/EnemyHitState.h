#pragma once
#include "EnemyStateBase.h"

//被弾硬直：アニメーション終了で待機へ
class EnemyHitState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
};
