#include "TestBoss.h"
#include"../State/BossIdleState.h"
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

namespace
{
	const std::string ANIM_PATH = "Data/Model/Enemy/TestEnemy/Animation/";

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
	};
	const BossDifficulty DIFFICULTY_TABLE[(int)DIFFICULTY::MAX] =
	{
		//  hp   dmg   idle      cool  move  posture break jump   counter
		{ 350, 0.7f, 40, 70,   70,  2.0f,  70.0f, 360, false, 0.0f },	// EASY
		{ 500, 1.0f, 20, 40,   40,  2.5f, 100.0f, 300, true,  0.5f },	// NORMAL
		{ 650, 1.3f, 10, 25,   25,  3.0f, 130.0f, 240, true,  0.7f },	// HARD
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

	ChangeState<BossIdleState>();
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
}

void TestBoss::CreateState(void)
{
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
