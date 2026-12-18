#include "SwordsMan.h"
#include<memory>
#include<filesystem>
#include<algorithm>
#include"../../../../Common/AnimationController.h"
#include"../../../../../Utility/AsoUtility.h"
#include"../State/CommonStates.h"
#include"../../../Camera/CameraManager.h"
#include"Attack/SwordsManAttackHeaders.h"
#include"../../../../../Manager/Event/EventManager.h"
#include"../../../../../Manager/Event/Events.h"
#include"../../../../../Manager/Resource/ResourceManager.h"
#include"../../../../../Application.h"
#include"../../Enemy/EnemyBase.h"
#include"../../../../../Manager/Scene/SceneManager.h"
#include"../../../../../Manager/Material/MaterialManager.h"
#include"../../../../../Manager/Effect/EffectManager.h"
#include"../../../../../Manager/Sound/SoundManager.h"

const std::string ANIM_PATH = "Data/Model/Player/SowrdMan/";

namespace
{
	constexpr float BREAK_ATTACK_RANGE = 5000.0f;	// ブレイク攻撃が出せる距離（実質無制限、BreakAttack の SEARCH_RANGE と揃える）
	const VECTOR SWORD_GLOW_COLOR = { 0.2f, 0.5f, 1.0f };	// 剣の光る色（青）
}

SwordsMan::SwordsMan(CameraManager* cameramanager)
	:PlayerBase(cameramanager)
{
}

SwordsMan::~SwordsMan(void)
{
}

void SwordsMan::SubLoad(void)
{
	transform_.modelId = ResourceManager::GetInstance().LoadModelDuplicate(SRC::PLAYER_SWORDSMAN);	animationController_ = std::make_unique<AnimationController>(transform_.modelId);
	transform_.quaRotLocal = Quaternion::Euler(VGet(0, AsoUtility::Deg2RadF(180), 0));
	transform_.scl = VGet(0.5f, 0.5f, 0.5f);
	transform_.pos.y = 60;
	CreateAttack();
}

void SwordsMan::SubInit(void)
{
	PlayerBase::SubInit();

	InitAnimation();
	swordFrame_ = MV1SearchFrame(transform_.modelId, SWORD_FRAME_NAME);
	swordJointFrame_ = MV1SearchFrame(transform_.modelId, SWORD_JOINT_NAME);
	kind_ = ENTITY_KIND::PLAYER;
	bodyType_ = BodyType::DYNAMIC;
	ChangeState<IdleState>();

	followCamera_ = std::make_unique<PlayerFollowVirtualCamera>(&transform_);
	followCamera_->SetCameraKind(CAMERA_KIND::PLAYER_FOLLOW);
	followCamera_->SetActive(true); // ★ 明示的に true にする

	lockOnCamera_ = std::make_unique<LockOnVirtualCamera>(&transform_, nullptr);
	lockOnCamera_->SetCameraKind(CAMERA_KIND::LOCKON);
	lockOnCamera_->SetActive(false); // ★ 最初は false

	if (cameraManager_)
	{
		cameraManager_->AddCamera(followCamera_.get());
		cameraManager_->AddCamera(lockOnCamera_.get());
	}

	// ブレイク攻撃の演出カメラ（普段はオフ）
	breakCamera_ = std::make_unique<BreakAttackVirtualCamera>();
	if (cameraManager_)
	{
		cameraManager_->AddCamera(breakCamera_.get());
	}
}

void SwordsMan::SubDraw(void)
{
#ifdef _DEBUG
	DrawFormatString(0, 10, 0xffffff, "State:%s", GetCurrentState()->GetName());
	DrawFormatString(0, 20, 0xffffff, "frame:%d", GetCurrentState()->GetStateFrame());
	DrawFormatString(0, 60, 0xffffff, "pos:[%.2f, %.2f, %.2f]", transform_.pos.x, transform_.pos.y, transform_.pos.z);
#endif
	PlayerBase::SubDraw();

	// ラッシュ中（入力受付中）だけ、プレイヤーの横に弱攻撃ボタンを出す
	auto* rush = dynamic_cast<SwordsMan_Rush*>(GetCurrentState());
	if (rush && rush->IsAcceptingInput())
	{
		rushPrompt_.Draw(rush->GetRemainRate());
	}
	else
	{
		rushPrompt_.Reset();
	}

	// 敵がブレイク中で、まだブレイク攻撃に入っていなければ、強攻撃ボタンを出す
	// （射程は実質無制限なので、どこからでも押せる）
	EnemyBase* breaking = FindBreakTarget(BREAK_ATTACK_RANGE);
	const bool inBreakAttack = dynamic_cast<SwordsMan_BreakAttack*>(GetCurrentState()) != nullptr;
	if (breaking && !inBreakAttack && !rush)
	{
		breakPrompt_.Draw(breaking->GetBreakRemainRate());
	}
	else
	{
		breakPrompt_.Reset();
	}
}

void SwordsMan::SubRelease(void)
{
	if (cameraManager_ && breakCamera_)
	{
		cameraManager_->RemoveCamera(breakCamera_.get());
	}
	PlayerBase::SubRelease();
}

void SwordsMan::StartBreakCamera(void)
{
	if (!cameraManager_ || !breakCamera_) return;
	breakCamera_->Start(cameraManager_->GetState());
}

void SwordsMan::UpdateBreakCamera(const VECTOR& enemyPos)
{
	if (!breakCamera_ || !breakCamera_->IsActive()) return;

	// 3段階の進み具合（ダッシュ中はどれも 0）
	float stage1 = 0.0f, stage2 = 0.0f, stage3 = 0.0f;
	if (animationController_ && animationController_->GetPlayType() == (int)ANIMATION_TYPE::BREAK_ATTACK)
	{
		const float rate = animationController_->GetProgressRate();
		float cs = 0.0f, ce = 0.0f, as = 0.0f, ae = 0.0f, ts = 0.0f, te = 0.0f;
		const bool hasAttack = GetNotifyRange("Attack", as, ae) && ae > as;

		// 1段階目（溜め）：アニメの始まり～Charge の終わり（無ければ Attack の始まり）
		float end1 = 1.0f;
		if (GetNotifyRange("Charge", cs, ce) && ce > 0.0f) end1 = ce;
		else if (hasAttack && as > 0.0f) end1 = as;
		stage1 = rate / end1;

		// 2段階目（振り下ろし）：Attack の範囲
		if (hasAttack) stage2 = (rate - as) / (ae - as);

		// 3段階目（通常へ戻る）：Turn の範囲。instant なら Attack の終わり～その時点。無ければ Attack の終わり～アニメの終わり
		float s3 = hasAttack ? ae : 0.0f, e3 = 1.0f;
		if (GetNotifyRange("Turn", ts, te))
		{
			if (te > ts) { s3 = ts; e3 = te; }
			else { e3 = ts; }
		}
		if (e3 > s3) stage3 = (rate - s3) / (e3 - s3);

		auto clamp01 = [](float v) { return (std::min)((std::max)(v, 0.0f), 1.0f); };
		stage1 = clamp01(stage1);
		stage2 = clamp01(stage2);
		stage3 = clamp01(stage3);
	}
	breakCamera_->SetFocus(transform_.pos, enemyPos, stage1, stage2, stage3);
}

void SwordsMan::StopBreakCamera(void)
{
	if (!breakCamera_ || !breakCamera_->IsActive()) return;
	breakCamera_->Stop();

	// ロックオン中でなければ、フォローカメラの向きを今の絵に合わせる（元の角度へ振り戻らないように）
	if (cameraManager_ && followCamera_ && !(lockOnCamera_ && lockOnCamera_->HasTarget()))
	{
		const CameraState& cur = cameraManager_->GetState();
		followCamera_->SyncOrientationFrom(cur.position, cur.target);
		followCamera_->Update();
	}
}

void SwordsMan::Draw3D(void)
{
	if (transform_.modelId == -1 || material_ == nullptr) return;
	auto& renderer = SceneManager::GetInstance().GetRenderer();
	if (swordFrame_ < 0)
	{
		renderer.Submit(transform_.modelId, *material_);	// 剣が見つからない時は今まで通り
		return;
	}
	const float g = GetSwordGlow();
	renderer.SubmitExcluding(transform_.modelId, { swordFrame_ }, *material_);
	renderer.Submit(transform_.modelId, swordFrame_, MaterialManager::GetInstance().Get(MATERIAL::PLAYER_SWORD),
		{ SWORD_GLOW_COLOR.x * g, SWORD_GLOW_COLOR.y * g, SWORD_GLOW_COLOR.z * g, 0.0f });

	// 剣が光っている間は、周りも青く照らす
	if (g > 0.01f && swordJointFrame_ >= 0)
	{
		const VECTOR p = MV1GetFramePosition(transform_.modelId, swordJointFrame_);
		sk::PointLight light;
		light.position = { p.x, p.y, p.z };
		light.color = { SWORD_GLOW_COLOR.x, SWORD_GLOW_COLOR.y, SWORD_GLOW_COLOR.z };
		light.intensity = SWORD_LIGHT_INTENSITY * g / SWORD_GLOW_MAX;
		light.range = SWORD_LIGHT_RANGE;
		renderer.SubmitPointLight(light);
	}
}

// 強攻撃の間は怯まない（ダメージは受ける）
bool SwordsMan::IsSuperArmor(void) const
{
	auto* state = GetCurrentState();
	return state == GetState<SwordsMan_HeavyAttack1>() || state == GetState<SwordsMan_HeavyAttack2>() ||
		   state == GetState<SwordsMan_HeavyAttack3>() || state == GetState<SwordsMan_HeavyAttack4>();
}

// 溜め（Charge）の間、剣に向かって集まる粒を出す
void SwordsMan::UpdateCharacter(void)
{
	if (!IsInNotify("Charge") || swordJointFrame_ < 0)
	{
		chargeMoteTimer_ = 0.0f;
		return;
	}
	const VECTOR center = MV1GetFramePosition(transform_.modelId, swordJointFrame_);
	chargeMoteTimer_ += CHARGE_MOTE_PER_FRAME;
	while (chargeMoteTimer_ >= 1.0f)
	{
		chargeMoteTimer_ -= 1.0f;
		// ランダムな向き（-1～1 の立方体から選んで長さをそろえる）
		VECTOR r = VGet(GetRand(2000) / 1000.0f - 1.0f, GetRand(2000) / 1000.0f - 1.0f, GetRand(2000) / 1000.0f - 1.0f);
		if (VSize(r) < 0.0001f) continue;
		r = VNorm(r);
		// 中心から離れた所に出して、中心へ向かわせる（消える時にちょうど剣に着く）
		EffectManager::GetInstance().Play(EFFECT::CHARGE_MOTE, VAdd(center, VScale(r, CHARGE_MOTE_DIST)), 1.0f, VScale(r, -1.0f));
	}
}

// 溜め（Charge）で強くなり、攻撃（Attack）の間に消える
float SwordsMan::GetSwordGlow(void) const
{
	if (!animationController_) return 0.0f;
	float cs = 0.0f, ce = 0.0f;
	if (!GetNotifyRange("Charge", cs, ce) || ce <= cs) return 0.0f;	// 溜めの無いアニメは光らない
	float as = 0.0f, ae = 0.0f;
	const bool hasAttack = GetNotifyRange("Attack", as, ae) && ae > as;

	const float rate = animationController_->GetProgressRate();
	if (rate < cs) return 0.0f;
	if (rate < ce)
	{
		const float t = (rate - cs) / (ce - cs);
		return SWORD_GLOW_MAX * t * t;
	}
	if (!hasAttack) return 0.0f;
	if (rate < as) return SWORD_GLOW_MAX;	// 溜め終わり～攻撃の間は最大のまま
	if (rate < ae) return SWORD_GLOW_MAX * (1.0f - (rate - as) / (ae - as));
	return 0.0f;
}

void SwordsMan::InitCollider(void)
{
	Collider collider;
	collider.shape = CollisionShape::CAPSULE;
	collider.layer = ColliderLayer::PLAYER;
	collider.mask = ColliderFilter::MakeMask({ ColliderLayer::ENEMY,ColliderLayer::STAGE });
	collider.isActive = true;
	collider.isTrigger = false;
	collider.capsule.radius = 20.0f;
	collider.capsule.localTop = VGet(0.0f, 70.0f, 0.0f);
	collider.capsule.localDown = VGet(0.0f, 20.0f, 0.0f);
	collider.isDebug = true;
	collider.debugColor = GetColor(0, 255, 0);
	AddCollider(collider);

	// カウンターセンサー（ジャスト回避・パリィ共通。半径はPlayerBaseの定数で調整）
	AddCounterSensor(45.0f);
}

void SwordsMan::LoadAnimation(void)
{
	animationController_->Add((int)ANIMATION_TYPE::IDLE, 30, ANIM_PATH + "Idle.mv1");
	animationController_->Add((int)ANIMATION_TYPE::WALK, 14, ANIM_PATH + "Walk.mv1");
	animationController_->Add((int)ANIMATION_TYPE::RUN, 40, ANIM_PATH + "Run.mv1");
	animationController_->Add((int)ANIMATION_TYPE::GUARD, 30, ANIM_PATH + "Guard.mv1");
	animationController_->Add((int)ANIMATION_TYPE::EVADE, 90, ANIM_PATH + "Evade.mv1");
	animationController_->Add((int)ANIMATION_TYPE::DIVE, 90, ANIM_PATH + "Dive.mv1");
	animationController_->Add((int)ANIMATION_TYPE::PARRY, 45, ANIM_PATH + "Parry.mv1");
	animationController_->Add((int)ANIMATION_TYPE::HIT, 30, ANIM_PATH + "Hit.mv1");
	// 死亡（ファイル未追加なら登録しない＝即終了扱い）
	if (std::filesystem::exists(ANIM_PATH + "Death.mv1"))
	{
		animationController_->Add((int)ANIMATION_TYPE::DEATH, 30, ANIM_PATH + "Death.mv1");
	}
	animationController_->Add((int)ANIMATION_TYPE::RIGHT_WALK, 20, ANIM_PATH + "RightWalk.mv1");
	animationController_->Add((int)ANIMATION_TYPE::LEFT_WALK, 20, ANIM_PATH + "LeftWalk.mv1");
	animationController_->Add((int)ANIMATION_TYPE::LIGHT_ATTACK_1, 70, ANIM_PATH + "LightAttack/LightAttack1.mv1");
	animationController_->Add((int)ANIMATION_TYPE::LIGHT_ATTACK_2, 70, ANIM_PATH + "LightAttack/LightAttack2.mv1");
	animationController_->Add((int)ANIMATION_TYPE::LIGHT_ATTACK_3, 70, ANIM_PATH + "LightAttack/LightAttack3.mv1");
	animationController_->Add((int)ANIMATION_TYPE::LIGHT_ATTACK_4, 70, ANIM_PATH + "LightAttack/LightAttack4.mv1");
	animationController_->Add((int)ANIMATION_TYPE::HEAVY_ATTACK_1, 65, ANIM_PATH + "HeavyAttack/HeavyAttack1.mv1");
	animationController_->Add((int)ANIMATION_TYPE::HEAVY_ATTACK_2, 65, ANIM_PATH + "HeavyAttack/HeavyAttack2.mv1");
	animationController_->Add((int)ANIMATION_TYPE::HEAVY_ATTACK_3, 65, ANIM_PATH + "HeavyAttack/HeavyAttack3.mv1");
	animationController_->Add((int)ANIMATION_TYPE::HEAVY_ATTACK_4, 65, ANIM_PATH + "HeavyAttack/HeavyAttack4.mv1");
	animationController_->Add((int)ANIMATION_TYPE::FINISH, 65, ANIM_PATH + "FinishAttack/Finish.mv1");
	animationController_->Add((int)ANIMATION_TYPE::BREAK_ATTACK, 50, ANIM_PATH + "BreakAttack/BreakAttack.mv1");

	AddNotifies((int)ANIMATION_TYPE::LIGHT_ATTACK_1, ANIM_PATH + "LightAttack/Notifies_LightAttack1.json");
	AddNotifies((int)ANIMATION_TYPE::LIGHT_ATTACK_2, ANIM_PATH + "LightAttack/Notifies_LightAttack2.json");
	AddNotifies((int)ANIMATION_TYPE::LIGHT_ATTACK_3, ANIM_PATH + "LightAttack/Notifies_LightAttack3.json");
	AddNotifies((int)ANIMATION_TYPE::LIGHT_ATTACK_4, ANIM_PATH + "LightAttack/Notifies_LightAttack4.json");
	AddNotifies((int)ANIMATION_TYPE::HEAVY_ATTACK_1, ANIM_PATH + "HeavyAttack/Notifies_HeavyAttack1.json");
	AddNotifies((int)ANIMATION_TYPE::HEAVY_ATTACK_2, ANIM_PATH + "HeavyAttack/Notifies_HeavyAttack2.json");
	AddNotifies((int)ANIMATION_TYPE::HEAVY_ATTACK_3, ANIM_PATH + "HeavyAttack/Notifies_HeavyAttack3.json");
	AddNotifies((int)ANIMATION_TYPE::HEAVY_ATTACK_4, ANIM_PATH + "HeavyAttack/Notifies_HeavyAttack4.json");
	AddNotifies((int)ANIMATION_TYPE::DIVE, ANIM_PATH + "Notifies_Dive.json");
	AddNotifies((int)ANIMATION_TYPE::EVADE, ANIM_PATH + "Notifies_Evade.json");
	AddNotifies((int)ANIMATION_TYPE::PARRY, ANIM_PATH + "Notifies_Parry.json");
	AddNotifies((int)ANIMATION_TYPE::FINISH, ANIM_PATH + "FinishAttack/Notifies_Finish.json");
	AddNotifies((int)ANIMATION_TYPE::BREAK_ATTACK, ANIM_PATH + "BreakAttack/Notifies_BreakAttack.json");
}

void SwordsMan::InitAnimation(void)
{
	animationController_->SetRootMotion((int)ANIMATION_TYPE::LIGHT_ATTACK_1, true);
	animationController_->SetRootMotion((int)ANIMATION_TYPE::LIGHT_ATTACK_2, true);
	animationController_->SetRootMotion((int)ANIMATION_TYPE::LIGHT_ATTACK_3, true);
	animationController_->SetRootMotion((int)ANIMATION_TYPE::LIGHT_ATTACK_4, true);
	animationController_->SetRootMotion((int)ANIMATION_TYPE::HEAVY_ATTACK_1, true);
	animationController_->SetRootMotion((int)ANIMATION_TYPE::HEAVY_ATTACK_2, true);
	animationController_->SetRootMotion((int)ANIMATION_TYPE::HEAVY_ATTACK_3, true);
	animationController_->SetRootMotion((int)ANIMATION_TYPE::HEAVY_ATTACK_4, true);
	animationController_->SetRootMotion((int)ANIMATION_TYPE::FINISH, true);
	animationController_->SetRootMotion((int)ANIMATION_TYPE::BREAK_ATTACK, true);

	AttackParam lightMeleeAttack;
	lightMeleeAttack.radius = 60.0f;
	lightMeleeAttack.forwardOffset = 40.0f;
	lightMeleeAttack.height = 50.0f;
	lightMeleeAttack.damage = 5;
	lightMeleeAttack.slashEffect = EFFECT::SLASH;

	AttackParam heavyMeleeAttack;
	heavyMeleeAttack.radius = 60.0f;
	heavyMeleeAttack.forwardOffset = 50.0f;
	heavyMeleeAttack.height = 50.0f;
	heavyMeleeAttack.damage = 20;
	heavyMeleeAttack.hitEffect = EFFECT::HIT_HEAVY;	// 強攻撃は大きい閃光

	// 強攻撃で飛ばす斬撃（近接の判定とは別。自分の寿命で前へ飛んで消える）
	AttackParam heavyWave;
	heavyWave.radius = 50.0f;
	heavyWave.forwardOffset = 50.0f;
	heavyWave.height = 50.0f;
	heavyWave.damage = 10;
	heavyWave.speed = 12.0f;				// 前へ飛ぶ（1フレームあたり）
	heavyWave.lifeTime = 0.8f;				// 飛んでいる秒数
	heavyWave.maxHitCount = -1;				// 何体でも貫通（同じ敵には1回）
	heavyWave.slashEffect = EFFECT::SLASH_WAVE;
	heavyWave.slashFollowSelf = true;		// エフェクトを斬撃そのものに付ける
	heavyWave.hitEffect = EFFECT::HIT_HEAVY;

	lightMeleeAttack.hitShakeSec = 0.08f;
	lightMeleeAttack.hitShakePower = 1.5f;
	RegisterAttack("LightAttack", lightMeleeAttack);
	heavyMeleeAttack.hitShakeSec = 0.12f;
	heavyMeleeAttack.hitShakePower = 3.0f;
	RegisterAttack("HeavyAttack", heavyMeleeAttack);
	heavyWave.hitShakeSec = 0.08f;
	heavyWave.hitShakePower = 1.5f;
	RegisterAttack("HeavyWave", heavyWave);

	AttackParam finish;
	finish.radius = 80.0f;
	finish.forwardOffset = 50.0f;
	finish.height = 50.0f;
	finish.damage = 50;
	finish.slashEffect = EFFECT::SLASH_HEAVY;
	finish.opensPostureWindow = true;	// 通常コンボのフィニッシュは体幹の窓を開く
	finish.hitShakeSec = 0.2f;
	finish.hitShakePower = 5.0f;
	RegisterAttack("FinishAttack", finish);

	// ブレイク攻撃（ブレイク中の敵に当たると大きく怯ませる）
	AttackParam breakAttack;
	breakAttack.radius = 80.0f;
	breakAttack.forwardOffset = 50.0f;
	breakAttack.height = 50.0f;
	breakAttack.damage = BREAK_ATTACK_DAMAGE;
	breakAttack.isBreakAttack = true;
	breakAttack.opensPostureWindow = false;
	breakAttack.slashEffect = EFFECT::SLASH_BREAK;	// 青白い斬撃（傾きは OnBeforeSpawnAttack で縦に）
	breakAttack.hitEffect = EFFECT::HIT_BREAK;
	RegisterAttack("BreakAttack", breakAttack);

	// ブレイク攻撃で飛ばす大きな斬撃（HeavyWave と同じ作り。本体と同じ敵には当たらない）
	AttackParam breakWave;
	breakWave.radius = 120.0f;
	breakWave.forwardOffset = -100.0f;		// プレイヤーの後ろから出て、プレイヤーと敵を貫いていくのを見せる
	breakWave.height = 50.0f;
	breakWave.damage = 15;
	breakWave.speed = 1.0f;					// 前へ飛ぶ（1フレームあたり。周りがスローなので、ゆっくり見せる）
	breakWave.lifeTime = 2.0f;				// 飛んでいる秒数
	breakWave.maxHitCount = -1;				// 何体でも貫通
	breakWave.slashEffect = EFFECT::SLASH_WAVE_BREAK;
	breakWave.slashFollowSelf = true;
	breakWave.hitEffect = EFFECT::HIT_HEAVY;
	breakWave.hitShakeSec = 0.1f;
	breakWave.hitShakePower = 2.0f;
	RegisterAttack("BreakWave", breakWave);

}

void SwordsMan::CreateAttack(void)
{
	RegisterState<IdleState>();
	RegisterState<MoveState>();
	RegisterState<GuardState>();
	RegisterState<EvadeState>();
	RegisterState<ParryState>();
	RegisterState<HitState>();
	RegisterState<DeathState>();

	// 攻撃ステート登録
	RegisterState<SwordsMan_LightAttack1>();
	RegisterState<SwordsMan_LightAttack2>();
	RegisterState<SwordsMan_LightAttack3>();
	RegisterState<SwordsMan_LightAttack4>();

	RegisterState<SwordsMan_HeavyAttack1>();
	RegisterState<SwordsMan_HeavyAttack2>();
	RegisterState<SwordsMan_HeavyAttack3>();
	RegisterState<SwordsMan_HeavyAttack4>();

	RegisterState<SwordsMan_BreakAttack>();
	RegisterState<SwordsMan_FinishAttack>();
	RegisterState<SwordsMan_Rush>();
}


void SwordsMan::RequestAttack(void)
{
	// バレットタイム中の攻撃 → ラッシュ
	if (IsBulletTime() && !IsIgnoreTimeScale())
	{
		ChangeState<SwordsMan_Rush>();
		ClearCombo();
		return;
	}
	// 近くにブレイク中の敵 → ブレイク攻撃
	if (EnemyBase* enemy = FindBreakTarget(BREAK_ATTACK_RANGE); enemy)
	{
		ChangeState<SwordsMan_BreakAttack>();
		ClearCombo();
		return;
	}

	// コンボ受付切れの場合は初段へ遷移して早期終了
	if (comboBufferTimer_ <= 0.0f)
	{
		if (isLightAttack_) ChangeState<SwordsMan_LightAttack1>();
		else                ChangeState<SwordsMan_HeavyAttack1>();
		ClearCombo();
		return;
	}

	// 弱攻撃ルート
	if (isLightAttack_)
	{
		if (nextLightAttackType_ == ATTACK_TYPE::LIGHT_ATTACK_2)      ChangeState<SwordsMan_LightAttack2>();
		else if (nextLightAttackType_ == ATTACK_TYPE::LIGHT_ATTACK_3) ChangeState<SwordsMan_LightAttack3>();
		else if (nextLightAttackType_ == ATTACK_TYPE::LIGHT_ATTACK_4) ChangeState<SwordsMan_LightAttack4>();
		else if (nextLightAttackType_ == ATTACK_TYPE::FINISH)         ChangeState<SwordsMan_FinishAttack>();
		ClearCombo();
		return;
	}

	// 強攻撃ルート
	if (nextHeavyAttackType_ == ATTACK_TYPE::HEAVY_ATTACK_2)      ChangeState<SwordsMan_HeavyAttack2>();
	else if (nextHeavyAttackType_ == ATTACK_TYPE::HEAVY_ATTACK_3) ChangeState<SwordsMan_HeavyAttack3>();
	else if (nextHeavyAttackType_ == ATTACK_TYPE::HEAVY_ATTACK_4) ChangeState<SwordsMan_HeavyAttack4>();
	else if (nextHeavyAttackType_ == ATTACK_TYPE::FINISH)         ChangeState<SwordsMan_FinishAttack>();

	ClearCombo();
}

void SwordsMan::OnAttackSpawned(const AttackParam& param)
{
	PlayerBase::OnAttackSpawned(param);

	// 強攻撃の判定が出たら、斬撃を飛ばす
	auto* state = GetCurrentState();

	// 振りの音（段ごと）
	if (state == GetState<SwordsMan_Rush>())             SoundManager::PlaySE(SE::RUSH_HIT);
	else if (state == GetState<SwordsMan_FinishAttack>()) SoundManager::PlaySE(SE::FINISH);
	else if (state == GetState<SwordsMan_BreakAttack>())  SoundManager::PlaySE(SE::BREAK_IMPACT);
	else if (state == GetState<SwordsMan_HeavyAttack1>() || state == GetState<SwordsMan_HeavyAttack2>() ||
		state == GetState<SwordsMan_HeavyAttack3>() || state == GetState<SwordsMan_HeavyAttack4>()) SoundManager::PlaySE(SE::SWING_HEAVY);
	else                                                  SoundManager::PlaySE(SE::SWING_LIGHT);
	if (state == GetState<SwordsMan_HeavyAttack1>() || state == GetState<SwordsMan_HeavyAttack2>() ||
		state == GetState<SwordsMan_HeavyAttack3>() || state == GetState<SwordsMan_HeavyAttack4>())
	{
		AttackParam wave = GetAttackParam("HeavyWave");
		wave.slashRoll = param.slashRoll;	// 段ごとの傾きを引き継ぐ
		wave.sharedHitList = param.sharedHitList;	// 本体と斬撃は同じ敵に片方しか当たらない
		SpawnAttack(wave, GetAttackLayer());
		SoundManager::PlaySE(SE::SLASH_WAVE);
	}

	// ブレイク攻撃の判定が出たら（敵は手前まで寄った後なので、ほぼ当たる瞬間）
	if (state == GetState<SwordsMan_BreakAttack>())
	{
		PlayBreakImpact(param);
		// 大きな斬撃を前へ飛ばす（ブレイク中の敵には本体が当たるので、後ろの敵を斬る）
		AttackParam wave = GetAttackParam("BreakWave");
		wave.slashRoll = param.slashRoll;
		wave.sharedHitList = param.sharedHitList;
		SpawnAttack(wave, GetAttackLayer());
		SoundManager::PlaySE(SE::SLASH_WAVE);
	}
}

void SwordsMan::PlayBreakImpact(const AttackParam& param)
{
	if (cameraManager_) cameraManager_->Shake(IMPACT_SHAKE_SEC, IMPACT_SHAKE_POWER);
	auto& fx = EffectManager::GetInstance();
	fx.StartScreenFlash(IMPACT_FLASH_FRAMES);
	// 衝撃波：攻撃判定の中心（プレイヤーの前）
	VECTOR pos = VAdd(transform_.pos, VScale(transform_.GetForward(), param.forwardOffset));
	pos.y += param.height;
	fx.Play(EFFECT::SHOCKWAVE, pos);
}

void SwordsMan::OnBeforeSpawnAttack(AttackParam& param, const AnimNotify& n)
{
	auto* state = GetCurrentState();

	// 段ごとの斬撃の傾き（度。モーションの振りに合わせて調整する）
	// アニメで決める（ラッシュが同じアニメを使っても、通常攻撃と同じ傾きになるように）
	struct SlashRoll { ANIMATION_TYPE anim; float roll; };
	const SlashRoll ROLLS[] =
	{
		{ ANIMATION_TYPE::LIGHT_ATTACK_1, 0.0f },	{ ANIMATION_TYPE::LIGHT_ATTACK_2, 20.0f },
		{ ANIMATION_TYPE::LIGHT_ATTACK_3, -20.0f },	{ ANIMATION_TYPE::LIGHT_ATTACK_4, 0.0f },
		{ ANIMATION_TYPE::HEAVY_ATTACK_1, 45.0f },	{ ANIMATION_TYPE::HEAVY_ATTACK_2, -45.0f },
		{ ANIMATION_TYPE::HEAVY_ATTACK_3, 90.0f },	{ ANIMATION_TYPE::HEAVY_ATTACK_4, 0.0f },
		{ ANIMATION_TYPE::BREAK_ATTACK, 90.0f },	// 振り下ろしなので縦
	};
	for (const auto& r : ROLLS)
	{
		if (param.animType == (int)r.anim) { param.slashRoll = r.roll; break; }
	}

	// 1つのアニメで何回も斬る段は、何回目か（Notify の始まりの割合）で傾きを変える
	// fromRate 以降に始まる Attack はこの傾き（後ろに書いた物が優先）
	struct HitRoll { ANIMATION_TYPE anim; float fromRate; float roll; };
	const HitRoll HIT_ROLLS[] =
	{
		{ ANIMATION_TYPE::HEAVY_ATTACK_3, 0.40f, 0.0f },	// 2回目（0.49～）は横
		{ ANIMATION_TYPE::HEAVY_ATTACK_4, 0.55f, 90.0f },	// 3回目（0.59～）は縦
	};
	for (const auto& r : HIT_ROLLS)
	{
		if (param.animType == (int)r.anim && n.startRate >= r.fromRate) param.slashRoll = r.roll;
	}

	// ラッシュ中のFinishは体幹の窓を開かない
	if (state == GetState<SwordsMan_Rush>())
	{
		param.opensPostureWindow = false;
		return;
	}
}
