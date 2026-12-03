#pragma once
#include "EnemyStateBase.h"

//‘Ò‹@FUŒ‚”ÍˆÍ“à‚È‚çUŒ‚Aõ“G”ÍˆÍ“à‚È‚ç’ÇÕ‚Ö
class EnemyIdleState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
};
