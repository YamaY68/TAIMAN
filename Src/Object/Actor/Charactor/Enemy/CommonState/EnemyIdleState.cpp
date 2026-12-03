#include "EnemyIdleState.h"
#include"../../../../Common/AnimationController.h"
#include"EnemyChaseState.h"
#include"EnemyAttackState.h"

void EnemyIdleState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = true;
	if (auto* anim = enemy->GetAnimationController())
	{
		anim->Play((int)EnemyBase::ANIMATION_TYPE::IDLE);
	}
}

void EnemyIdleState::OnUpdate(EnemyBase* enemy)
{
	const float dist = enemy->GetTargetDistance();
	if (dist < 0.0f) return;	// 対象なし

	const EnemyParam& p = enemy->GetParam();
	if (dist > p.searchRange) return;

	if (dist <= p.attackRange)
	{
		// 攻撃範囲内：向きを合わせつつ、クールダウン明けなら攻撃
		enemy->FaceTo(enemy->GetToTarget(), p.turnRate);
		if (enemy->CanAttack())
		{
			enemy->ChangeState<EnemyAttackState>();
		}
		return;
	}
	enemy->ChangeState<EnemyChaseState>();
}
