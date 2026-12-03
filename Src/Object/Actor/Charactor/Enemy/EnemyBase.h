#pragma once
#include "../CharactorBase.h"

/// <summary>
/// 敵の調整用パラメータ（微調整はここ）
/// </summary>
struct EnemyParam
{
	float searchRange = 1500.0f;	// 索敵距離（これより遠いと追わない）
	float attackRange = 80.0f;		// 攻撃を始める距離
	float moveSpeed = 2.0f;			// 追跡の移動速度
	float turnRate = 0.2f;			// 旋回の補間率（0～1、1で即座に向く）
	int attackCooldown = 60;		// 攻撃後、次の攻撃までの待機フレーム
	bool canFlinch = true;			// 被弾で硬直するか（false = スーパーアーマー）
	bool faceAttacker = true;		// 被弾時に攻撃者の方を向くか
	int flinchGuardFrames = 0;		// 怯んだ後、次に怯めるまでのフレーム（ハメ防止。0で毎回怯む）
	bool flinchInBulletTime = true;	// バレットタイム中の被弾は必ず怯むか（攻撃中でも割り込む）

	// 体幹（0になるとブレイク）。maxPosture <= 0 で体幹なし
	float maxPosture = 100.0f;			// 体幹の最大値
	float parryPostureDamage = 35.0f;	// パリィされたときの減少量
	float hitPostureDamage = 0.0f;		// 通常被弾での減少量
	float bulletHitPostureDamage = 0.0f;// バレットタイム中の被弾での追加減少量
	int postureRecoverDelay = 180;		// 最後に減ってから回復が始まるまでのフレーム
	float postureRecoverPerFrame = 10.0f / 60.0f;	// 1フレームの回復量
};

class EnemyBase :
	public CharactorBase
{
public:
	enum class ANIMATION_TYPE
	{
		NONE = -1,
		IDLE,
		WALK,
		HIT,
		ATTACK,
		BREAK,

		// ここから先は各敵が自由に使う（ボスの攻撃アニメなど）
		EX_START = 100,
	};

	EnemyBase(void);
	virtual ~EnemyBase(void);

	//読み込み
	void SubLoad(void)override;
	//初期化
	void SubInit(void)override;
	//更新
	void SubUpdate(void)final;
	//描画
	void SubDraw(void)override;
	//解放
	void SubRelease(void)override;

	//被弾
	DamageResult TakeDamage(const DamageInfo& info)override;
	//自分の攻撃がパリィされた
	void OnAttackParried(void)override;
	//死亡判定（死亡演出は未実装のため、HP0で即削除）
	bool IsDead(void)const override { return IsHpZero(); }

	//調整用パラメータ
	const EnemyParam& GetParam(void)const { return param_; }
	EnemyParam& GetParam(void) { return param_; }

	//追跡対象（プレイヤー）の取得。いなければnullptr
	ActorBase* GetTarget(void);
	//追跡対象への水平ベクトル（対象がいなければゼロ）
	VECTOR GetToTarget(void);
	//追跡対象までの水平距離（対象がいなければ負の値）
	float GetTargetDistance(void);
	//指定方向へ旋回（rateは補間率）
	void FaceTo(const VECTOR& dir, float rate);

	//攻撃可能か（クールダウン明け）
	bool CanAttack(void)const { return attackCooldownTimer_ <= 0; }
	//攻撃クールダウンの開始
	void StartAttackCooldown(void) { attackCooldownTimer_ = param_.attackCooldown; }

	//バレットタイム中か（時間倍率が1未満）
	bool IsBulletTime(void)const { return slowTime_ < 1.0f; }

	//体幹
	float GetPosture(void)const { return posture_; }
	void RestorePosture(void) { posture_ = param_.maxPosture; }

	//被弾・ブレイク後に戻る待機ステートへ遷移（ボスなどはオーバーライド）
	virtual void ReturnToIdle(void);

protected:
	virtual void InitState(void) {}
	//自分の攻撃のレイヤー
	ColliderLayer GetAttackLayer(void)const override { return ColliderLayer::ENEMY_ATTACK; }

	//派生クラス用の更新（SubUpdateはfinalのため）
	virtual void EnemyUpdate(void) {}

	EnemyParam param_;

private:
	//怯むかの判定と遷移
	void ApplyFlinch(void);
	//体幹を減らす。0になったらブレイクへ。ブレイクしたらtrue
	bool DamagePosture(float amount);
	//ブレイク中か
	bool IsBreaking(void)const;
	//体幹の自然回復
	void UpdatePosture(void);

	static constexpr EntityID NO_TARGET = 0xffffffff;
	EntityID targetId_ = NO_TARGET;
	int attackCooldownTimer_ = 0;
	int flinchGuardTimer_ = 0;
	float posture_ = -1.0f;	// 負なら未初期化（最初の更新で最大値にする）
	int postureRecoverTimer_ = 0;
};
