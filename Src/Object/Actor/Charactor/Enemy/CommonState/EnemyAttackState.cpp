#include "EnemyAttackState.h"
#include"../../../../Common/AnimationController.h"
#include"EnemyIdleState.h"

void EnemyAttackState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = false;
	// UŒ‚ŠJŽnŽž‚É‘ÎÛ‚Ì•û‚ðŒü‚­iUŒ‚’†‚ÍŒü‚«‚ðŒÅ’èj
	enemy->FaceTo(enemy->GetToTarget(), 1.0f);
	if (auto* anim = enemy->GetAnimationController())
	{
		anim->Play((int)EnemyBase::ANIMATION_TYPE::ATTACK, false, true);
	}
}

void EnemyAttackState::OnUpdate(EnemyBase* enemy)
{
	auto* anim = enemy->GetAnimationController();
	if (!anim || anim->IsEnd())
	{
		enemy->StartAttackCooldown();
		enemy->ChangeState<EnemyIdleState>();
	}
}
