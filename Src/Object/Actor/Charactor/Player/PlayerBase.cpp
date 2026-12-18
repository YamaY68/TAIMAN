#include "PlayerBase.h"
#include"../../Camera/CameraManager.h"
#include"../../../../Manager/Event/EventManager.h"
#include"../../../../Manager/Event/Events.h"
#include"../../../Common/AnimationController.h"
#include"../Enemy/EnemyBase.h"
#include"State/EvadeState.h"
#include"State/HitState.h"
#include"State/GuardState.h"
#include"State/DeathState.h"
#include"../../../../Application.h"
#include"../../../../Manager/Effect/EffectManager.h"

PlayerBase::PlayerBase(CameraManager* cameraManager)
	: cameraManager_(cameraManager)
{
}

PlayerBase::~PlayerBase(void)
{
}

void PlayerBase::SubInit(void)
{
}

void PlayerBase::SubUpdate(void)
{
	IntendInputMoveDir();

	if (postHitInvincibleTimer_ > 0) postHitInvincibleTimer_--;

	// カウンターセンサー：JustEvade/Parry区間のみ有効。区間に応じて半径・色を切り替え
	if (counterSensorIndex_ >= 0)
	{
		Collider& s = colliders_[counterSensorIndex_];
		const bool just = IsInNotify("JustEvade");
		const bool parry = IsInNotify("Parry");
		s.isActive = just || parry;
		s.sphere.radius = parry ? PARRY_SENSOR_RADIUS : JUST_EVADE_SENSOR_RADIUS;
		s.debugColor = parry ? GetColor(255, 220, 0) : GetColor(0, 200, 255);
	}

	auto* curState = GetCurrentState();
	if (curState)
	{
		stateMachine_.HandleInput();
		if (curState->GetStateFrame() >= curState->GetNextInputStartTime())
		{
			curState->OnCanChange();
		}
		curState->IncreaseStateFrame();
	}

	// コンボタイマーの減算
	if (comboBufferTimer_ > 0.0f)
	{
		comboBufferTimer_ -= 1.0f;
		if (comboBufferTimer_ <= 0.0f)
		{
			ClearCombo();
		}
	}
	// プレイヤーごとの更新（溜めの粒など）
	UpdateCharacter();

	// カメラマネージャーが存在しない場合は早期終了
	if (!cameraManager_) return;

	// 死亡中はロックオン切り替え不可
	if (!IsHpZero() && !isInputLocked_ && KEY::GetInstance().GetInfo(KEY::KEY_TYPE::LOCKON).down)
	{
		LockonToggleEvent ev;
		ev.playerPos_ = transform_.pos;
		EventManager::GetInstance().Publish(ev);
	}
}

void PlayerBase::SubDraw(void)
{
	// HPバー（左上）
	{
		constexpr int X = 20, Y = 20, W = 300, H = 6;
		const float rate = GetMaxHp() > 0 ? (float)GetHp() / GetMaxHp() : 0.0f;
		hpBar_.Draw(X, Y, W, H, rate);
	}

	// コンボ表（左上の HP バーの下。このコンボで出した攻撃は、次の入力の受付が切れるまで青）
	comboGuide_.Draw(GetCurrentStateName(), comboBufferTimer_ > 0.0f);

#ifdef _DEBUG
	DrawFormatString(0, 40, 0xffffff, "ComboBuffer: %.0f", comboBufferTimer_);

	DrawNotifyDebug(0, 120);

	const bool inJust = IsInNotify("JustEvade");
	DrawFormatString(0, 140, inJust ? GetColor(255, 60, 60) : 0xffffff,
		"JustEvade: %s", inJust ? "IN" : "OUT");

	if (justEvadeDebugTimer_ > 0)
	{
		DrawString(0, 160, "JUST EVADE!", GetColor(255, 220, 0));
		justEvadeDebugTimer_--;
	}
	if (parryDebugTimer_ > 0)
	{
		DrawString(120, 160, "PARRY!", GetColor(255, 220, 0));
		parryDebugTimer_--;
	}

	const char* scale = IsIgnoreTimeScale() ? "Ignore(Rush)" : (IsBulletTime() ? "BulletTime" : "Normal");
	DrawFormatString(0, 180, 0xffffff, "TimeScale: %s", scale);

	DrawFormatString(0, 200, 0xffffff, "Player HP: %d", GetHp());
	if (hitDebugTimer_ > 0)
	{
		DrawFormatString(0, 220, GetColor(255, 60, 60), "HIT -%d", lastDamage_);
		hitDebugTimer_--;
	}
#endif
}

void PlayerBase::SubRelease(void)
{
	if (cameraManager_)
	{
		if (followCamera_)
		{
			cameraManager_->RemoveCamera(followCamera_.get());
		}
		if (lockOnCamera_)
		{
			cameraManager_->RemoveCamera(lockOnCamera_.get());
		}
	}
	followCamera_.reset();
	lockOnCamera_.reset();

	ReleaseSe(attackSe_);
	ReleaseSe(parrySe_);
	ReleaseSe(justEvadeSe_);
}

void PlayerBase::OnAttackSpawned(const AttackParam& param)
{
	PlaySe(attackSe_);
}

void PlayerBase::OnParrySucceeded(void)
{
	parryDebugTimer_ = 60;
	PlaySe(parrySe_);
}

void PlayerBase::PlaySe(int handle)
{
	if (handle == -1) return;
	PlaySoundMem(handle, DX_PLAYTYPE_BACK);
}

void PlayerBase::ReleaseSe(int& handle)
{
	if (handle == -1) return;
	DeleteSoundMem(handle);
	handle = -1;
}

void PlayerBase::SetNextComboChoices(ATTACK_TYPE lightType, ATTACK_TYPE heavyType)
{
	nextLightAttackType_ = lightType;
	nextHeavyAttackType_ = heavyType;
}

void PlayerBase::SetComboBuffer(float frames)
{
	comboBufferTimer_ = frames;
}

void PlayerBase::ClearCombo(void)
{
	nextLightAttackType_ = ATTACK_TYPE::NONE;
	nextHeavyAttackType_ = ATTACK_TYPE::NONE;
	comboBufferTimer_ = 0.0f;
}

void PlayerBase::SetAttackType(bool isLight)
{
	postHitInvincibleTimer_ = 0;	// 攻撃したら被弾後の無敵は打ち切り
	isLightAttack_ = isLight;
}

VECTOR PlayerBase::GetMoveInput(void)
{
	auto& key = KEY::GetInstance();
	const Vector2F stick = key.GetStickAnalog(false);
	if (stick.x != 0.0f || stick.y != 0.0f)
	{
		return VGet(stick.x, 0.0f, stick.y);
	}
	VECTOR inputDir = { 0.0f, 0.0f, 0.0f };
	if (key.GetInfo(KEY::KEY_TYPE::MOVE_FRONT).now) inputDir.z += 1.0f;
	if (key.GetInfo(KEY::KEY_TYPE::MOVE_BACK).now)  inputDir.z -= 1.0f;
	if (key.GetInfo(KEY::KEY_TYPE::MOVE_RIGHT).now) inputDir.x += 1.0f;
	if (key.GetInfo(KEY::KEY_TYPE::MOVE_LEFT).now)  inputDir.x -= 1.0f;
	return inputDir;
}

VECTOR PlayerBase::CalculateCameraRelativeMoveDir(void) const
{
	VECTOR inputDir = GetMoveInput();

	if (VSquareSize(inputDir) <= 0.0001f)
	{
		return { 0.0f, 0.0f, 0.0f };
	}

	float cameraYaw = cameraManager_ ? cameraManager_->GetCameraYaw() : 0.0f;
	MATRIX camRotY = MGetRotY(cameraYaw);
	return VNorm(VTransform(inputDir, camRotY));
}

// PlayerBase.cpp
void PlayerBase::RotateTowardsIntendInput(void)
{
	// ★ 1. ロックオン中なら注視点（敵）の方向を最優先で向く
	if (isLockon_ && cameraManager_)
	{
		const auto& camState = cameraManager_->GetCurrentState();
		VECTOR toTarget = VSub(camState.target, transform_.pos);
		toTarget.y = 0.0f; // 水平方向のみ

		if (VSquareSize(toTarget) > 0.0001f)
		{
			float targetAngle = atan2f(toTarget.x, toTarget.z);
			transform_.quaRot = Quaternion::Euler(VGet(0.0f, targetAngle, 0.0f));
			return;
		}
	}

	// ★ 2. 非ロックオン時: スティック/キー入力があればその方向を向く
	if (VSquareSize(intendInputMoveDir_) > 0.0001f)
	{
		float angle = atan2f(intendInputMoveDir_.x, intendInputMoveDir_.z);
		transform_.quaRot = Quaternion::Euler(VGet(0.0f, angle, 0.0f));
	}
}

void PlayerBase::AddCounterSensor(float height)
{
	Collider c;
	c.shape = CollisionShape::SPHERE;
	c.layer = ColliderLayer::COUNTER;
	c.mask = ColliderFilter::MakeMask({ ColliderLayer::ENEMY_ATTACK });
	c.isTrigger = true;
	c.isActive = false;
	c.sphere.radius = JUST_EVADE_SENSOR_RADIUS;
	c.offset = VGet(0.0f, height, 0.0f);
	c.isDebug = true;
	c.debugColor = GetColor(0, 200, 255);
	counterSensorIndex_ = (int)colliders_.size();
	AddCollider(c);
}

CharactorBase::CounterResult PlayerBase::OnCounterSensor(void)
{
	// 区間が重なった場合はパリィ優先
	if (IsInNotify("Parry"))
	{
		parryDebugTimer_ = 60;
		PlaySe(parrySe_);
		return CounterResult::PARRY;
	}
	if (IsInNotify("JustEvade"))
	{
		// ジャスト回避成立 → バレットタイム
		BulletTimeEvent ev;
		ev.duration_ = 120.0f;	// フレーム
		ev.timeScale_ = 0.2f;
		EventManager::GetInstance().Publish(ev);
		PlaySe(justEvadeSe_);
		justEvadeDebugTimer_ = 60;
		EffectManager::GetInstance().StartAfterImage(GetEntityID(), 36.0f);	// 残像
		EffectManager::GetInstance().StartScreenGrade(36.0f);				// 画面の色を抜く
		return CounterResult::JUST_EVADE;
	}
	return CounterResult::NONE;
}

DamageResult PlayerBase::TakeDamage(const DamageInfo& info)
{
	// 死亡中はダメージを受けない
	if (IsHpZero() || GetCurrentState() == GetState<DeathState>())
	{
		return DamageResult::IGNORED;
	}
	// 演出中などの強制無敵
	if (forceInvincible_)
	{
		return DamageResult::IGNORED;
	}
	if (IsInNotify("Parry"))
	{
		return DamageResult::PARRIED;
	} 
	// 被弾中・被弾直後は無敵
	if (GetCurrentState() == GetState<HitState>() || postHitInvincibleTimer_ > 0)
	{
		return DamageResult::IGNORED;
	}
	// 回避中は全区間無敵（バックステップ・前転）
	if (GetCurrentState() == GetState<EvadeState>())
	{
		return DamageResult::IGNORED;
	}
	// ガード中（ガード状態の間、または Notify の Guard 区間）は防ぐ
	if (GetCurrentState() == GetState<GuardState>() || IsInNotify("Guard"))
	{
		DamageInfo guarded = info;
		guarded.damage = 0;;
		lastDamage_ = guarded.damage;
		hitDebugTimer_ = 60;
		DamageResult result = CharactorBase::TakeDamage(guarded);
		if (result == DamageResult::HIT) ApplyHitReaction(guarded, true);
		// ガードで防いだことを攻撃側に伝える（被弾の閃光ではなく、ガードの火花を出すため）
		return (result == DamageResult::HIT) ? DamageResult::GUARDED : result;
	}
	lastDamage_ = info.damage;
	hitDebugTimer_ = 60;
	DamageResult result = CharactorBase::TakeDamage(info);
	if (result == DamageResult::HIT) ApplyHitReaction(info);
	return result;
}

void PlayerBase::ApplyHitReaction(const DamageInfo& info, bool isGuardHit)
{
	// HP0なら死亡へ（操作不可）
	if (IsHpZero())
	{
		if (GetState<DeathState>()) ChangeState<DeathState>();
		return;
	}
	// スーパーアーマー中は怯まない（攻撃を続ける）。続けて殴られないように、被弾後の無敵だけ始める
	if (!isGuardHit && IsSuperArmor())
	{
		StartPostHitInvincible();
		return;
	}
	// 被弾ステート未登録なら怯まない
	auto* hit = GetState<HitState>();
	if (!hit) return;

	knockbackDir_ = VGet(info.hitDir.x, 0.0f, info.hitDir.z);
	if (VSquareSize(knockbackDir_) > 0.0001f) knockbackDir_ = VNorm(knockbackDir_);
	ClearCombo();
	hit->SetGuardHit(isGuardHit);
	ChangeState<HitState>();
}

void PlayerBase::IntendInputMoveDir(void)
{
	VECTOR dir = CalculateCameraRelativeMoveDir();
	if (VSquareSize(dir) > 0.0001f)
	{
		intendInputMoveDir_ = dir;
	}
}

EnemyBase* PlayerBase::FindRushTarget(float range)
{
	if (!world_) return nullptr;
	// ロックオン中の敵を優先したい場合は、ロックオン処理から対象を取る形に変える
	auto* enemy = dynamic_cast<EnemyBase*>(world_->FindNearestActor(ENTITY_KIND::ENEMY, transform_.pos, range));
	// 死亡中（HP0）の敵は対象外
	return (enemy && !enemy->IsHpZero()) ? enemy : nullptr;
}

EnemyBase* PlayerBase::FindBreakTarget(float range)
{
	if (!world_) return nullptr;
	// 間に通常の敵がいても、ブレイク中の敵だけを対象にする
	auto* enemy = dynamic_cast<EnemyBase*>(world_->FindNearestActorIf(ENTITY_KIND::ENEMY, transform_.pos, range,
		[](ActorBase* a) { auto* e = dynamic_cast<EnemyBase*>(a); return e && e->IsBreaking() && !e->IsHpZero(); }));
	return enemy;
}
