#include "EnemyBreakState.h"
#include"../../../../Common/AnimationController.h"

void EnemyBreakState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = false;
	canFlinch_ = false;
	if (auto* anim = enemy->GetAnimationController())
	{
		anim->Play((int)EnemyBase::ANIMATION_TYPE::BREAK, false, true);
	}
}

void EnemyBreakState::OnUpdate(EnemyBase* enemy)
{
	// ブレイク攻撃を受けずに時間切れ → 回復して待機へ
	// （ブレイク攻撃を受けたときの遷移はEnemyBase::ApplyPosture）
	const EnemyParam& p = enemy->GetParam();
	if (stateFrame_ >= p.breakFrames)
	{
		enemy->RestorePostureRate(p.breakTimeoutRestoreRate);
		enemy->ReturnToIdle();
	}
}
