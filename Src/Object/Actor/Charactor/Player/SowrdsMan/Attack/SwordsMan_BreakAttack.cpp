#include "SwordsMan_BreakAttack.h"
#include<cmath>
#include"../../PlayerBase.h"
#include"../../../Enemy/EnemyBase.h"
#include"../../../../../Common/AnimationController.h"
#include"../../State/IdleState.h"

void SwordsMan_BreakAttack::Enter(ActorBase* owner)
{
	isLoop_ = false;
	stateFrame_ = 0;
	isAttacking_ = false;

	auto* player = static_cast<PlayerBase*>(owner);
	EnemyBase* target = player->FindRushTarget(SEARCH_RANGE);
	if (!target || !target->IsBreaking())
	{
		owner->ChangeState<IdleState>();
		return;
	}
	targetId_ = target->GetEntityID();
	if (auto* anim = owner->GetAnimationController())
	{
		anim->Play((int)PlayerBase::ANIMATION_TYPE::RUN);
	}
}

void SwordsMan_BreakAttack::HandleInput(ActorBase* owner)
{
}

void SwordsMan_BreakAttack::Update(ActorBase* owner)
{
	auto* anim = owner->GetAnimationController();
	if (!anim)
	{
		owner->ChangeState<IdleState>();
		return;
	}
	if (isAttacking_)
	{
		if (anim->IsEnd()) owner->ChangeState<IdleState>();
		return;
	}

	// 毎フレームIDで引き直す（消えた敵を指さないように）
	auto* player = static_cast<PlayerBase*>(owner);
	auto* target = dynamic_cast<EnemyBase*>(player->GetActorById(targetId_));
	if (!target)
	{
		owner->ChangeState<IdleState>();
		return;
	}

	Transform& t = owner->GetTransform();
	VECTOR face = VSub(target->GetTransform().pos, t.pos);
	face.y = 0.0f;
	if (VSquareSize(face) > 0.0001f)
	{
		t.quaRot = Quaternion::Euler(VGet(0.0f, atan2f(face.x, face.z), 0.0f));
	}

	// 敵の手前まで高速移動し、着いたら攻撃
	VECTOR to = VSub(target->GetApproachPoint(t.pos, APPROACH_DIST), t.pos);
	to.y = 0.0f;
	const float dist = VSize(to);
	if (dist <= DASH_SPEED || stateFrame_ >= DASH_MAX_FRAMES)
	{
		if (dist <= DASH_SPEED) owner->GetMoveMent().AddFrameMovePow(to);
		isAttacking_ = true;
		anim->Play((int)PlayerBase::ANIMATION_TYPE::BREAK_ATTACK, false, true);
		return;
	}
	owner->GetMoveMent().AddFrameMovePow(VScale(VNorm(to), DASH_SPEED));
}

void SwordsMan_BreakAttack::Exit(ActorBase* owner)
{
}
