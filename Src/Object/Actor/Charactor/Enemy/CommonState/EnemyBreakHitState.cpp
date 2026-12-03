#include "EnemyBreakHitState.h"
#include"../../../../Common/AnimationController.h"

void EnemyBreakHitState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = false;
	canFlinch_ = false;
	if (auto* anim = enemy->GetAnimationController())
	{
		anim->Play((int)EnemyBase::ANIMATION_TYPE::BREAK_HIT, false, true);
	}
}

void EnemyBreakHitState::OnUpdate(EnemyBase* enemy)
{
	auto* anim = enemy->GetAnimationController();
	if (!anim || anim->IsEnd())
	{
		enemy->ReturnToIdle();
	}
}
