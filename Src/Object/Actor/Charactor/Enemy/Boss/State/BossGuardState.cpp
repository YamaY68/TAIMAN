#include "BossGuardState.h"
#include<algorithm>
#include"../../../../../Common/AnimationController.h"
#include"../BossBase.h"
#include"BossRepositionState.h"

void BossGuardState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = true;
	canFlinch_ = false;
	const EnemyParam& p = enemy->GetParam();
	duration_ = p.guardMinFrames + GetRand((std::max)(0, p.guardMaxFrames - p.guardMinFrames));
	if (auto* anim = enemy->GetAnimationController())
	{
		const int t = (int)EnemyBase::ANIMATION_TYPE::GUARD;
		anim->Play(anim->Has(t) ? t : (int)EnemyBase::ANIMATION_TYPE::IDLE);
	}
}

void BossGuardState::OnUpdate(EnemyBase* enemy)
{
	auto* boss = static_cast<BossBase*>(enemy);
	boss->FaceTo(boss->GetToTarget(), boss->GetParam().turnRate);
	if (stateFrame_ >= duration_)
	{
		boss->ChangeState<BossRepositionState>();
	}
}

void BossGuardState::OnExit(EnemyBase* enemy)
{
	// ガードのクールダウン開始（被弾・ブレイクで中断されても）
	static_cast<BossBase*>(enemy)->FinishCurrentAttack();
}
