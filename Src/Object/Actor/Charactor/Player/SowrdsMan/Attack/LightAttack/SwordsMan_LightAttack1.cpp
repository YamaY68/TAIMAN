#include "SwordsMan_LightAttack1.h"
#include"../../../PlayerBase.h"
#include"../../../../../../../Manager/Input/KeyManager.h"
#include"../../../../../../Common/AnimationController.h"
#include"../../../../../Camera/CameraManager.h"

#include"SwordsMan_LightAttack2.h"
#include"../HeavyAttack/SwordsMan_HeavyAttack2.h"
#include"../../../State/EvadeState.h"
#include"../../../State/IdleState.h"

void SwordsMan_LightAttack1::Enter(ActorBase* owner)
{
	isSpawned_ = false;
	isLoop_ = false;
	canChange_ = false;
	stateFrame_ = 0;
	totalAnimFrame_ = owner->GetAnimationController()->GetTotalTime();
	nextInputStartTime_ = totalAnimFrame_ * 0.4f;
	auto* player = static_cast<PlayerBase*>(owner);

	player->RotateTowardsIntendInput();

	if (auto* anim = owner->GetAnimationController())
	{
		anim->Play((int)PlayerBase::ANIMATION_TYPE::LIGHT_ATTACK_1, false);
	}

}
void SwordsMan_LightAttack1::HandleInput(ActorBase* owner)
{
	if (!canChange_)return;
	if (KEY::GetInstance().GetInfo(KEY::KEY_TYPE::LIGHTATTACK).down)
	{
		owner->ChangeState<SwordsMan_LightAttack2>();
	}
	if (KEY::GetInstance().GetInfo(KEY::KEY_TYPE::HEAVYATTACK).down)
	{
		owner->ChangeState<SwordsMan_HeavyAttack2>();
	}
	if (KEY::GetInstance().GetInfo(KEY::KEY_TYPE::EVADE).down)
	{
		auto* player = static_cast<PlayerBase*>(owner);
		auto dir = player->GetIntendInputMoveDir();
		auto* evade = player->GetState<EvadeState>();
		if (evade)evade->SetEvadeDirection(dir);
		owner->ChangeState<EvadeState>();
	}
	const float rate = owner->GetAnimationController()->GetProgressRate();
	if (!isSpawned_ && rate >= 0.15f)
	{
		isSpawned_ = true;
		AttackParam p;
		p.radius = 50.0f;
		p.forwardOffset = 50.0f;
		p.height = 50.0f;
		p.lifeTime = 0.5f;
		owner->SpawnAttack(p, ColliderLayer::PLAYER_ATTACK);
	}
}

void SwordsMan_LightAttack1::Update(ActorBase* owner)
{
	auto* anim = owner->GetAnimationController();
	if (!anim)
	{
		owner->ChangeState<IdleState>();
		return; 
	}
	if (anim->IsEnd())
	{
		owner->ChangeState<IdleState>();
	}
}

void SwordsMan_LightAttack1::Exit(ActorBase* owner)
{
	auto* player = static_cast<PlayerBase*>(owner);
	if (!player)return;
	player->SetNextComboChoices(PlayerBase::ATTACK_TYPE::LIGHT_ATTACK_2,PlayerBase::ATTACK_TYPE::HEAVY_ATTACK_2);
	player->SetComboBuffer(15.0f);
}
