#include "TestEnemy.h"
#include"../CommonState/EnemyIdleState.h"
#include"../CommonState/EnemyChaseState.h"
#include"../CommonState/EnemyHitState.h"
#include"../CommonState/EnemyAttackState.h"
#include"../../../../../Utility/AsoUtility.h"
#include"../../../../Common/AnimationController.h"
#include"../../../../../Manager/Resource/ResourceManager.h"
const std::string ANIM_PATH = "Data/Model/Enemy/TestEnemy/Animation/";

TestEnemy::TestEnemy(void)
{
}

TestEnemy::~TestEnemy(void)
{
}

void TestEnemy::SubLoad(void)
{
	transform_.modelId = ResourceManager::GetInstance().LoadModelDuplicate(SRC::ENEMY_TEST);
	transform_.scl = VGet(0.5f, 0.5f, 0.5f);
	// モデルの正面合わせ（プレイヤーと同じくMixamo想定。向きが逆ならここを調整）
	transform_.quaRotLocal = Quaternion::Euler(VGet(0, AsoUtility::Deg2RadF(180), 0));
	transform_.pos = VGet(0.0f, 60.0f, 200.0f); // プレイヤーの前方に配置
	animationController_ = std::make_unique<AnimationController>(transform_.modelId);
}

void TestEnemy::SubInit(void)
{
	InitState();
	kind_ = ENTITY_KIND::ENEMY;
	bodyType_ = BodyType::DYNAMIC;
	canLockOn_ = true;
	InitHp(100);

	// 調整用パラメータ
	param_.searchRange = 1500.0f;
	param_.attackRange = 80.0f;
	param_.moveSpeed = 2.0f;
	param_.turnRate = 0.2f;
	param_.attackCooldown = 60;
	param_.canFlinch = true;
	param_.faceAttacker = true;
	param_.maxPosture = 0.0f;	// 雑魚は体幹なし


	ChangeState<EnemyIdleState>();

}

void TestEnemy::SubDraw(void)
{
#ifdef _DEBUG
	DrawFormatString(0, 80, 0xffffff, "Enemy HP: %d", GetHp());
#endif
}

void TestEnemy::SubRelease(void)
{
}

void TestEnemy::InitCollider(void)
{
	Collider collider;
	collider.shape = CollisionShape::CAPSULE;
	collider.layer = ColliderLayer::ENEMY;
	collider.mask = ColliderFilter::MakeMask({ ColliderLayer::PLAYER,ColliderLayer::ENEMY,ColliderLayer::STAGE });
	collider.isActive = true;
	collider.isTrigger = false;
	collider.capsule.radius = 20.0f;
	// 下端（localDown.y - radius）を足元（原点）にそろえる
	collider.capsule.localTop = VGet(0.0f, 60.0f, 0.0f);
	collider.capsule.localDown = VGet(0.0f, 20.0f, 0.0f);
	collider.penetrationRatio = 0;
	AddCollider(collider);
}

void TestEnemy::OnHit(const HitContext& context)
{
}

void TestEnemy::InitState(void)
{
}

void TestEnemy::LoadAnimation(void)
{
	animationController_->Add((int)ANIMATION_TYPE::IDLE, 30, ANIM_PATH + "Orc Idle.mv1");
	animationController_->Add((int)ANIMATION_TYPE::WALK, 30, ANIM_PATH + "Walking.mv1");
	animationController_->Add((int)ANIMATION_TYPE::HIT, 60, ANIM_PATH + "LightHit.mv1");
	animationController_->Add((int)ANIMATION_TYPE::ATTACK, 60, ANIM_PATH + "Thrust.mv1");

	// 攻撃判定はNotify("Attack", arg="Thrust")で出す
	AddNotifies((int)ANIMATION_TYPE::ATTACK, ANIM_PATH + "Notifies_Thrust.json");

}

void TestEnemy::InitAnimation(void)
{
	// Notifyのargと名前を合わせる
	AttackParam thrust;
	thrust.radius = 40.0f;
	thrust.forwardOffset = 40.0f;
	thrust.height = 50.0f;
	thrust.damage = 5;
	thrust.hitEffect = EFFECT::HIT_DAMAGE;	// プレイヤーに当たった時は赤い閃光
	thrust.hitShakeSec = 0.12f;
	thrust.hitShakePower = 3.0f;
	RegisterAttack("Thrust", thrust);
}

void TestEnemy::CreateState(void)
{
	RegisterState<EnemyIdleState>();
	RegisterState<EnemyChaseState>();
	RegisterState<EnemyHitState>();
	RegisterState<EnemyAttackState>();
}
