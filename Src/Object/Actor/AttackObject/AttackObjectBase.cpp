#include "AttackObjectBase.h"
#include"../../Manager/ActorManager/ActorManager.h"

AttackObjectBase::AttackObjectBase(EntityID ownerID, ActorManager* actorMng, const AttackParam& param, ColliderLayer layer)
{
}

void AttackObjectBase::SubInit(void)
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

void AttackObjectBase::SubUpdate(void)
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

void AttackObjectBase::InitCollider(void)
{
}

void AttackObjectBase::OnHit(const HitContext& context)
{
}

ActorBase* AttackObjectBase::GetOwner(void) const
{
	if (!actorManager_ || ownerID_ == 0xffffffff)return nullptr;
	return actorManager_->GetActor(ownerID_);
}
