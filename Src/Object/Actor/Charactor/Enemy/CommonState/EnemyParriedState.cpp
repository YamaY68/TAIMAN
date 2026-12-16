#include "EnemyParriedState.h"
#include"../../../../Common/AnimationController.h"

void EnemyParriedState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = false;
	canFlinch_ = false;	// ‚æ‚ë‚¯‚ÍÅŒã‚Ü‚ÅŒ©‚¹‚é
	if (auto* anim = enemy->GetAnimationController())
	{
		anim->Play((int)EnemyBase::ANIMATION_TYPE::PARRIED, false, true);
	}
}

void EnemyParriedState::OnUpdate(EnemyBase* enemy)
{
	auto* anim = enemy->GetAnimationController();
	if (!anim || anim->IsEnd())
	{
		enemy->ReturnToIdle();
	}
}
