#include "EnemyBase.h"
#include<DxLib.h>
#include<cmath>
#include<algorithm>
#include"../../../../Common/Quaternion.h"
#include"../../Damage/DamageInfo.h"
#include"CommonState/EnemyStateBase.h"
#include"CommonState/EnemyIdleState.h"
#include"CommonState/EnemyHitState.h"
#include"CommonState/EnemyBreakState.h"

EnemyBase::EnemyBase(void)
{
}

EnemyBase::~EnemyBase(void)
{
}

void EnemyBase::SubLoad(void)
{
}

void EnemyBase::SubInit(void)
{
}

void EnemyBase::SubUpdate(void)
{
	auto* curState = GetCurrentState();
	if (curState) curState->IncreaseStateFrame();
	if (attackCooldownTimer_ > 0) attackCooldownTimer_--;
	if (flinchGuardTimer_ > 0) flinchGuardTimer_--;
	UpdatePosture();
	EnemyUpdate();
}

void EnemyBase::SubDraw(void)
{
}

void EnemyBase::SubRelease(void)
{
}

DamageResult EnemyBase::TakeDamage(const DamageInfo& info)
{
	if (IsHpZero()) return DamageResult::IGNORED;

	DamageResult result = CharactorBase::TakeDamage(info);
	if (result != DamageResult::HIT || IsHpZero()) return result;

	// 体幹を削る（ブレイクしたらそちらを優先）
	float postureDamage = param_.hitPostureDamage;
	if (IsBulletTime()) postureDamage += param_.bulletHitPostureDamage;
	if (DamagePosture(postureDamage)) return result;

	ApplyFlinch();

	// 怯んだときだけ攻撃者の方を向く（攻撃中に向きが変わらないように）
	if (param_.faceAttacker && GetCurrentState() == GetState<EnemyHitState>())
	{
		// hitDirは攻撃の進行方向なので逆向き
		FaceTo(VScale(info.hitDir, -1.0f), 1.0f);
	}
	return result;
}

void EnemyBase::ReturnToIdle(void)
{
	ChangeState<EnemyIdleState>();
}

void EnemyBase::OnAttackParried(void)
{
	DamagePosture(param_.parryPostureDamage);
}

void EnemyBase::ApplyFlinch(void)
{
	// ブレイク中はブレイクを継続
	if (IsBreaking()) return;

	// 優先1：バレットタイム中は必ず怯む（攻撃中・ハメ防止中でも）
	bool flinch = param_.flinchInBulletTime && IsBulletTime();

	// 優先2：通常時は、怯める設定・怯めるステート・ハメ防止明けのとき
	if (!flinch && param_.canFlinch && flinchGuardTimer_ <= 0)
	{
		auto* state = dynamic_cast<EnemyStateBase*>(GetCurrentState());
		flinch = !state || state->CanFlinch();
	}

	if (!flinch) return;
	flinchGuardTimer_ = param_.flinchGuardFrames;
	ChangeState<EnemyHitState>();
}

bool EnemyBase::DamagePosture(float amount)
{
	if (param_.maxPosture <= 0.0f || IsBreaking()) return false;
	if (amount <= 0.0f) return false;

	posture_ -= amount;
	postureRecoverTimer_ = param_.postureRecoverDelay;
	if (posture_ > 0.0f) return false;

	posture_ = 0.0f;
	ChangeState<EnemyBreakState>();
	return true;
}

bool EnemyBase::IsBreaking(void) const
{
	auto* breakState = GetState<EnemyBreakState>();
	return breakState && GetCurrentState() == breakState;
}

void EnemyBase::UpdatePosture(void)
{
	if (param_.maxPosture <= 0.0f || IsBreaking()) return;
	// 初回（派生クラスのSubInitでparam_が決まった後）に満タンにする
	if (posture_ < 0.0f)
	{
		RestorePosture();
		return;
	}
	if (posture_ >= param_.maxPosture) return;
	if (postureRecoverTimer_ > 0)
	{
		postureRecoverTimer_--;
		return;
	}
	posture_ = (std::min)(param_.maxPosture, posture_ + param_.postureRecoverPerFrame);
}

ActorBase* EnemyBase::GetTarget(void)
{
	if (!world_) return nullptr;

	// キャッシュしたIDが有効ならそれを使う（毎フレームの全探索を避ける）
	ActorBase* target = (targetId_ != NO_TARGET) ? world_->GetActor(targetId_) : nullptr;
	if (!target || target->GetKind() != ENTITY_KIND::PLAYER)
	{
		target = world_->FindActorByKind(ENTITY_KIND::PLAYER);
		targetId_ = target ? (EntityID)target->GetEntityID() : NO_TARGET;
	}
	return target;
}

VECTOR EnemyBase::GetToTarget(void)
{
	ActorBase* target = GetTarget();
	if (!target) return VGet(0.0f, 0.0f, 0.0f);
	VECTOR v = VSub(target->GetTransform().pos, transform_.pos);
	v.y = 0.0f;
	return v;
}

float EnemyBase::GetTargetDistance(void)
{
	if (!GetTarget()) return -1.0f;
	return VSize(GetToTarget());
}

void EnemyBase::FaceTo(const VECTOR& dir, float rate)
{
	VECTOR d = VGet(dir.x, 0.0f, dir.z);
	if (VSquareSize(d) < 0.0001f) return;
	const float angle = atan2f(d.x, d.z);
	Quaternion goal = Quaternion::Euler(VGet(0.0f, angle, 0.0f));
	transform_.quaRot = (rate >= 1.0f) ? goal : Quaternion::Slerp(transform_.quaRot, goal, rate);
}
