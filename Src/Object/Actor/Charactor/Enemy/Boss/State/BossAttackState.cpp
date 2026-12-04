#include "BossAttackState.h"
#include"../../../../../Common/AnimationController.h"
#include"../BossBase.h"
#include"BossRepositionState.h"

namespace
{
	void PlayStep(BossBase* boss, int animType)
	{
		// 各段の開始時に対象の方を向く（段の途中は向きを固定）
		boss->FaceTo(boss->GetToTarget(), 1.0f);
		if (auto* anim = boss->GetAnimationController())
		{
			anim->Play(animType, false, true);
		}
	}
}

void BossAttackState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = false;
	canFlinch_ = false;
	comboIndex_ = 0;
	finished_ = false;

	auto* boss = static_cast<BossBase*>(enemy);
	const BossAttack* attack = boss->GetCurrentAttack();
	if (!attack)
	{
		finished_ = true;
		return;
	}
	PlayStep(boss, attack->combo[0]);
}

void BossAttackState::OnUpdate(EnemyBase* enemy)
{
	auto* boss = static_cast<BossBase*>(enemy);
	boss->UpdateJumpMove();	// ジャンプ攻撃の接近（JumpMove区間のみ）
	const BossAttack* attack = boss->GetCurrentAttack();
	auto* anim = boss->GetAnimationController();

	if (!finished_ && attack && anim && !anim->IsEnd()) return;

	// 次の段へ
	if (!finished_ && attack && ++comboIndex_ < (int)attack->combo.size())
	{
		PlayStep(boss, attack->combo[comboIndex_]);
		return;
	}
	// 攻撃後は必ず位置取りを挟む（攻撃→攻撃を防ぐ）
	boss->ChangeState<BossRepositionState>();
}

void BossAttackState::OnExit(EnemyBase* enemy)
{
	// 最後まで出し切っても、被弾やブレイクで中断されても、ここでクールダウン開始
	auto* boss = static_cast<BossBase*>(enemy);
	boss->ResetJumpMove();
	boss->EndCounterBulletTime();	// 中断されてもスローを残さない
	boss->FinishCurrentAttack();
}
