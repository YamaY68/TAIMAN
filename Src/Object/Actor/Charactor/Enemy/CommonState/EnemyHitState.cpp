#include "EnemyHitState.h"
#include"../../../../Common/AnimationController.h"
#include"EnemyIdleState.h"

void EnemyHitState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = false;
	if (auto* anim = enemy->GetAnimationController())
	{
		// d’¼’†‚ÌÄ”í’e‚Å‚àÅ‰‚©‚çÄ¶‚µ’¼‚·
		anim->Play((int)EnemyBase::ANIMATION_TYPE::HIT, false, true);
	}
}

void EnemyHitState::OnUpdate(EnemyBase* enemy)
{
	auto* anim = enemy->GetAnimationController();
	if (!anim || anim->IsEnd())
	{
		enemy->ChangeState<EnemyIdleState>();
	}
}
