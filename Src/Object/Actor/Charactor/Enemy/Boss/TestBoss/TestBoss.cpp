#include "TestBoss.h"
#include"../State/BossIdleState.h"
#include"../State/BossIntroState.h"
#include"../State/BossChaseState.h"
#include"../State/BossAttackState.h"
#include"../State/BossRepositionState.h"
#include"../State/BossGuardState.h"
#include"../State/BossEvadeState.h"
#include"../../CommonState/EnemyHitState.h"
#include"../../CommonState/EnemyBreakState.h"
#include"../../CommonState/EnemyBreakHitState.h"
#include"../../CommonState/EnemyParriedState.h"
#include"../../CommonState/EnemyDeathState.h"
#include"../../../../../Common/AnimationController.h"
#include"../../../../../../Manager/Resource/ResourceManager.h"
#include"../../../../../../Utility/AsoUtility.h"
#include"../../../../../../Common/GameSettings.h"
#include"../../../../../../Manager/Effect/EffectManager.h"
#include"../../../../../../Manager/Sound/SoundManager.h"
#include"../../../../../../Manager/Scene/SceneManager.h"
#include<cmath>

namespace
{
	const std::string ANIM_PATH = "Data/Model/Enemy/TestEnemy/Animation/";
	const VECTOR BLADE_GLOW_COLOR = { 1.0f, 0.12f, 0.06f };	// 刃の光と点光源の色

	// 難易度ごとの値（並びは DIFFICULTY と同じ順）
	struct BossDifficulty
	{
		int hp;					// HP
		float damageScale;		// 攻撃力の倍率（技のダメージに掛ける）
		int idleMinFrames;		// 攻撃の前の待ち（最小）
		int idleMaxFrames;		// 攻撃の前の待ち（最大）
		int attackCooldown;		// 技と技の間の最低間隔
		float moveSpeed;		// 移動の速さ
		float maxPosture;		// 体幹の最大値
		int breakFrames;		// ブレイクの長さ
		bool useJumpAttack;		// ジャンプ攻撃を使うか（false ならガード反撃もなし）
		float counterHpRate;	// HP割合がこれ未満でガード反撃を使う
		bool useClawWave;		// 強化中（第2段階）に赤黒い斬撃を飛ばすか
		bool enragedFromStart;	// 最初から強化（刃の光・オーラ・斬撃）した状態で始めるか
		bool useEnrage;			// 第2段階で強化（刃の光・オーラ）するか（false なら第2段階でも見た目は変えない）
	};
	const BossDifficulty DIFFICULTY_TABLE[(int)DIFFICULTY::MAX] =
	{
		//  hp   dmg   idle      cool  move  posture break jump   counter wave   fromStart enrage
		{ 350, 0.7f, 40, 70,   70,  2.0f,  70.0f, 360, false, 0.0f, false, false,    false },	// EASY：爪は光らない
		{ 500, 1.0f, 20, 40,   40,  2.5f, 100.0f, 300, true,  0.5f, true,  false,    true  },	// NORMAL
		{ 650, 1.3f, 10, 25,   25,  3.0f, 130.0f, 240, true,  0.7f, true,  true,     true  },	// HARD：最初からふつうの第2段階
	};

	const BossDifficulty& Tune(void)
	{
		return DIFFICULTY_TABLE[(int)GameSettings::GetDifficulty()];
	}

	// 難易度の攻撃力の倍率を掛ける（0 にはしない）
	int ScaleDamage(int damage)
	{
		int d = (int)(damage * Tune().damageScale + 0.5f);
		return d < 1 ? 1 : d;
	}
}

TestBoss::TestBoss(void)
{
}

TestBoss::~TestBoss(void)
{
}

void TestBoss::SubLoad(void)
{
	transform_.modelId = ResourceManager::GetInstance().LoadModelDuplicate(SRC::ENEMY_TEST);
	transform_.scl = VGet(0.8f, 0.8f, 0.8f);
	transform_.pos = VGet(0.0f, 60.0f, 400.0f);
	// モデルの正面合わせ（向きが逆ならここを調整）
	transform_.quaRotLocal = Quaternion::Euler(VGet(0, AsoUtility::Deg2RadF(180), 0));
	animationController_ = std::make_unique<AnimationController>(transform_.modelId);
	handFrame_ = MV1SearchFrame(transform_.modelId, "mixamorig:LeftHand");
	foreArmFrame_ = MV1SearchFrame(transform_.modelId, "mixamorig:LeftForeArm");
}

void TestBoss::SubInit(void)
{
	kind_ = ENTITY_KIND::ENEMY;
	bodyType_ = BodyType::DYNAMIC;
	canLockOn_ = true;
	const BossDifficulty& tune = Tune();	// 難易度ごとの値（DIFFICULTY_TABLE）
	InitHp(tune.hp);

	// ===== 調整用パラメータ =====
	param_.searchRange = 3000.0f;
	param_.attackRange = 100.0f;		// これより近づいたら歩くのをやめる
	param_.moveSpeed = tune.moveSpeed;
	param_.turnRate = 0.1f;
	param_.attackCooldown = tune.attackCooldown;	// 技と技の間の最低間隔
	param_.canFlinch = true;			// Idle中のみ怯む（ステート側で制御）
	param_.flinchGuardFrames = 120;		// 怯んだ後2秒は怯まない（ハメ防止）
	param_.flinchInBulletTime = true;	// バレットタイム中は必ず怯む
	param_.faceAttacker = true;

	param_.maxPosture = tune.maxPosture;
	param_.parryPostureDamage = 20.0f;
	param_.windowHitPostureDamage = 10.0f;
	param_.postureWindowFrames = 180;
	param_.breakFrames = tune.breakFrames;
	param_.breakTimeoutRestoreRate = 1.0f;

	// 行動の間合い（移動→Idle→攻撃。攻撃後は位置取りを挟む）
	param_.idleMinFrames = tune.idleMinFrames;
	param_.idleMaxFrames = tune.idleMaxFrames;
	param_.strafeSpeed = 2.0f;
	param_.backSpeed = 2.0f;
	param_.repositionMinFrames = 40;
	param_.repositionMaxFrames = 90;
	param_.backOffDistance = 120.0f;
	param_.approachTimeoutFrames = 180;
	param_.attackWindupFrames = 10;
	param_.guardMinFrames = 120;
	param_.guardMaxFrames = 240;

	// ガード反撃（HP割合が counterHpRate 未満：ガード中の被弾で回避→スロー→ジャンプ攻撃）
	param_.counterHpRate = tune.counterHpRate;
	param_.guardOnlyFrames = 20;
	param_.counterBulletScale = 0.5f;
	param_.counterBulletMaxFrames = 300;
	param_.counterFxFrames = 36;
	param_.jumpLandOffset = 30.0f;

	// ===== 技の表 =====
	//          combo                                               min    max   weight cooldown
	AddAttack({ { (int)BOSS_ANIM::THRUST },                          0.0f, 150.0f, 3,   0 });
	AddAttack({ { (int)BOSS_ANIM::HORIZON, (int)BOSS_ANIM::OVERHAND }, 0.0f, 150.0f, 2, 120 });
	if (tune.useJumpAttack)
	{
		const int jumpAttack =
		AddAttack({ { (int)BOSS_ANIM::JUMP_ATTACK },                   300.0f, 600.0f, 1, 300 });
		SetCounterAttack(jumpAttack);	// ガード反撃で使う（無ければガード反撃なし）
	}
	// ガード（攻撃と同じく選ばれる。射程まで移動してから構える）
	AddAttack({ { (int)ANIMATION_TYPE::GUARD },                     0.0f, 200.0f, 2, 300, BossAttack::TYPE::GUARD });

	ChangeState<BossIntroState>();	// 登場演出から（GameModeBoss が StartBattle を呼ぶと待機へ）
}

void TestBoss::SubDraw(void)
{
	BossBase::SubDraw();	// HP・体幹ゲージ
#ifdef _DEBUG
	DrawFormatString(0, 100, 0xffffff, "Boss HP: %d  Posture: %.0f  Window: %d  State: %s",
		GetHp(), GetPosture(), IsPostureWindowOpen() ? 1 : 0, GetCurrentStateName());
#endif
}

void TestBoss::SubRelease(void)
{
}

void TestBoss::InitCollider(void)
{
	Collider collider;
	collider.shape = CollisionShape::CAPSULE;
	collider.layer = ColliderLayer::ENEMY;
	collider.mask = ColliderFilter::MakeMask({ ColliderLayer::PLAYER,ColliderLayer::ENEMY,ColliderLayer::STAGE });
	collider.isActive = true;
	collider.isTrigger = false;
	collider.capsule.radius = 35.0f;
	// 下端（localDown.y - radius）を足元（原点）にそろえる
	collider.capsule.localTop = VGet(0.0f, 110.0f, 0.0f);
	collider.capsule.localDown = VGet(0.0f, 35.0f, 0.0f);
	collider.penetrationRatio = 0;
	collider.isDebug = true;
	collider.debugColor = GetColor(0, 255, 0);
	AddCollider(collider);
}

void TestBoss::LoadAnimation(void)
{
	animationController_->Add((int)ANIMATION_TYPE::IDLE, 30, ANIM_PATH + "Orc Idle.mv1");
	animationController_->Add((int)ANIMATION_TYPE::WALK, 30, ANIM_PATH + "Walking.mv1");
	animationController_->Add((int)ANIMATION_TYPE::HIT, 45, ANIM_PATH + "LightHit.mv1");
	animationController_->Add((int)ANIMATION_TYPE::BREAK, 45, ANIM_PATH + "HeavyHit_3.mv1");
	animationController_->Add((int)ANIMATION_TYPE::STUN, 30, ANIM_PATH + "Stun.mv1");
	animationController_->Add((int)ANIMATION_TYPE::PARRIED, 45, ANIM_PATH + "HeavyHit.mv1");
	animationController_->Add((int)ANIMATION_TYPE::BREAK_HIT, 45, ANIM_PATH + "HeavyHit_2.mv1");
	animationController_->Add((int)ANIMATION_TYPE::DEATH, 30, ANIM_PATH + "Death.mv1");
	animationController_->Add((int)ANIMATION_TYPE::GUARD, 30, ANIM_PATH + "Guard.mv1");
	animationController_->Add((int)ANIMATION_TYPE::LEFT_WALK, 30, ANIM_PATH + "LeftWalk.mv1");
	animationController_->Add((int)ANIMATION_TYPE::RIGHT_WALK, 30, ANIM_PATH + "RightWalk.mv1");
	animationController_->Add((int)ANIMATION_TYPE::BACK_WALK, 30, ANIM_PATH + "BackWalk.mv1");
	animationController_->Add((int)ANIMATION_TYPE::EVADE, 45, ANIM_PATH + "Evade.mv1");

	animationController_->Add((int)BOSS_ANIM::THRUST, 45, ANIM_PATH + "Thrust.mv1");
	animationController_->Add((int)BOSS_ANIM::HORIZON, 60, ANIM_PATH + "HorizonAttackn.mv1");
	animationController_->Add((int)BOSS_ANIM::OVERHAND, 60, ANIM_PATH + "OverhandAttack.mv1");
	animationController_->Add((int)BOSS_ANIM::JUMP_ATTACK, 60, ANIM_PATH + "JumpAttack.mv1");
	animationController_->Add((int)BOSS_ANIM::INTRO, 30, ANIM_PATH + "Intro.mv1");

	// 攻撃判定はNotify("Attack", arg=攻撃名)で出す。argはInitAnimationのRegisterAttackと合わせる
	AddNotifies((int)BOSS_ANIM::THRUST, ANIM_PATH + "Notifies_Thrust.json");
	AddNotifies((int)BOSS_ANIM::HORIZON, ANIM_PATH + "Notifies_HorizonAttack.json");
	AddNotifies((int)BOSS_ANIM::OVERHAND, ANIM_PATH + "Notifies_OverhandAttack.json");
	AddNotifies((int)BOSS_ANIM::JUMP_ATTACK, ANIM_PATH + "Notifies_JumpAttack.json");
}

void TestBoss::InitAnimation(void)
{
	// 攻撃の踏み込みに合わせて座標（カプセル）も動かす
	animationController_->SetRootMotion((int)BOSS_ANIM::THRUST, true);
	animationController_->SetRootMotion((int)BOSS_ANIM::HORIZON, true);
	animationController_->SetRootMotion((int)BOSS_ANIM::OVERHAND, true);
	animationController_->SetRootMotion((int)BOSS_ANIM::JUMP_ATTACK, true);	// JumpMove区間のXZは補間で上書き
	animationController_->SetRootMotion((int)ANIMATION_TYPE::EVADE, true);

	AttackParam thrust;
	thrust.radius = 50.0f;
	thrust.forwardOffset = 60.0f;
	thrust.height = 40.0f;
	thrust.damage = ScaleDamage(5);
	thrust.hitEffect = EFFECT::HIT_DAMAGE;	// プレイヤーに当たった時は赤い閃光
	thrust.hitShakeSec = 0.15f;
	thrust.hitShakePower = 4.0f;
	RegisterAttack("Thrust", thrust);

	AttackParam horizon;
	horizon.radius = 90.0f;
	horizon.forwardOffset = 50.0f;
	horizon.height = 30.0f;
	horizon.damage = ScaleDamage(8);
	horizon.hitEffect = EFFECT::HIT_DAMAGE;	// プレイヤーに当たった時は赤い閃光
	horizon.hitShakeSec = 0.15f;
	horizon.hitShakePower = 4.0f;
	RegisterAttack("HorizonAttack", horizon);

	AttackParam overhand;
	overhand.radius = 60.0f;
	overhand.forwardOffset = 70.0f;
	overhand.height = 40.0f;
	overhand.damage = ScaleDamage(15);
	overhand.hitEffect = EFFECT::HIT_DAMAGE;	// プレイヤーに当たった時は赤い閃光
	overhand.hitShakeSec = 0.15f;
	overhand.hitShakePower = 4.0f;
	RegisterAttack("OverhandAttack", overhand);

	AttackParam jump;
	jump.radius = 100.0f;
	jump.forwardOffset = 40.0f;
	jump.height = 20.0f;
	jump.damage = ScaleDamage(15);
	jump.hitEffect = EFFECT::HIT_DAMAGE;	// プレイヤーに当たった時は赤い閃光
	jump.hitShakeSec = 0.2f;
	jump.hitShakePower = 5.0f;
	RegisterAttack("JumpAttack", jump);

	// 第2段階の赤黒い斬撃（近接の判定とは別。自分の寿命で前へ飛んで消える。プレイヤーの HeavyWave と同じ作り）
	AttackParam clawWave;
	clawWave.radius = 50.0f;
	clawWave.forwardOffset = 60.0f;
	clawWave.height = 50.0f;
	clawWave.damage = ScaleDamage(8);
	clawWave.speed = 10.0f;				// 前へ飛ぶ（1フレームあたり）
	clawWave.lifeTime = 1.0f;			// 飛んでいる秒数
	clawWave.maxHitCount = -1;			// 貫通（同じ相手には1回）
	clawWave.slashEffect = EFFECT::SLASH_WAVE_DARK;
	clawWave.slashFollowSelf = true;	// エフェクトを斬撃そのものに付ける
	clawWave.hitEffect = EFFECT::HIT_DAMAGE;
	clawWave.hitShakeSec = 0.12f;
	clawWave.hitShakePower = 3.0f;
	RegisterAttack("ClawWave", clawWave);
}

// 強化中か：第2段階（HP割合が phase2HpRate 以下）か、最初から強化する難易度（むずかしい）
// かんたん（useEnrage が false）は第2段階でも強化しない
bool TestBoss::IsEnraged(void) const
{
	if (!Tune().useEnrage) return false;
	return IsPhase2() || Tune().enragedFromStart;
}

void TestBoss::EnemyUpdate(void)
{
	BossBase::EnemyUpdate();
	UpdateBladeAura();
	if (IsEnraged() && !IsHpZero()) bladeGlowFrame_ += 1.0f;
}

// 第2段階：BLADE_GLOW_FADE_IN かけて光り切り、その後は少し脈打つ（死んだら消す）
float TestBoss::GetBladeGlow(void) const
{
	if (!IsEnraged() || IsHpZero()) return 0.0f;
	const float in = (std::min)(bladeGlowFrame_ / BLADE_GLOW_FADE_IN, 1.0f);
	const float pulse = 1.0f - BLADE_GLOW_PULSE * 0.5f * (1.0f + std::sin(bladeGlowFrame_ * 0.08f));
	return BLADE_GLOW_MAX * in * pulse;
}

void TestBoss::Draw3D(void)
{
	if (transform_.modelId == -1 || material_ == nullptr) return;
	auto& renderer = SceneManager::GetInstance().GetRenderer();
	const float g = GetBladeGlow();
	renderer.Submit(transform_.modelId, *material_, { BLADE_GLOW_COLOR.x * g, BLADE_GLOW_COLOR.y * g, BLADE_GLOW_COLOR.z * g, 0.0f });

	// 刃が光っている間は、周りも赤く照らす（刃の真ん中あたり）
	if (g > 0.01f && handFrame_ != -1 && foreArmFrame_ != -1)
	{
		const VECTOR hand = MV1GetFramePosition(transform_.modelId, handFrame_);
		const VECTOR foreArm = MV1GetFramePosition(transform_.modelId, foreArmFrame_);
		const VECTOR p = VAdd(hand, VScale(VSub(hand, foreArm), BLADE_LEN_RATE * 0.5f));
		sk::PointLight light;
		light.position = { p.x, p.y, p.z };
		light.color = { BLADE_GLOW_COLOR.x, BLADE_GLOW_COLOR.y, BLADE_GLOW_COLOR.z };
		light.intensity = BLADE_LIGHT_INTENSITY * g / BLADE_GLOW_MAX;
		light.range = BLADE_LIGHT_RANGE;
		renderer.SubmitPointLight(light);
	}
}

void TestBoss::UpdateBladeAura(void)
{
	if (!IsEnraged() || IsHpZero() || handFrame_ == -1 || foreArmFrame_ == -1) return;
	if (++auraTimer_ < AURA_INTERVAL) return;
	auraTimer_ = 0;

	// 刃：手から、前腕→手の向きへ前腕の BLADE_LEN_RATE 倍まで伸びているとして、その上のランダムな位置に出す
	const VECTOR hand = MV1GetFramePosition(transform_.modelId, handFrame_);
	const VECTOR foreArm = MV1GetFramePosition(transform_.modelId, foreArmFrame_);
	const VECTOR arm = VSub(hand, foreArm);
	const float armLen = VSize(arm);
	if (armLen < 0.001f) return;
	const VECTOR dir = VScale(arm, 1.0f / armLen);

	auto& fx = EffectManager::GetInstance();
	for (int i = 0; i < AURA_COUNT; i++)
	{
		const float t = GetRand(1000) / 1000.0f;
		const VECTOR pos = VAdd(hand, VScale(dir, armLen * BLADE_LEN_RATE * t));
		fx.Play(EFFECT::CLAW_AURA, pos, 1.0f, VGet(0.0f, 1.0f, 0.0f));	// 上へ昇る
	}
}

void TestBoss::OnAttackSpawned(const AttackParam& param)
{
	BossBase::OnAttackSpawned(param);
	// ジャンプ攻撃は判定が出る時が着地
	SoundManager::PlaySE(param.animType == (int)BOSS_ANIM::JUMP_ATTACK ? SE::BOSS_JUMP_LAND : SE::BOSS_SWING);
	if (!IsEnraged() || !Tune().useClawWave) return;

	// 横斬りは水平、振り下ろしは縦の斬撃
	float roll = 0.0f;
	if (param.animType == (int)BOSS_ANIM::HORIZON) roll = 0.0f;
	else if (param.animType == (int)BOSS_ANIM::OVERHAND) roll = 90.0f;
	else return;

	AttackParam wave = GetAttackParam("ClawWave");
	wave.slashRoll = roll;
	wave.sharedHitList = param.sharedHitList;	// 爪と斬撃は同じ相手に片方しか当たらない
	SpawnAttack(wave, GetAttackLayer());
	SoundManager::PlaySE(SE::BOSS_CLAW_WAVE);
}

void TestBoss::CreateState(void)
{
	RegisterState<BossIntroState>();
	RegisterState<BossIdleState>();
	RegisterState<BossChaseState>();
	RegisterState<BossAttackState>();
	RegisterState<BossRepositionState>();
	RegisterState<BossGuardState>();
	RegisterState<BossEvadeState>();
	RegisterState<EnemyHitState>();
	RegisterState<EnemyBreakState>();
	RegisterState<EnemyBreakHitState>();
	RegisterState<EnemyParriedState>();
	RegisterState<EnemyDeathState>();
}
