#pragma once
#include "../CharactorBase.h"
#include"../../../../Common/GameSettings.h"
#include"../../../../Manager/Sky/SkyType.h"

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
	// ・通常時は削れない。契機（パリィ成功・窓を開く攻撃のヒット）で一定時間「窓」が開き、その間は通常攻撃でも削れる
	// ・バレットタイム中（ラッシュ中）も窓が開いている扱い
	// ・自然回復はしない。ブレイク後に完全回復
	float maxPosture = 100.0f;			// 体幹の最大値
	float parryPostureDamage = 20.0f;	// パリィされたときの減少量（窓も開く）
	float windowHitPostureDamage = 10.0f;// 窓の間の被弾で削れる量（攻撃側のpostureDamageが0のとき）
	int postureWindowFrames = 180;		// 契機で開く窓の長さ
	int breakFrames = 300;				// ブレイク（スタン）の長さ。この間ブレイク攻撃を受け付ける
	float breakTimeoutRestoreRate = 1.0f;// ブレイク攻撃を受けずに時間切れしたときの回復率（1で完全回復）

	// 行動の間合い（ボス）
	int idleMinFrames = 20;				// Idleの待ち（最小）。攻撃前の溜めも兼ねる
	int idleMaxFrames = 40;				// Idleの待ち（最大）
	float strafeSpeed = 2.0f;			// 横移動の速さ
	float backSpeed = 2.0f;				// 後ろ移動の速さ
	int repositionMinFrames = 40;		// 位置取り（攻撃後など）の移動時間（最小）
	int repositionMaxFrames = 90;		// 位置取りの移動時間（最大）
	float backOffDistance = 120.0f;		// これより近いと位置取りで後ろに下がりやすい
	int approachTimeoutFrames = 180;	// 技の射程に入れないとき選び直すまでのフレーム
	int attackWindupFrames = 10;		// 射程に入ってから攻撃するまでの溜め（この後は射程外でも出す）
	int guardMinFrames = 60;			// ガードの継続（最小）
	int guardMaxFrames = 120;			// ガードの継続（最大）

	// ガード反撃（HPが減ったらガード中の被弾で回避→スロー→反撃技）
	float counterHpRate = 0.5f;			// HP割合がこれ未満でガード中の被弾を回避する
	int guardOnlyFrames = 20;			// ガード開始からこのフレームまでは防ぐだけ
	float counterBulletScale = 0.3f;	// 反撃スローの倍率
	int counterBulletMaxFrames = 300;	// 反撃スローの上限（通常はNotify "BulletTimeEnd" で解除）
	int counterFxFrames = 36;			// 回避の残像・画面の色を出すフレーム数（スローとは別）
	float jumpLandOffset = 30.0f;		// ジャンプの着地点（プレイヤーの手前：体の半径＋この値）
	// 地面への衝撃（Notify "Impact"。ジャンプ攻撃の着地など）
	float impactShakeSec = 0.2f;		// 揺れの長さ（秒）
	float impactShakePower = 5.0f;		// 揺れの強さ（0で揺らさない）
	float impactForward = 0.0f;			// 衝撃の中心（体の前へずらす距離）
	int impactDustCount = 12;			// 土ぼこりの数（輪に並べる）

	// 空（ボス）：戦闘開始で第1段階の空、HP割合が phase2HpRate 以下で第2段階の空に移る
	float phase2HpRate = 0.5f;			// 第2段階に入るHP割合
	float skyChangeSec = 4.0f;			// 第2段階の空に移るまでの秒数
	SKY_TYPE skyPhase[(int)DIFFICULTY::MAX][2] =	// 難易度ごとの空 {第1段階, 第2段階}
	{
		{ SKY_TYPE::DAY,  SKY_TYPE::DAY   },	// EASY：ずっと青空
		{ SKY_TYPE::DAY,  SKY_TYPE::DUSK  },	// NORMAL：HP半分で夕方
		{ SKY_TYPE::DUSK, SKY_TYPE::NIGHT },	// HARD：最初から夕方、HP半分で夜
	};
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
		BREAK,		// ブレイク（崩れる）
		BREAK_HIT,	// ブレイク攻撃を受けた
		STUN,		// ブレイク中のスタン（ループ）。未登録ならBREAKの最後で止まる
		PARRIED,	// パリィされたときのよろけ。未登録なら演出なし
		DEATH,		// 死亡。未登録なら即終了扱い
		GUARD,		// ガード（ループ）
		LEFT_WALK,	// 左横移動
		RIGHT_WALK,	// 右横移動
		BACK_WALK,	// 後ろ移動
		EVADE,		// 回避（ガード反撃）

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
	//Notify "Impact" で地面への衝撃を出す。それ以外は CharactorBase へ
	void OnNotify(const AnimNotify& n) override;
	//地面への衝撃（揺れ・衝撃波・土ぼこり）
	void PlayImpact(void);
	//死亡判定（死亡演出は未実装のため、HP0で即削除）
	//死亡アニメ終了で除去（HP0の時点ではまだ残る）
	bool IsDead(void)const override { return isDeathFinished_; }
	//ガード中か（ガード中の被弾は無効）
	virtual bool IsGuarding(void)const { return false; }
	//無敵か（回避中など）
	virtual bool IsInvincible(void)const { return false; }
	//ガード中に被弾したとき（ガード反撃など）
	virtual void OnGuardHit(const DamageInfo& info) {}
	//死亡アニメ終了（EnemyDeathStateから）
	void FinishDeath(void) { isDeathFinished_ = true; }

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

	//体幹
	float GetPosture(void)const { return posture_ < 0.0f ? param_.maxPosture : posture_; }
	float GetMaxPosture(void)const { return param_.maxPosture; }
	void RestorePosture(void);
	//最大値×rateまで回復
	void RestorePostureRate(float rate);
	//体幹が削れる窓が開いているか（契機の窓 or バレットタイム中）
	bool IsPostureWindowOpen(void)const;
	//ブレイク中か（体幹0～回復まで。プレイヤーはこれを見てブレイク攻撃を出す）
	bool IsBreaking(void)const;
	//ブレイクの残り（0～1。ブレイク中でなければ 0）
	float GetBreakRemainRate(void)const;
	//体幹ゲージを表示するか（窓が開いている間とブレイク中）
	bool IsPostureVisible(void)const;

	//体の半径（当たり判定の最初のカプセル/球）
	float GetBodyRadius(void)const;
	/// <summary>
	/// 近づく先の位置（ラッシュやブレイク攻撃の高速移動用）
	/// fromの方向に、体の半径＋distanceだけ離れた位置
	/// </summary>
	VECTOR GetApproachPoint(const VECTOR& from, float distance)const;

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
	//体幹の処理。ブレイク関連でステートが変わったらtrue
	bool ApplyPosture(const DamageInfo& info);
	//体幹を減らす。0になったらブレイクへ。ブレイクしたらtrue
	bool DamagePosture(float amount);
	//窓を開く（開いていれば時間をリセット）
	void OpenPostureWindow(void);
	//ブレイク～ブレイク攻撃のリアクション中か（この間は怯み割り込みなし）
	bool IsInBreakSequence(void)const;

	static constexpr EntityID NO_TARGET = 0xffffffff;
	EntityID targetId_ = NO_TARGET;
	int attackCooldownTimer_ = 0;
	int flinchGuardTimer_ = 0;
	bool isDeathFinished_ = false;	//死亡アニメ終了済み
	float posture_ = -1.0f;	// 負なら未初期化（最初の更新で最大値にする）
	int postureWindowTimer_ = 0;
};
