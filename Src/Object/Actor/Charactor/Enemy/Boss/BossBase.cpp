#include "BossBase.h"
#include<DxLib.h>
#include"State/BossIdleState.h"
#include"State/BossGuardState.h"
#include"../../../../../Application.h"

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

bool BossBase::SelectNextAttack(void)
{
	if (!CanAttack()) return false;

	// クールダウンのみで候補を絞る（距離は見ない：選んだ技の射程へ移動する）
	std::vector<int> candidates;
	int totalWeight = 0;
	for (int i = 0; i < (int)attacks_.size(); ++i)
	{
		if (cooldownTimers_[i] > 0 || attacks_[i].weight <= 0) continue;
		candidates.push_back(i);
		totalWeight += attacks_[i].weight;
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

bool BossBase::IsInAttackRange(float distance) const
{
	const BossAttack* a = GetCurrentAttack();
	return a && distance >= a->minRange && distance <= a->maxRange;
}

bool BossBase::IsGuarding(void) const
{
	return GetCurrentState() != nullptr && GetCurrentState() == GetState<BossGuardState>();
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
	isAttackCommitted_ = false;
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
	// 被弾等で中断：射程の確認からやり直す（予約は残す）
	isAttackCommitted_ = false;
	ChangeState<BossIdleState>();
}

void BossBase::SubDraw(void)
{
	DrawBossHud();
}

void BossBase::DrawBossHud(void)
{
	// ===== レイアウト（調整用） =====
	constexpr int BAR_W = 600;
	constexpr int HP_H = 14;
	constexpr int POSTURE_H = 8;
	constexpr int MARGIN_TOP = 30;
	constexpr int GAP = 6;

	const int x = (Application::SCREEN_WIDTH - BAR_W) / 2;
	const int hpY = MARGIN_TOP;	// 画面上部

	// HP
	const float hpRate = GetMaxHp() > 0 ? (float)GetHp() / GetMaxHp() : 0.0f;
	DrawBox(x - 2, hpY - 2, x + BAR_W + 2, hpY + HP_H + 2, GetColor(20, 20, 20), true);
	DrawBox(x, hpY, x + (int)(BAR_W * hpRate), hpY + HP_H, GetColor(200, 40, 40), true);

	// 体幹（窓が開いている間とブレイク中のみ表示）。満タンから減っていく表示（仮UI）
	if (!IsPostureVisible() || GetMaxPosture() <= 0.0f) return;

	const float postureRate = GetPosture() / GetMaxPosture();
	const int postureY = hpY + HP_H + GAP;	// HPの下

	unsigned int color = GetColor(230, 170, 40);			// 窓が開いている
	if (IsBreaking()) color = GetColor(255, 60, 30);		// ブレイク中
	DrawBox(x - 2, postureY - 2, x + BAR_W + 2, postureY + POSTURE_H + 2, GetColor(20, 20, 20), true);
	DrawBox(x, postureY, x + (int)(BAR_W * postureRate), postureY + POSTURE_H, color, true);
}
