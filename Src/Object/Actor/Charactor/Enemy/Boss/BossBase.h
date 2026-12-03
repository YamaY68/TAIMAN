#pragma once
#include<vector>
#include "../EnemyBase.h"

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
	void AddAttack(const BossAttack& attack);

	/// <summary>
	/// 距離から技を選んで「次に使う技」に設定する
	/// </summary>
	/// <returns>選べたらtrue（全体クールダウン中や候補なしはfalse）</returns>
	bool SelectAttack(float distance);

	//次に使う（使用中の）技。なければnullptr
	const BossAttack* GetCurrentAttack(void)const;

	//使用中の技を使い終えた（個別・全体クールダウンを開始）
	void FinishCurrentAttack(void);

	//被弾・ブレイク後はボスの待機へ
	void ReturnToIdle(void) override;

	//描画（ボスのHP・体幹ゲージ）。派生でオーバーライドする場合はBossBase::SubDrawを呼ぶ
	void SubDraw(void) override;

protected:
	void EnemyUpdate(void) override;
	//ボスのHUD（画面下部のHPバーと体幹ゲージ）
	void DrawBossHud(void);

private:
	std::vector<BossAttack> attacks_;
	std::vector<int> cooldownTimers_;	// 技ごとのクールダウン
	int currentAttack_ = -1;
};
