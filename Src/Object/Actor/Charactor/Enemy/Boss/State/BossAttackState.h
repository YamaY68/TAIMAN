#pragma once
#include "../../CommonState/EnemyStateBase.h"

//ボス攻撃：選んだ技のcomboを順番に再生。怯まない（バレットタイム中は除く）
class BossAttackState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
	void OnExit(EnemyBase* enemy) override;
private:
	int comboIndex_ = 0;
	bool finished_ = false;
};
