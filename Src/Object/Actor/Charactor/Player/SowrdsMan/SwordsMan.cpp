#include "SwordsMan.h"
#include<memory>
#include"../../../../Common/AnimationController.h"
#include"../../../../../Utility/AsoUtility.h"
#include"../State/CommonStates.h"
#include"../../../Camera/CameraManager.h"
#include"Attack/SwordsManAttackHeaders.h"
#include"../../../../../Manager/Event/EventManager.h"
#include"../../../../../Manager/Event/Events.h"
#include"../../../../../Manager/Resource/ResourceManager.h"
#include"../../../../../Application.h"

const std::string ANIM_PATH = "Data/Model/Player/SowrdMan/";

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
	InitAnimation();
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
}

void SwordsMan::SubDraw(void)
{
	DrawFormatString(0, 10, 0xffffff, "State:%s", GetCurrentState()->GetName());
	DrawFormatString(0, 20, 0xffffff, "frame:%d", GetCurrentState()->GetStateFrame());
	DrawFormatString(0, 60, 0xffffff, "pos:[%.2f, %.2f, %.2f]", transform_.pos.x, transform_.pos.y, transform_.pos.z);
}

void SwordsMan::SubRelease(void)
{
}

void SwordsMan::InitCollider(void)
{
	Collider collider;
	collider.shape = CollisionShape::CAPSULE;
	collider.layer = ColliderLayer::ACTOR;
	collider.mask = ColliderFilter::MakeMask({ ColliderLayer::ACTOR,ColliderLayer::STAGE });
	collider.isActive = true;
	collider.isTrigger = false;
	collider.capsule.radius = 10.0f;
	collider.capsule.localTop = VGet(0.0f, 10.0f, 0.0f);
	collider.capsule.localDown = VGet(0.0f, -10.0f, 0.0f);
	AddCollider(collider);
}

void SwordsMan::LoadAnimation(void)
{
	animationController_->Add((int)ANIMATION_TYPE::IDLE, 30, ANIM_PATH + "Idle.mv1");
	animationController_->Add((int)ANIMATION_TYPE::WALK, 14, ANIM_PATH + "Walk.mv1");
	animationController_->Add((int)ANIMATION_TYPE::RUN, 40, ANIM_PATH + "Run.mv1");
	animationController_->Add((int)ANIMATION_TYPE::GUARD, 30, ANIM_PATH + "Guard.mv1");
	animationController_->Add((int)ANIMATION_TYPE::EVADE, 90, ANIM_PATH + "Evade.mv1");
	animationController_->Add((int)ANIMATION_TYPE::DIVE, 90, ANIM_PATH + "Dive.mv1");
	animationController_->Add((int)ANIMATION_TYPE::PARRY, 90, ANIM_PATH + "Parry.mv1");
	animationController_->Add((int)ANIMATION_TYPE::RIGHT_WALK, 20, ANIM_PATH + "RightWalk.mv1");
	animationController_->Add((int)ANIMATION_TYPE::LEFT_WALK, 20, ANIM_PATH + "LeftWalk.mv1");
	animationController_->Add((int)ANIMATION_TYPE::LIGHT_ATTACK_1, 70, ANIM_PATH + "LightAttack/LightAttack1.mv1");
	animationController_->Add((int)ANIMATION_TYPE::LIGHT_ATTACK_2, 70, ANIM_PATH + "LightAttack/LightAttack2.mv1");
	animationController_->Add((int)ANIMATION_TYPE::LIGHT_ATTACK_3, 70, ANIM_PATH + "LightAttack/LightAttack3.mv1");
	animationController_->Add((int)ANIMATION_TYPE::LIGHT_ATTACK_4, 70, ANIM_PATH + "LightAttack/LightAttack4.mv1");
	animationController_->Add((int)ANIMATION_TYPE::HEAVY_ATTACK_1, 70, ANIM_PATH + "HeavyAttack/HeavyAttack1.mv1");
	animationController_->Add((int)ANIMATION_TYPE::HEAVY_ATTACK_2, 70, ANIM_PATH + "HeavyAttack/HeavyAttack2.mv1");
	animationController_->Add((int)ANIMATION_TYPE::HEAVY_ATTACK_3, 70, ANIM_PATH + "HeavyAttack/HeavyAttack3.mv1");
	animationController_->Add((int)ANIMATION_TYPE::HEAVY_ATTACK_4, 70, ANIM_PATH + "HeavyAttack/HeavyAttack4.mv1");
	animationController_->Add((int)ANIMATION_TYPE::FINISH, 70, ANIM_PATH + "FinishAttack/Finish.mv1");

	AddNotifies((int)ANIMATION_TYPE::LIGHT_ATTACK_1, ANIM_PATH + "LightAttack/Notifies_LightAttack1.json");
	AddNotifies((int)ANIMATION_TYPE::LIGHT_ATTACK_2, ANIM_PATH + "LightAttack/Notifies_LightAttack2.json");
	AddNotifies((int)ANIMATION_TYPE::LIGHT_ATTACK_3, ANIM_PATH + "LightAttack/Notifies_LightAttack3.json");
	AddNotifies((int)ANIMATION_TYPE::LIGHT_ATTACK_4, ANIM_PATH + "LightAttack/Notifies_LightAttack4.json");
	AddNotifies((int)ANIMATION_TYPE::HEAVY_ATTACK_1, ANIM_PATH + "HeavyAttack/Notifies_HeavyAttack1.json");
	AddNotifies((int)ANIMATION_TYPE::HEAVY_ATTACK_2, ANIM_PATH + "HeavyAttack/Notifies_HeavyAttack2.json");
	AddNotifies((int)ANIMATION_TYPE::HEAVY_ATTACK_3, ANIM_PATH + "HeavyAttack/Notifies_HeavyAttack3.json");
	AddNotifies((int)ANIMATION_TYPE::HEAVY_ATTACK_4, ANIM_PATH + "HeavyAttack/Notifies_HeavyAttack4.json");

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

	AttackParam lightMeleeAttack;
	lightMeleeAttack.radius = 60.0f;
	lightMeleeAttack.forwardOffset = 40.0f;
	lightMeleeAttack.height = 50.0f;

	AttackParam heavyMeleeAttack;
	heavyMeleeAttack.radius = 60.0f;
	heavyMeleeAttack.forwardOffset = 50.0f;
	heavyMeleeAttack.height = 50.0f;

	attackTable_["LightAttack"] = lightMeleeAttack;
	attackTable_["HeavyAttack"] = heavyMeleeAttack;

}

void SwordsMan::CreateAttack(void)
{
	RegisterState<IdleState>();
	RegisterState<MoveState>();
	RegisterState<GuardState>();
	RegisterState<EvadeState>();
	RegisterState<ParryState>();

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
}

void SwordsMan::OnHit(const HitContext& context)
{
	if (context.otherCollider && context.otherCollider->layer == ColliderLayer::ENEMY_ATTACK)
	{
		if (stateMachine_.GetCurrentState() == stateMachine_.GetState<ParryState>())
		{
			BulletTimeEvent ev{
				.timeScale_ = 0.2f ,
				.duration_ = 60.0f
			};
			EventManager::GetInstance().Publish(ev);
			return;
		}
	}
}

void SwordsMan::RequestAttack(void)
{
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
