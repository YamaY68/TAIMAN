#include "BossIdleState.h"
#include"../../../../../Common/AnimationController.h"
#include"../BossBase.h"
#include"BossChaseState.h"
#include"BossAttackState.h"

void BossIdleState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = true;
	canFlinch_ = true;
	if (auto* anim = enemy->GetAnimationController())
	{
		anim->Play((int)EnemyBase::ANIMATION_TYPE::IDLE);
	}
}

void BossIdleState::OnUpdate(EnemyBase* enemy)
{
	auto* boss = static_cast<BossBase*>(enemy);
	const float dist = boss->GetTargetDistance();
	if (dist < 0.0f) return;	// 対象なし

	const EnemyParam& p = boss->GetParam();
	if (dist > p.searchRange) return;

	if (boss->SelectAttack(dist))
	{
		boss->ChangeState<BossAttackState>();
		return;
	}
	if (dist > p.attackRange)
	{
		boss->ChangeState<BossChaseState>();
		return;
	}
	// 近いがクールダウン中：向きだけ合わせる
	boss->FaceTo(boss->GetToTarget(), p.turnRate);
}
