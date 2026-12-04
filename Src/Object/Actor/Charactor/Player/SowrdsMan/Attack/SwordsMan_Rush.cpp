#include "SwordsMan_Rush.h"
#include<cmath>
#include<iterator>
#include<algorithm>
#include"../../PlayerBase.h"
#include"../../../Enemy/EnemyBase.h"
#include"../../../../../Common/AnimationController.h"
#include"../../../../../../Manager/Input/KeyManager.h"
#include"../../../../../../Manager/Event/EventManager.h"
#include"../../../../../../Manager/Event/Events.h"
#include"../../State/IdleState.h"

namespace
{
	// ラッシュの段（この後にFinish）
	const PlayerBase::ANIMATION_TYPE RUSH_ANIMS[] = {
		PlayerBase::ANIMATION_TYPE::LIGHT_ATTACK_1, PlayerBase::ANIMATION_TYPE::LIGHT_ATTACK_2,
		PlayerBase::ANIMATION_TYPE::LIGHT_ATTACK_3, PlayerBase::ANIMATION_TYPE::LIGHT_ATTACK_4 };
	constexpr int RUSH_STEPS = (int)std::size(RUSH_ANIMS);

	void FaceTo(ActorBase* owner, VECTOR to)
	{
		to.y = 0.0f;
		if (VSquareSize(to) < 0.0001f) return;
		owner->GetTransform().quaRot = Quaternion::Euler(VGet(0.0f, atan2f(to.x, to.z), 0.0f));
	}
}

void SwordsMan_Rush::Enter(ActorBase* owner)
{
	isLoop_ = false;
	stateFrame_ = 0;
	phase_ = PHASE::DASH;
	remainFrames_ = START_FRAMES;
	attackCount_ = 0;
	attackRequested_ = false;
	isBulletTimeEnded_ = false;

	auto* player = static_cast<PlayerBase*>(owner);
	EnemyBase* target = player->FindRushTarget(SEARCH_RANGE);
	if (!target)
	{
		owner->ChangeState<IdleState>();
		return;
	}
	targetId_ = target->GetEntityID();

	// プレイヤーだけ等速。バレットタイムの終了はこのステートが管理するので、TimeManager側は長めに延長
	owner->SetIgnoreTimeScale(true);
	BulletTimeExtendEvent ev;
	ev.duration_ = 6000.0f;
	EventManager::GetInstance().Publish(ev);

	if (auto* anim = owner->GetAnimationController())
	{
		anim->Play((int)PlayerBase::ANIMATION_TYPE::RUN);
	}
}

void SwordsMan_Rush::HandleInput(ActorBase* owner)
{
	if (phase_ != PHASE::DASH && phase_ != PHASE::ATTACK) return;
	if (KeyManager::GetInstance().GetInfo(KEY::KEY_TYPE::LIGHTATTACK).down)
	{
		attackRequested_ = true;
		remainFrames_ = (std::max)(remainFrames_, EXTEND_ON_INPUT);
	}
}

void SwordsMan_Rush::Update(ActorBase* owner)
{
	auto* player = static_cast<PlayerBase*>(owner);
	auto* target = dynamic_cast<EnemyBase*>(player->GetActorById(targetId_));
	auto* anim = owner->GetAnimationController();
	if (!anim)
	{
		owner->ChangeState<IdleState>();
		return;
	}

	Transform& t = owner->GetTransform();

	// 残り時間（Finish中と終了処理中は減らさない）
	if (phase_ == PHASE::DASH || phase_ == PHASE::ATTACK)
	{
		if (--remainFrames_ <= 0)
		{
			// 時間切れ：バレットタイムを終了し、今のアニメを最後まで出してIdleへ
			EndBulletTime();
			phase_ = PHASE::END;
		}
	}

	if (target && phase_ != PHASE::END) FaceTo(owner, VSub(target->GetTransform().pos, t.pos));

	switch (phase_)
	{
	case PHASE::DASH:
	{
		if (!target)
		{
			StartAttack(owner);
			break;
		}
		// 敵の手前まで高速移動
		VECTOR to = VSub(target->GetApproachPoint(t.pos, APPROACH_DIST), t.pos);
		to.y = 0.0f;
		const float dist = VSize(to);
		if (dist <= DASH_SPEED)
		{
			owner->GetMoveMent().AddFrameMovePow(to);
			StartAttack(owner);
		}
		else if (stateFrame_ >= DASH_MAX_FRAMES)
		{
			StartAttack(owner);
		}
		else
		{
			owner->GetMoveMent().AddFrameMovePow(VScale(VNorm(to), DASH_SPEED));
		}
		break;
	}
	case PHASE::ATTACK:
	{
		const bool canNext = anim->GetProgressRate() >= NEXT_INPUT_RATE || anim->IsEnd();
		if (!attackRequested_ || !canNext) break;

		if (attackCount_ >= RUSH_STEPS)
		{
			// Light4の後の入力 → Finish
			phase_ = PHASE::FINISH;
			attackRequested_ = false;
			anim->Play((int)PlayerBase::ANIMATION_TYPE::FINISH, false, true);
		}
		else
		{
			StartAttack(owner);
		}
		break;
	}
	case PHASE::FINISH:
		if (anim->IsEnd()) owner->ChangeState<IdleState>();
		break;

	case PHASE::END:
		// 高速移動中（ループアニメ）に時間切れならすぐ、攻撃中ならアニメ終了でIdle
		if (attackCount_ == 0 || anim->IsEnd()) owner->ChangeState<IdleState>();
		break;
	}
}

void SwordsMan_Rush::StartAttack(ActorBase* owner)
{
	phase_ = PHASE::ATTACK;
	attackRequested_ = false;
	if (auto* anim = owner->GetAnimationController())
	{
		anim->Play((int)RUSH_ANIMS[attackCount_], false, true);
	}
	attackCount_++;
}

void SwordsMan_Rush::EndBulletTime(void)
{
	if (isBulletTimeEnded_) return;
	isBulletTimeEnded_ = true;
	BulletTimeEndEvent ev;
	EventManager::GetInstance().Publish(ev);
}

void SwordsMan_Rush::Exit(ActorBase* owner)
{
	// 被弾などで途中で抜けても必ず元に戻す
	owner->SetIgnoreTimeScale(false);
	EndBulletTime();
}
