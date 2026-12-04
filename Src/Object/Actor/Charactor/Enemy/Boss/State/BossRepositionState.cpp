#include "BossRepositionState.h"
#include<algorithm>
#include"../../../../../Common/AnimationController.h"
#include"../BossBase.h"
#include"BossIdleState.h"

void BossRepositionState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = true;
	canFlinch_ = false;
	const EnemyParam& p = enemy->GetParam();

	// 近いときだけ後ろも候補（左1:右1:後ろ2）
	const float dist = enemy->GetTargetDistance();
	const int backWeight = (dist >= 0.0f && dist < p.backOffDistance) ? 2 : 0;
	const int r = GetRand(2 + backWeight - 1);
	mode_ = (r == 0) ? MODE::LEFT : (r == 1) ? MODE::RIGHT : MODE::BACK;

	duration_ = p.repositionMinFrames + GetRand((std::max)(0, p.repositionMaxFrames - p.repositionMinFrames));

	const int t =
		mode_ == MODE::LEFT  ? (int)EnemyBase::ANIMATION_TYPE::LEFT_WALK :
		mode_ == MODE::RIGHT ? (int)EnemyBase::ANIMATION_TYPE::RIGHT_WALK :
		                       (int)EnemyBase::ANIMATION_TYPE::BACK_WALK;
	if (auto* anim = enemy->GetAnimationController())
	{
		anim->Play(anim->Has(t) ? t : (int)EnemyBase::ANIMATION_TYPE::WALK);
	}
}

void BossRepositionState::OnUpdate(EnemyBase* enemy)
{
	auto* boss = static_cast<BossBase*>(enemy);
	const EnemyParam& p = boss->GetParam();

	VECTOR to = boss->GetToTarget();
	to.y = 0.0f;
	// 時間切れ・対象なし（プレイヤー死亡含む）→ Idle
	if (stateFrame_ >= duration_ || boss->GetTargetDistance() < 0.0f || VSquareSize(to) < 0.0001f)
	{
		boss->ChangeState<BossIdleState>();
		return;
	}

	const VECTOR fwd = VNorm(to);
	boss->FaceTo(fwd, p.turnRate);	// 常に対象を向く

	VECTOR move;
	if (mode_ == MODE::BACK)
	{
		move = VScale(fwd, -p.backSpeed);
	}
	else
	{
		// 対象を中心に回り込む（右 = 上方向×前方向）。アニメと逆なら符号を入れ替える
		const VECTOR right = VNorm(VCross(VGet(0.0f, 1.0f, 0.0f), fwd));
		move = VScale(right, mode_ == MODE::RIGHT ? p.strafeSpeed : -p.strafeSpeed);
	}
	boss->GetMoveMent().SetInputMovePow(move);
}
