#pragma once
#include<vector>
#include "../EnemyBase.h"
#include"../../../../UI/HpBar.h"

/// <summary>
/// ボスの技1つ分の設定
/// </summary>
struct BossAttack
{
	std::vector<int> combo;		// 再生するアニメの順番（1つなら単発）
	float minRange = 0.0f;		// この距離以上で候補になる
	float maxRange = 100.0f;	// この距離以下で候補になる
	int weight = 1;				// 候補が複数あるときの選ばれやすさ
	int cooldown = 0;			// この技を使った後、再使用できるまでのフレーム

	enum class TYPE { ATTACK, GUARD };
	TYPE type = TYPE::ATTACK;	// 攻撃かガードか（ガードはcomboにループアニメ1つ）
};

/// <summary>
/// ボスの基底
/// ・技の表を持ち、距離で候補を絞って重み付きランダムで選ぶ
/// ・連続技はBossAttackStateが順番に再生する
/// </summary>
class BossBase :
	public EnemyBase
{
public:
	BossBase(void);
	virtual ~BossBase(void) override;

	//技の登録
	//技の登録。登録番号を返す（失敗は-1）
	int AddAttack(const BossAttack& attack);

	/// <summary>
	/// 距離から技を選んで「次に使う技」に設定する
	/// </summary>
	/// <returns>選べたらtrue（全体クールダウン中や候補なしはfalse）</returns>
	bool SelectAttack(float distance);

	//次に使う（使用中の）技。なければnullptr
	const BossAttack* GetCurrentAttack(void)const;

	//次の技を予約（距離は見ない。全体・個別クールダウンのみ）。選べたらtrue
	bool SelectNextAttack(void);
	//予約中の技の射程内か
	bool IsInAttackRange(float distance)const;
	//予約を取り消す（クールダウンなし。射程に入れなかったときなど）
	void CancelCurrentAttack(void) { currentAttack_ = -1; isAttackCommitted_ = false; }
	//射程に入って技を確定したか（確定後は射程外に出ても出す）
	void SetAttackCommitted(bool flag) { isAttackCommitted_ = flag; }
	bool IsAttackCommitted(void)const { return isAttackCommitted_; }
	//ガード中か
	bool IsGuarding(void)const override;

	// ===== ガード反撃 =====
	//反撃に使う技（回避後に強制で出す。AddAttackの戻り値）
	void SetCounterAttack(int index) { counterAttack_ = index; }
	//回避中は無敵
	bool IsInvincible(void)const override;
	//ガード中の被弾：HPが減っていて構えてから一定時間経っていれば回避
	void OnGuardHit(const DamageInfo& info)override;
	//反撃技を強制で予約・確定（回避後）
	void ForceCounterAttack(void);
	//反撃スロー（通常のバレットタイム。自分は等速）の開始・終了
	void StartCounterBulletTime(void);
	void EndCounterBulletTime(void);
	//ジャンプ移動：Notify "JumpMove" の区間はXZを補間でプレイヤーの手前へ（BossAttackStateから毎フレーム）
	void UpdateJumpMove(void);
	//ジャンプ移動の後始末（攻撃の終了・中断時）
	void ResetJumpMove(void);

	//使用中の技を使い終えた（個別・全体クールダウンを開始）
	void FinishCurrentAttack(void);

	//被弾・ブレイク後はボスの待機へ
	void ReturnToIdle(void) override;

	// ===== 登場演出 =====
	//登場で1回流すアニメ（-1：無し。待機のまま）
	virtual int GetIntroAnim(void)const { return -1; }
	//戦闘開始（登場カメラが戻り切ったら GameModeBoss が呼ぶ）
	void StartBattle(void) { isBattleStarted_ = true; }
	bool IsBattleStarted(void)const { return isBattleStarted_; }

	//描画（ボスのHP・体幹ゲージ）。派生でオーバーライドする場合はBossBase::SubDrawを呼ぶ
	void SubDraw(void) override;

protected:
	void EnemyUpdate(void) override;
	//Notify "BulletTimeEnd" で反撃スロー解除。それ以外はCharactorBaseへ
	void OnNotify(const AnimNotify& n) override;
	//ボスのHUD（画面下部のHPバーと体幹ゲージ）
	void DrawBossHud(void);

	// 空の段階（最初の更新で第1段階、HPが減ったら第2段階）
	void UpdateSkyPhase(void);

	// 第2段階（HP割合が phase2HpRate 以下）に入っているか
	bool IsPhase2(void)const { return skyPhase_ == 2; }
	// 第2段階に入った瞬間に1回呼ばれる（派生で演出などを足す）
	virtual void OnPhase2(void) {}

private:
	std::vector<BossAttack> attacks_;
	std::vector<int> cooldownTimers_;	// 技ごとのクールダウン
	int currentAttack_ = -1;
	bool isAttackCommitted_ = false;	// 射程に入って技を確定したか

	int counterAttack_ = -1;		// 反撃技（-1でガード反撃なし）
	bool isCounterBullet_ = false;	// 反撃スロー中
	bool isJumping_ = false;		// JumpMove区間中
	bool isBattleStarted_ = false;	// 登場演出が終わって戦闘が始まったか
	int skyPhase_ = 0;				// 空の段階（0：まだ 1：第1段階 2：第2段階）
	HpBar hpBar_{ GetColorF(0.8f, 0.16f, 0.16f, 1.0f) };	// HPバー（HpBarPS）
	VECTOR jumpStartPos_ = { 0.0f, 0.0f, 0.0f };
	VECTOR jumpLandPos_ = { 0.0f, 0.0f, 0.0f };
};
