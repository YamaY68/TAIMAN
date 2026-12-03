#pragma once
#include "EnemyStateBase.h"

//’ÇÕF‘ÎÛ‚Ì•û‚ğŒü‚¢‚Ä•à‚¢‚Ä‹ß‚Ã‚­
class EnemyChaseState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
};
