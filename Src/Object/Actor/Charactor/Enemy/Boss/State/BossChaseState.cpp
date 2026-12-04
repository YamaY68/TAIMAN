#include "BossChaseState.h"
#include"../../../../../Common/AnimationController.h"
#include"../BossBase.h"
#include"BossIdleState.h"

void BossChaseState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = true;
	canFlinch_ = false;
	isBack_ = false;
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
	const BossAttack* a = boss->GetCurrentAttack();

	// 対象なし・予約なし → Idle
	if (dist < 0.0f || dist > p.searchRange || !a)
	{
		boss->ChangeState<BossIdleState>();
		return;
	}
	// 射程に入った：技を確定してIdle（短い溜め）へ。確定後は射程外に出ても出す
	if (boss->IsInAttackRange(dist))
	{
		boss->SetAttackCommitted(true);
		boss->ChangeState<BossIdleState>();
		return;
	}
	// 射程に入れない：予約を取り消して選び直し
	if (stateFrame_ >= p.approachTimeoutFrames)
	{
		boss->CancelCurrentAttack();
		boss->ChangeState<BossIdleState>();
		return;
	}

	const VECTOR dir = VNorm(boss->GetToTarget());
	boss->FaceTo(dir, p.turnRate);

	// 遠ければ前進、近すぎれば後退（アニメも切り替え）
	const bool back = dist < a->minRange;
	if (back != isBack_)
	{
		isBack_ = back;
		if (auto* anim = boss->GetAnimationController())
		{
			const int t = back ? (int)EnemyBase::ANIMATION_TYPE::BACK_WALK : (int)EnemyBase::ANIMATION_TYPE::WALK;
			anim->Play(anim->Has(t) ? t : (int)EnemyBase::ANIMATION_TYPE::WALK);
		}
	}
	boss->GetMoveMent().SetInputMovePow(VScale(dir, back ? -p.backSpeed : p.moveSpeed));
}
