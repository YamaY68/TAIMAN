#include "BossIntroState.h"
#include"../../../../../Common/AnimationController.h"
#include"../BossBase.h"
#include"BossIdleState.h"

void BossIntroState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = true;
	canFlinch_ = false;
	isIdle_ = false;
	auto* boss = static_cast<BossBase*>(enemy);
	if (auto* anim = enemy->GetAnimationController())
	{
		const int intro = boss->GetIntroAnim();
		if (intro >= 0)
		{
			anim->Play(intro, false, true);		// 威嚇（1回だけ）
		}
		else
		{
			anim->Play((int)EnemyBase::ANIMATION_TYPE::IDLE);	// 登場アニメが無いボスは待機のまま
			isIdle_ = true;
		}
	}
}

void BossIntroState::OnUpdate(EnemyBase* enemy)
{
	auto* boss = static_cast<BossBase*>(enemy);

	// プレイヤーの方を向いたまま（登場カメラはボスの正面から映す）
	if (boss->GetTargetDistance() >= 0.0f)
	{
		boss->FaceTo(boss->GetToTarget(), 1.0f);
	}

	// 威嚇が終わったら待機アニメで待つ
	auto* anim = enemy->GetAnimationController();
	if (!isIdle_ && anim && anim->IsEnd())
	{
		anim->Play((int)EnemyBase::ANIMATION_TYPE::IDLE);
		isIdle_ = true;
	}

	// 戦闘開始（GameModeBoss から）
	if (boss->IsBattleStarted())
	{
		boss->ChangeState<BossIdleState>();
	}
}
