#include "EnemyBreakState.h"
#include"../../../../Common/AnimationController.h"

void EnemyBreakState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = false;
	canFlinch_ = false;
	if (auto* anim = enemy->GetAnimationController())
	{
		anim->Play((int)EnemyBase::ANIMATION_TYPE::BREAK, false, true);
	}
}

void EnemyBreakState::OnUpdate(EnemyBase* enemy)
{
	auto* anim = enemy->GetAnimationController();
	if (!anim || anim->IsEnd())
	{
		enemy->RestorePosture();
		enemy->ReturnToIdle();
	}
}
