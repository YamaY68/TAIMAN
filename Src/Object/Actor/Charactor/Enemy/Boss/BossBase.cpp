#include "BossBase.h"
#include<DxLib.h>
#include"State/BossIdleState.h"

BossBase::BossBase(void)
{
}

BossBase::~BossBase(void)
{
}

void BossBase::AddAttack(const BossAttack& attack)
{
	if (attack.combo.empty()) return;
	attacks_.push_back(attack);
	cooldownTimers_.push_back(0);
}

bool BossBase::SelectAttack(float distance)
{
	if (distance < 0.0f || !CanAttack()) return false;

	// 距離とクールダウンで候補を絞る
	std::vector<int> candidates;
	int totalWeight = 0;
	for (int i = 0; i < (int)attacks_.size(); ++i)
	{
		const BossAttack& a = attacks_[i];
		if (cooldownTimers_[i] > 0) continue;
		if (distance < a.minRange || a.maxRange < distance) continue;
		if (a.weight <= 0) continue;
		candidates.push_back(i);
		totalWeight += a.weight;
	}
	if (candidates.empty()) return false;

	// 重み付きランダム
	int r = GetRand(totalWeight - 1);
	for (int i : candidates)
	{
		r -= attacks_[i].weight;
		if (r < 0)
		{
			currentAttack_ = i;
			return true;
		}
	}
	currentAttack_ = candidates.back();
	return true;
}

const BossAttack* BossBase::GetCurrentAttack(void) const
{
	if (currentAttack_ < 0 || currentAttack_ >= (int)attacks_.size()) return nullptr;
	return &attacks_[currentAttack_];
}

void BossBase::FinishCurrentAttack(void)
{
	if (const BossAttack* a = GetCurrentAttack())
	{
		cooldownTimers_[currentAttack_] = a->cooldown;
	}
	currentAttack_ = -1;
	StartAttackCooldown();
}

void BossBase::EnemyUpdate(void)
{
	for (int& t : cooldownTimers_)
	{
		if (t > 0) t--;
	}
}

void BossBase::ReturnToIdle(void)
{
	ChangeState<BossIdleState>();
}
