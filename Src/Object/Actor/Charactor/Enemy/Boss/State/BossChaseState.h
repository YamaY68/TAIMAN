#pragma once
#include "../../CommonState/EnemyStateBase.h"

//ボス移動：予約した技の射程へ移動（遠ければ前進、近すぎれば後退）。射程に入ればIdleへ。怯まない
class BossChaseState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
private:
	bool isBack_ = false;	// 後退中か
};
