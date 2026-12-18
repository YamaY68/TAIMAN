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
#include"CommonState/EnemyBreakHitState.h"
#include"CommonState/EnemyParriedState.h"
#include"CommonState/EnemyDeathState.h"
#include"../../../../Manager/Event/EventManager.h"
#include"../../../../Manager/Event/Events.h"
#include"../../../Common/AnimationController.h"
#include"../../../../Manager/Effect/EffectManager.h"

EnemyBase::EnemyBase(void)
{
}

EnemyBase::~EnemyBase(void)
{
}

void EnemyBase::OnNotify(const AnimNotify& n)
{
	if (n.name == "Impact")
	{
		PlayImpact();
		return;
	}
	CharactorBase::OnNotify(n);
}

void EnemyBase::PlayImpact(void)
{
	// 揺れ（CameraEventHandler が受け取る）
	if (param_.impactShakePower > 0.0f)
	{
		CameraShakeEvent ev;
		ev.sec_ = param_.impactShakeSec;
		ev.power_ = param_.impactShakePower;
		EventManager::GetInstance().Publish(ev);
	}
	auto& fx = EffectManager::GetInstance();
	VECTOR center = VAdd(transform_.pos, VScale(transform_.GetForward(), param_.impactForward));
	// 衝撃波（少し浮かせる）
	fx.Play(EFFECT::SHOCKWAVE, VAdd(center, VGet(0.0f, 20.0f, 0.0f)));
	// 土ぼこり：輪に並べて外へ
	const int count = param_.impactDustCount;
	for (int i = 0; i < count; ++i)
	{
		float a = DX_TWO_PI_F * (float)i / (float)count;
		VECTOR dir = VGet(sinf(a), 0.0f, cosf(a));
		VECTOR pos = VAdd(center, VAdd(VScale(dir, 30.0f), VGet(0.0f, 10.0f, 0.0f)));
		fx.Play(EFFECT::DUST, pos, 1.0f, dir);
	}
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
	if (postureWindowTimer_ > 0) postureWindowTimer_--;
	// 初回（派生クラスのSubInitでparam_が決まった後）に満タンにする
	if (posture_ < 0.0f) RestorePosture();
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
	if (IsHpZero() || IsInvincible()) return DamageResult::IGNORED;
	// ガード中は防ぐ（反撃するかは派生で判断）
	if (IsGuarding())
	{
		OnGuardHit(info);
		return DamageResult::GUARDED;
	}

	DamageResult result = CharactorBase::TakeDamage(info);
	if (result != DamageResult::HIT) return result;

	// HP0：死亡へ（体幹・怯みは見ない）
	if (IsHpZero())
	{
		if (GetState<EnemyDeathState>())
		{
			ChangeState<EnemyDeathState>();
		}
		else
		{
			// 死亡ステート未登録なら即終了扱い
			ActorDeathEndEvent ev;
			ev.id_ = GetEntityID();
			ev.kind_ = ENTITY_KIND::ENEMY;
			EventManager::GetInstance().Enqueue(ev);
			FinishDeath();
		}
		return result;
	}

	// 体幹（ブレイク関連で遷移したら怯みは見ない）
	if (ApplyPosture(info)) return result;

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
	if (IsHpZero() || IsInBreakSequence()) return;

	// パリィ成功は契機：窓を開いて削る（体幹のある敵のみ）
	if (param_.maxPosture > 0.0f)
	{
		OpenPostureWindow();
		if (DamagePosture(param_.parryPostureDamage)) return;	// ブレイク優先
	}

	// パリィされ演出（アニメとステートを登録している敵のみ）
	if (animationController_ && animationController_->Has((int)ANIMATION_TYPE::PARRIED)
		&& GetState<EnemyParriedState>())
	{
		ChangeState<EnemyParriedState>();
	}
}

bool EnemyBase::ApplyPosture(const DamageInfo& info)
{
	if (param_.maxPosture <= 0.0f) return false;

	// ブレイク攻撃：ブレイク中かどうかに関係なく、大きく怯んで体幹を完全回復
	// （ブレイクの時間切れ直後に当たった場合も同じ扱い）
	if (info.isBreakAttack)
	{
		RestorePosture();
		ChangeState<EnemyBreakHitState>();
		return true;
	}

	// ブレイク中・ブレイク攻撃のリアクション中は何もしない（スタン継続）
	if (IsInBreakSequence()) return true;

	// 契機となる攻撃なら窓を開く
	if (info.opensPostureWindow) OpenPostureWindow();

	// 窓が開いていれば削る
	if (!IsPostureWindowOpen()) return false;
	const float amount = (info.postureDamage > 0.0f) ? info.postureDamage : param_.windowHitPostureDamage;
	return DamagePosture(amount);
}

void EnemyBase::ApplyFlinch(void)
{
	// ブレイク～ブレイク攻撃のリアクション中は割り込まない
	if (IsInBreakSequence()) return;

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
	if (param_.maxPosture <= 0.0f || IsInBreakSequence()) return false;
	if (amount <= 0.0f) return false;

	posture_ = GetPosture() - amount;
	if (posture_ > 0.0f) return false;

	posture_ = 0.0f;
	postureWindowTimer_ = 0;
	ChangeState<EnemyBreakState>();
	return true;
}

void EnemyBase::OpenPostureWindow(void)
{
	postureWindowTimer_ = param_.postureWindowFrames;
}

void EnemyBase::RestorePosture(void)
{
	posture_ = param_.maxPosture;
	postureWindowTimer_ = 0;
}

void EnemyBase::RestorePostureRate(float rate)
{
	posture_ = param_.maxPosture * rate;
	postureWindowTimer_ = 0;
}

bool EnemyBase::IsPostureWindowOpen(void) const
{
	if (param_.maxPosture <= 0.0f) return false;
	return postureWindowTimer_ > 0 || IsBulletTime();
}

bool EnemyBase::IsBreaking(void) const
{
	auto* breakState = GetState<EnemyBreakState>();
	return breakState && GetCurrentState() == breakState;
}

float EnemyBase::GetBreakRemainRate(void) const
{
	if (!IsBreaking() || param_.breakFrames <= 0) return 0.0f;
	const float rate = 1.0f - (float)GetCurrentState()->GetStateFrame() / param_.breakFrames;
	return rate < 0.0f ? 0.0f : rate;
}

bool EnemyBase::IsInBreakSequence(void) const
{
	if (IsBreaking()) return true;
	auto* breakHit = GetState<EnemyBreakHitState>();
	return breakHit && GetCurrentState() == breakHit;
}

bool EnemyBase::IsPostureVisible(void) const
{
	if (param_.maxPosture <= 0.0f) return false;
	return IsPostureWindowOpen() || IsBreaking();
}

float EnemyBase::GetBodyRadius(void) const
{
	for (const auto& c : colliders_)
	{
		if (c.shape == CollisionShape::CAPSULE) return c.capsule.radius;
		if (c.shape == CollisionShape::SPHERE) return c.sphere.radius;
	}
	return 0.0f;
}

VECTOR EnemyBase::GetApproachPoint(const VECTOR& from, float distance) const
{
	VECTOR dir = VSub(from, transform_.pos);
	dir.y = 0.0f;
	if (VSquareSize(dir) < 0.0001f)
	{
		// 重なっているときは敵の正面
		dir = transform_.GetForward();
		dir.y = 0.0f;
	}
	dir = VNorm(dir);
	VECTOR p = VAdd(transform_.pos, VScale(dir, GetBodyRadius() + distance));
	p.y = from.y;
	return p;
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
	// HP0（死亡中）のプレイヤーは対象にしない＝敵は止まる
	auto* chara = dynamic_cast<CharactorBase*>(target);
	if (chara && chara->IsHpZero()) return nullptr;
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
