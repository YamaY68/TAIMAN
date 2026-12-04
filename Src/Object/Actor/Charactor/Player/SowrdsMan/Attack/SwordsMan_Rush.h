#pragma once
#include<cstdint>
#include "../../../../Common/IState.h"
class ActorBase;

//ラッシュ：敵へ高速移動 → Light1～4 → Finish（合計5段）
//攻撃入力のたびに残り時間がリセット。入力をやめると時間切れでバレットタイム終了（Finishなし）
//ラッシュ中はプレイヤーだけ等速
class SwordsMan_Rush :
	public IState<ActorBase>
{
public:
	void Enter(ActorBase* owner) override;
	void HandleInput(ActorBase* owner) override;
	void Update(ActorBase* owner) override;
	void Exit(ActorBase* owner) override;
private:
	enum class PHASE { DASH, ATTACK, FINISH, END };
	void StartAttack(ActorBase* owner);
	void EndBulletTime(void);

	// ===== 調整用 =====
	static constexpr int   START_FRAMES = 60;		// 開始直後（高速移動中）の猶予
	static constexpr int   EXTEND_ON_INPUT = 45;	// 攻撃入力のたびにリセットされる残り時間
	static constexpr float DASH_SPEED = 40.0f;		// 高速移動（1フレームの移動量）
	static constexpr int   DASH_MAX_FRAMES = 20;	// 届かなくてもこのフレームで攻撃開始
	static constexpr float APPROACH_DIST = 30.0f;	// 敵の体からどれだけ離れて止まるか
	static constexpr float SEARCH_RANGE = 1500.0f;	// 対象を探す距離
	static constexpr float NEXT_INPUT_RATE = 0.5f;	// 次の段に繋げられる進行率

	PHASE phase_ = PHASE::DASH;
	uint32_t targetId_ = 0xffffffff;
	int remainFrames_ = 0;
	int attackCount_ = 0;
	bool attackRequested_ = false;
	bool isBulletTimeEnded_ = false;
};
