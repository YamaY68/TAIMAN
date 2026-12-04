#include "AttackObject.h"
#include"../../Manager/ActorManager/ActorManager.h"
#include"../../../Manager/Scene/SceneManager.h"
#include"../../Common/AnimationController.h"
#include"../Damage/DamageInfo.h"
#include"../Damage/IDamageable.h"
#include"../Charactor/CharactorBase.h"

AttackObject::AttackObject(EntityID ownerID, IActorWorld* world, const AttackParam& param, ColliderLayer layer)
: ownerID_(ownerID), world_(world), param_(param), layer_(layer)
{
	bodyType_ = BodyType::STATIC;
}

void AttackObject::SubInit(void)
{
	if (ActorBase* owner = GetOwner())
	{
		const Transform& t = owner->GetTransform();
		dir_ = t.GetForward();
		transform_.pos = VAdd(t.pos, 
			VAdd(VScale(dir_, param_.forwardOffset),VGet(0.0f, param_.height, 0.0f))
		);
	}
	else
	{
		isDead_ = true;
	}
}

void AttackObject::SubUpdate(void)
{
if (isDead_) return;
    UpdatePosition();
	UpdateLifeTime();
}

void AttackObject::SubDraw(void)
{
	// コライダーの描画はActorBase::Drawで行う
}

void AttackObject::InitCollider(void)
{
    Collider c;
    c.shape = CollisionShape::SPHERE;
    c.sphere.radius = param_.radius;
    c.layer = layer_;
    // 自陣営の攻撃は味方に当たらない
    switch (layer_)
    {
    case ColliderLayer::PLAYER_ATTACK:
        c.mask = ColliderFilter::MakeMask({ ColliderLayer::ENEMY });
        break;
    case ColliderLayer::ENEMY_ATTACK:
        c.mask = ColliderFilter::MakeMask({ ColliderLayer::PLAYER });
        break;
    default:
        c.mask = ColliderFilter::MakeMask({ ColliderLayer::ACTOR, ColliderLayer::PLAYER, ColliderLayer::ENEMY });
        break;
    }
    c.isTrigger = true;
    c.isDebug = true;
    c.debugColor = GetColor(255, 128, 0);
    AddCollider(c);
}

void AttackObject::OnHit(const HitContext& context)
{
	if (isDead_ || !context.otherActor) return;
    // 本体コライダー以外（センサー等）にはダメージ処理しない
    if (!context.otherCollider ||
        (context.otherCollider->layer != ColliderLayer::PLAYER &&
         context.otherCollider->layer != ColliderLayer::ENEMY)) return;
    EntityID id = context.otherActor->GetEntityID();
    if (id == ownerID_) return;
    if (std::find(hitList_.begin(), hitList_.end(), id) != hitList_.end()) return;
    if (param_.maxHitCount >= 0 && (int)hitList_.size() >= param_.maxHitCount) return;

    hitList_.push_back(id);
	auto* target = dynamic_cast<IDamageable*>(context.otherActor);
	if (!target) return;                        // ダメージを受けないもの（ステージなど）

	DamageInfo info;
	info.damage = param_.damage;
	info.attackerId = ownerID_;
	info.hitDir = dir_;
	info.postureDamage = param_.postureDamage;
	info.opensPostureWindow = param_.opensPostureWindow;
	info.isBreakAttack = param_.isBreakAttack;

	switch (target->TakeDamage(info))
	{
	case DamageResult::PARRIED:
		if (auto* owner = dynamic_cast<CharactorBase*>(GetOwner()))
		{
			owner->OnAttackParried();
		}
		isDead_ = true;
		break;
	case DamageResult::HIT:
		// 将来：ヒットストップなど
		break;
	case DamageResult::IGNORED:
		break;
	}
}

ActorBase* AttackObject::GetOwner(void) const
{
	if (!world_ || ownerID_ == INAVALID_ENTITY_ID) return nullptr;
	return world_->GetActor(ownerID_);
}

void AttackObject::UpdatePosition(void)
{
	if (param_.folowrOwner)
	{
		ActorBase* owner = GetOwner();
		if (!owner) {
			isDead_ = true; return;
		}
		const Transform& t = owner->GetTransform();
		transform_.pos = VAdd(t.pos, VAdd(VScale(t.GetForward(), param_.forwardOffset),
			VGet(0.0f, param_.height, 0.0f)));
	}
	else {
		transform_.pos = VAdd(transform_.pos, VScale(dir_, param_.speed));
	}
}

void AttackObject::UpdateLifeTime(void)
{
	if (param_.folowrOwner && param_.endRate >= 0.0f)
	{
		ActorBase* owner = GetOwner();
		AnimationController* anim = owner ? owner->GetAnimationController() : nullptr;
		if (!anim || anim->GetPlayType() != param_.animType || anim->GetProgressRate() >= param_.endRate)
		{
			isDead_ = true;
		}
		return;
	}
	timer_ += SceneManager::GetInstance().GetDeltaTime();
	if (timer_ >= param_.lifeTime)isDead_ = true;
}
