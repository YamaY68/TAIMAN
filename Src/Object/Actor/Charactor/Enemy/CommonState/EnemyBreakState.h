#pragma once
#include "EnemyStateBase.h"

//体幹ブレイク（スタン）：breakFramesの間ブレイク攻撃を受け付ける。時間切れで回復して待機へ
class EnemyBreakState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
};
