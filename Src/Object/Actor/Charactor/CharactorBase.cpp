#include "CharactorBase.h"
#include<algorithm>
#include"../../Common/AnimationController.h"

DamageResult CharactorBase::TakeDamage(const DamageInfo& info)
{
	hp_ = (std::max)(0, hp_ - info.damage);
	return DamageResult::HIT;
}

void CharactorBase::OnNotify(const AnimNotify& n)
{
	if (n.name == "Attack")
	{
		SpawnAttackFromNotify(n);
		return;
	}
	ActorBase::OnNotify(n);
}

void CharactorBase::RegisterAttack(const std::string& name, const AttackParam& param)
{
	attackTable_[name] = param;
}

void CharactorBase::SpawnAttackFromNotify(const AnimNotify& n)
{
	if (!animationController_)return;

	AttackParam p = GetAttackParam(n.arg);
	p.folowrOwner = true;
	p.endRate = n.endRate;
	p.animType = animationController_->GetPlayType();
	// この攻撃の組（OnAttackSpawned で出す飛ぶ斬撃も同じリストを使い、同じ相手には片方しか当たらない）
	p.sharedHitList = std::make_shared<std::vector<uint32_t>>();
	OnBeforeSpawnAttack(p, n);
	SpawnAttack(p, GetAttackLayer());
	OnAttackSpawned(p);
}

AttackParam CharactorBase::GetAttackParam(const std::string& name) const
{
	auto it = attackTable_.find(name);
	if (it == attackTable_.end())
	{
		printfDx("未登録の攻撃名:%s\n", name.c_str());
		return AttackParam{};
	}
	return it->second;
}
