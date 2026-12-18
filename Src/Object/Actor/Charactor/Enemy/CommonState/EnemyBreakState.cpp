#include "EnemyBreakState.h"
#include"../../../../Common/AnimationController.h"
#include"../../../../../Manager/Sound/SoundManager.h"

void EnemyBreakState::OnEnter(EnemyBase* enemy)
{
	SoundManager::PlaySE(SE::BOSS_BREAK);
	isLoop_ = false;
	canFlinch_ = false;
	if (auto* anim = enemy->GetAnimationController())
	{
		anim->Play((int)EnemyBase::ANIMATION_TYPE::BREAK, false, true);
	}
}

void EnemyBreakState::OnUpdate(EnemyBase* enemy)
{
	auto* anim = enemy->GetAnimationController();

	// 崩れるモーションが終わったらスタンのループへ（未登録ならBREAKの最後のポーズのまま）
	if (anim && anim->GetPlayType() == (int)EnemyBase::ANIMATION_TYPE::BREAK && anim->IsEnd()
		&& anim->Has((int)EnemyBase::ANIMATION_TYPE::STUN))
	{
		anim->Play((int)EnemyBase::ANIMATION_TYPE::STUN, true);
	}

	// ブレイク攻撃を受けずに時間切れ → 回復して待機へ
	// （ブレイク攻撃を受けたときの遷移はEnemyBase::ApplyPosture）
	const EnemyParam& p = enemy->GetParam();
	if (stateFrame_ >= p.breakFrames)
	{
		enemy->RestorePostureRate(p.breakTimeoutRestoreRate);
		enemy->ReturnToIdle();
	}
}
