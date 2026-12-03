#include "EnemyBase.h"
#include<DxLib.h>
#include<cmath>
#include"../../../../Common/Quaternion.h"
#include"../../Damage/DamageInfo.h"
#include"CommonState/EnemyHitState.h"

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

	// 攻撃者の方を向く（hitDirは攻撃の進行方向なので逆向き）
	if (param_.faceAttacker)
	{
		FaceTo(VScale(info.hitDir, -1.0f), 1.0f);
	}

	// 硬直（硬直中の再被弾でも最初からやり直す）
	if (param_.canFlinch)
	{
		ChangeState<EnemyHitState>();
	}
	return result;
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
