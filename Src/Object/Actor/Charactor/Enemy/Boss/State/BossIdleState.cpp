#include "BossIdleState.h"
#include<algorithm>
#include"../../../../../Common/AnimationController.h"
#include"../BossBase.h"
#include"BossChaseState.h"
#include"BossAttackState.h"
#include"BossGuardState.h"
#include"BossRepositionState.h"

namespace
{
	// 予約した技を開始（攻撃かガード）
	void StartCurrentAttack(BossBase* boss)
	{
		if (boss->GetCurrentAttack()->type == BossAttack::TYPE::GUARD)
		{
			boss->ChangeState<BossGuardState>();
		}
		else
		{
			boss->ChangeState<BossAttackState>();
		}
	}
}

void BossIdleState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = true;
	canFlinch_ = true;
	const EnemyParam& p = enemy->GetParam();
	// 技を確定済み（射程に入った直後）なら短い溜め、それ以外は通常の待ち
	waitFrames_ = static_cast<BossBase*>(enemy)->IsAttackCommitted()
		? p.attackWindupFrames
		: p.idleMinFrames + GetRand((std::max)(0, p.idleMaxFrames - p.idleMinFrames));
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

	// 確定済みなら射程外に出ていても出す
	if (boss->IsAttackCommitted() && boss->GetCurrentAttack())
	{
		StartCurrentAttack(boss);
		return;
	}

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
	StartCurrentAttack(boss);
}
