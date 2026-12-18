#include "BossBase.h"
#include<DxLib.h>
#include<cstring>
#include"State/BossIdleState.h"
#include"State/BossGuardState.h"
#include"State/BossEvadeState.h"
#include"State/BossAttackState.h"
#include"../../../../Common/AnimationController.h"
#include"../../../../../Manager/Event/EventManager.h"
#include"../../../../../Manager/Event/Events.h"
#include"../../../../../Application.h"
#include"../../../../../Manager/Effect/EffectManager.h"

BossBase::BossBase(void)
{
}

BossBase::~BossBase(void)
{
}

int BossBase::AddAttack(const BossAttack& attack)
{
	if (attack.combo.empty()) return -1;
	attacks_.push_back(attack);
	cooldownTimers_.push_back(0);
	return (int)attacks_.size() - 1;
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

	UpdateSkyPhase();

	// 保険：回避・攻撃以外に移ったら反撃スローを解除（被弾・死亡などで中断）
	auto* s = GetCurrentState();
	if (isCounterBullet_ && s != GetState<BossEvadeState>() && s != GetState<BossAttackState>())
	{
		EndCounterBulletTime();
	}
}

void BossBase::UpdateSkyPhase(void)
{
	const int diff = (int)GameSettings::GetDifficulty();
	EventManager& ev = EventManager::GetInstance();

	// 第1段階：戦闘開始（最初の更新）ですぐ切り替える
	if (skyPhase_ == 0)
	{
		ev.Publish(SkyChangeEvent{ param_.skyPhase[diff][0], 0.0f });
		skyPhase_ = 1;
	}

	// 第2段階：HP割合が phase2HpRate 以下になったら、時間をかけて移る（1回だけ）
	if (skyPhase_ == 1 && GetMaxHp() > 0 && (float)GetHp() / (float)GetMaxHp() <= param_.phase2HpRate)
	{
		ev.Publish(SkyChangeEvent{ param_.skyPhase[diff][1], param_.skyChangeSec });
		skyPhase_ = 2;
	}
}

void BossBase::OnNotify(const AnimNotify& n)
{
	// 反撃スローの解除（ジャンプの頂点など）。"BulletTimeEnd" が無くても攻撃判定の開始で解除
	if (n.name == "BulletTimeEnd" || n.name == "Attack")
	{
		EndCounterBulletTime();
	}
	if (n.name == "BulletTimeEnd") return;
	EnemyBase::OnNotify(n);
}

bool BossBase::IsInvincible(void) const
{
	return GetCurrentState() != nullptr && GetCurrentState() == GetState<BossEvadeState>();
}

void BossBase::OnGuardHit(const DamageInfo& info)
{
	auto* s = GetCurrentState();
	if (!s || counterAttack_ < 0 || GetMaxHp() <= 0 || !GetState<BossEvadeState>()) return;
	// HPが半分以上はガードのみ
	if ((float)GetHp() / (float)GetMaxHp() >= param_.counterHpRate) return;
	// 構えた直後はガードのみ（理不尽にならないように）
	if (s->GetStateFrame() < param_.guardOnlyFrames) return;
	ChangeState<BossEvadeState>();
}

void BossBase::ForceCounterAttack(void)
{
	if (counterAttack_ < 0 || counterAttack_ >= (int)attacks_.size()) return;
	currentAttack_ = counterAttack_;
	isAttackCommitted_ = true;
}

void BossBase::StartCounterBulletTime(void)
{
	SetIgnoreTimeScale(true);	// 自分は等速
	isCounterBullet_ = true;
	BulletTimeEvent ev;
	ev.timeScale_ = param_.counterBulletScale;
	ev.duration_ = (float)param_.counterBulletMaxFrames;	// 保険の上限。通常はNotifyで解除
	EventManager::GetInstance().Publish(ev);
	// 残像と画面の色（回避の間だけ。スローとは別に counterFxFrames で終わる）
	EffectManager::GetInstance().StartAfterImage(GetEntityID(), (float)param_.counterFxFrames);
	EffectManager::GetInstance().StartScreenGrade((float)param_.counterFxFrames);
}

void BossBase::EndCounterBulletTime(void)
{
	if (!isCounterBullet_) return;
	isCounterBullet_ = false;
	SetIgnoreTimeScale(false);
	EventManager::GetInstance().Publish(BulletTimeEndEvent{});
}

void BossBase::UpdateJumpMove(void)
{
	if (!animationController_) return;

	// JumpMove：rangeならその区間。instant（一点）なら踏み切りとみなし、着地は攻撃判定（Attack）の開始
	float ms = 0.0f, me = 0.0f;
	const bool hasMove = GetNotifyRange("JumpMove", ms, me);
	if (hasMove && me <= ms)
	{
		float as = 0.0f, ae = 0.0f;
		if (GetNotifyRange("Attack", as, ae)) me = as;
	}
	if (!hasMove || me <= ms)
	{
		ResetJumpMove();	// JumpMoveが無いアニメはルートモーションのみ
		return;
	}

	const float rate = animationController_->GetProgressRate();
	if (rate < ms || rate >= me)
	{
		// 区間外はルートモーションで移動
		isJumping_ = false;
		ignoreRootMotionXZ_ = false;
		return;
	}
	if (!isJumping_)
	{
		// 踏み切り：区間中のXZは補間（上下はアニメのまま）
		isJumping_ = true;
		ignoreRootMotionXZ_ = true;
		jumpStartPos_ = transform_.pos;
		jumpLandPos_ = transform_.pos;
	}

	// BulletTimeEnd（頂点）までプレイヤーを追尾して着地点を更新（無ければ着地まで追尾）
	float bs = 0.0f, be = 0.0f;
	const bool locked = GetNotifyRange("BulletTimeEnd", bs, be) && rate >= bs;
	if (!locked)
	{
		if (ActorBase* t = GetTarget())
		{
			const VECTOR tp = t->GetTransform().pos;
			VECTOR back = VSub(jumpStartPos_, tp);
			back.y = 0.0f;
			back = (VSquareSize(back) > 0.0001f) ? VNorm(back) : VScale(transform_.GetForward(), -1.0f);
			jumpLandPos_ = VAdd(tp, VScale(back, GetBodyRadius() + param_.jumpLandOffset));
		}
	}

	// 水平位置を補間（差分を移動量として渡すので押し戻しは通常通り）
	const float k = (rate - ms) / (me - ms);
	const VECTOR goal = VAdd(jumpStartPos_, VScale(VSub(jumpLandPos_, jumpStartPos_), k));
	const VECTOR d = VSub(goal, transform_.pos);
	movement_.AddFrameMovePow(VGet(d.x, 0.0f, d.z));
}

void BossBase::ResetJumpMove(void)
{
	isJumping_ = false;
	ignoreRootMotionXZ_ = false;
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

	// ブレイク中は画面中央上部に表示（仮UI）
	if (IsBreaking())
	{
		const char* text = "BREAK!!";
		constexpr double SCALE = 2.0;
		constexpr int TEXT_Y = 80;
		const int w = (int)(GetDrawStringWidth(text, (int)strlen(text)) * SCALE);
		const int tx = (Application::SCREEN_WIDTH - w) / 2;
		// 縁取り（黒を周囲にずらして描く）
		for (int dx = -2; dx <= 2; dx += 2)
		{
			for (int dy = -2; dy <= 2; dy += 2)
			{
				if (dx == 0 && dy == 0) continue;
				DrawExtendString(tx + dx, TEXT_Y + dy, SCALE, SCALE, text, GetColor(0, 0, 0));
			}
		}
		DrawExtendString(tx, TEXT_Y, SCALE, SCALE, text, GetColor(255, 80, 30));
	}

	// 体幹（窓が開いている間とブレイク中のみ表示）。満タンから減っていく表示（仮UI）
	if (!IsPostureVisible() || GetMaxPosture() <= 0.0f) return;

	const float postureRate = GetPosture() / GetMaxPosture();
	const int postureY = hpY + HP_H + GAP;	// HPの下

	unsigned int color = GetColor(230, 170, 40);			// 窓が開いている
	if (IsBreaking()) color = GetColor(255, 60, 30);		// ブレイク中
	DrawBox(x - 2, postureY - 2, x + BAR_W + 2, postureY + POSTURE_H + 2, GetColor(20, 20, 20), true);
	DrawBox(x, postureY, x + (int)(BAR_W * postureRate), postureY + POSTURE_H, color, true);
}
