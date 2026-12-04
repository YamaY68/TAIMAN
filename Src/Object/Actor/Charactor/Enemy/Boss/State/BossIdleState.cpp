#include "BossIdleState.h"
#include<algorithm>
#include"../../../../../Common/AnimationController.h"
#include"../BossBase.h"
#include"BossChaseState.h"
#include"BossAttackState.h"
#include"BossGuardState.h"
#include"BossRepositionState.h"

void BossIdleState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = true;
	canFlinch_ = true;
	const EnemyParam& p = enemy->GetParam();
	waitFrames_ = p.idleMinFrames + GetRand((std::max)(0, p.idleMaxFrames - p.idleMinFrames));
	if (auto* anim = enemy->GetAnimationController())
	{
		anim->Play((int)EnemyBase::ANIMATION_TYPE::IDLE);
	}
}

void BossIdleState::OnUpdate(EnemyBase* enemy)
{
	auto* boss = static_cast<BossBase*>(enemy);
	const float dist = boss->GetTargetDistance();
	if (dist < 0.0f) return;	// 対象なし（プレイヤー死亡含む）

	const EnemyParam& p = boss->GetParam();
	if (dist > p.searchRange) return;

	boss->FaceTo(boss->GetToTarget(), p.turnRate);
	if (stateFrame_ < waitFrames_) return;	// 待機（攻撃前の溜めも兼ねる）

	// 技を予約していなければ選ぶ。選べなければ位置取り
	if (!boss->GetCurrentAttack() && !boss->SelectNextAttack())
	{
		boss->ChangeState<BossRepositionState>();
		return;
	}
	// 射程外なら射程へ移動
	if (!boss->IsInAttackRange(dist))
	{
		boss->ChangeState<BossChaseState>();
		return;
	}
	// 射程内：攻撃かガード
	if (boss->GetCurrentAttack()->type == BossAttack::TYPE::GUARD)
	{
		boss->ChangeState<BossGuardState>();
	}
	else
	{
		boss->ChangeState<BossAttackState>();
	}
}
