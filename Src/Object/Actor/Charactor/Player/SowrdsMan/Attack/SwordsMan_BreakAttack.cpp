#include "SwordsMan_BreakAttack.h"
#include<cmath>
#include"../../PlayerBase.h"
#include"../../../Enemy/EnemyBase.h"
#include"../../../../../Common/AnimationController.h"
#include"../../State/IdleState.h"
#include"../SwordsMan.h"
#include"../../../../../../Manager/Event/EventManager.h"
#include"../../../../../../Manager/Event/Events.h"
#include"../../../../../../Manager/Sound/SoundManager.h"

void SwordsMan_BreakAttack::Enter(ActorBase* owner)
{
	isLoop_ = false;
	stateFrame_ = 0;
	isAttacking_ = false;
	isDirecting_ = false;

	auto* player = static_cast<PlayerBase*>(owner);
	EnemyBase* target = player->FindBreakTarget(SEARCH_RANGE);
	if (!target || !target->IsBreaking())
	{
		owner->ChangeState<IdleState>();
		return;
	}
	targetId_ = target->GetEntityID();
	SoundManager::PlaySE(SE::BREAK_CHARGE);

	// 突進速度：遠いほど速く（DASH_ARRIVE_FRAMES で着く）、最低 DASH_SPEED
	{
		VECTOR to = VSub(target->GetApproachPoint(owner->GetTransform().pos, APPROACH_DIST), owner->GetTransform().pos);
		to.y = 0.0f;
		const float need = VSize(to) / DASH_ARRIVE_FRAMES;
		dashSpeed_ = need > DASH_SPEED ? need : DASH_SPEED;
	}

	// 演出中：自分以外をバレットタイムに、自分は等速で無敵
	owner->SetIgnoreTimeScale(true);
	BulletTimeEvent ev;
	ev.timeScale_ = BULLET_SCALE;
	ev.duration_ = BULLET_MAX_FRAMES;
	EventManager::GetInstance().Publish(ev);
	player->SetForceInvincible(true);
	isDirecting_ = true;

	// 演出カメラ
	lastEnemyPos_ = target->GetTransform().pos;
	if (auto* sword = dynamic_cast<SwordsMan*>(owner)) sword->StartBreakCamera();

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
	// 毎フレームIDで引き直す（消えた敵を指さないように）
	auto* player = static_cast<PlayerBase*>(owner);
	auto* target = dynamic_cast<EnemyBase*>(player->GetActorById(targetId_));

	// 演出カメラ（敵が見つからない時は最後の位置で）
	if (target) lastEnemyPos_ = target->GetTransform().pos;
	if (auto* sword = dynamic_cast<SwordsMan*>(owner)) sword->UpdateBreakCamera(lastEnemyPos_);

	if (isAttacking_)
	{
		if (anim->IsEnd()) owner->ChangeState<IdleState>();
		return;
	}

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
	if (dist <= dashSpeed_ || stateFrame_ >= DASH_MAX_FRAMES)
	{
		if (dist <= dashSpeed_) owner->GetMoveMent().AddFrameMovePow(to);
		isAttacking_ = true;
		anim->Play((int)PlayerBase::ANIMATION_TYPE::BREAK_ATTACK, false, true);
		return;
	}
	owner->GetMoveMent().AddFrameMovePow(VScale(VNorm(to), dashSpeed_));
}

void SwordsMan_BreakAttack::Exit(ActorBase* owner)
{
	if (!isDirecting_) return;
	isDirecting_ = false;
	owner->SetIgnoreTimeScale(false);
	EventManager::GetInstance().Publish(BulletTimeEndEvent{});
	static_cast<PlayerBase*>(owner)->SetForceInvincible(false);
	if (auto* sword = dynamic_cast<SwordsMan*>(owner)) sword->StopBreakCamera();
}
