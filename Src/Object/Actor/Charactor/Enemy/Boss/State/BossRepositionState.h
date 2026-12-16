#pragma once
#include "../../CommonState/EnemyStateBase.h"

//ボス位置取り：攻撃後や技が選べないときに左右・後ろへ移動。対象を向いたまま一定時間でIdleへ。怯まない
class BossRepositionState :
	public EnemyStateBase
{
public:
	enum class MODE { LEFT, RIGHT, BACK };
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
private:
	MODE mode_ = MODE::LEFT;
	int duration_ = 0;
};
