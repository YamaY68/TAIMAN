#include "EnemyChaseState.h"
#include"../../../../Common/AnimationController.h"
#include"EnemyIdleState.h"

void EnemyChaseState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = true;
	if (auto* anim = enemy->GetAnimationController())
	{
		anim->Play((int)EnemyBase::ANIMATION_TYPE::WALK);
	}
}

void EnemyChaseState::OnUpdate(EnemyBase* enemy)
{
	const float dist = enemy->GetTargetDistance();
	const EnemyParam& p = enemy->GetParam();

	// 見失った、または攻撃範囲に入ったら待機へ（攻撃の判断は待機側）
	if (dist < 0.0f || dist > p.searchRange || dist <= p.attackRange)
	{
		enemy->ChangeState<EnemyIdleState>();
		return;
	}

	const VECTOR dir = VNorm(enemy->GetToTarget());
	enemy->FaceTo(dir, p.turnRate);
	enemy->GetMoveMent().SetInputMovePow(VScale(dir, p.moveSpeed));
}
