#include "BossEvadeState.h"
#include"../../../../../Common/AnimationController.h"
#include"../BossBase.h"
#include"BossAttackState.h"

void BossEvadeState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = false;
	canFlinch_ = false;
	auto* boss = static_cast<BossBase*>(enemy);
	boss->FaceTo(boss->GetToTarget(), 1.0f);
	boss->StartCounterBulletTime();
	if (auto* anim = boss->GetAnimationController())
	{
		anim->Play((int)EnemyBase::ANIMATION_TYPE::EVADE, false, true);
	}
}

void BossEvadeState::OnUpdate(EnemyBase* enemy)
{
	auto* boss = static_cast<BossBase*>(enemy);
	auto* anim = boss->GetAnimationController();
	if (anim && !anim->IsEnd()) return;

	// 回避→反撃技（スローは継続。Notify "BulletTimeEnd" で解除）
	boss->ForceCounterAttack();
	boss->ChangeState<BossAttackState>();
}
