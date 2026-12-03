#include "BossChaseState.h"
#include"../../../../../Common/AnimationController.h"
#include"../BossBase.h"
#include"BossIdleState.h"
#include"BossAttackState.h"

void BossChaseState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = true;
	canFlinch_ = false;
	if (auto* anim = enemy->GetAnimationController())
	{
		anim->Play((int)EnemyBase::ANIMATION_TYPE::WALK);
	}
}

void BossChaseState::OnUpdate(EnemyBase* enemy)
{
	auto* boss = static_cast<BossBase*>(enemy);
	const float dist = boss->GetTargetDistance();
	const EnemyParam& p = boss->GetParam();

	if (dist < 0.0f || dist > p.searchRange || dist <= p.attackRange)
	{
		boss->ChangeState<BossIdleState>();
		return;
	}

	// 歩きながらでも使える技があれば使う（飛びかかりなど）
	if (boss->SelectAttack(dist))
	{
		boss->ChangeState<BossAttackState>();
		return;
	}

	const VECTOR dir = VNorm(boss->GetToTarget());
	boss->FaceTo(dir, p.turnRate);
	boss->GetMoveMent().SetInputMovePow(VScale(dir, p.moveSpeed));
}
