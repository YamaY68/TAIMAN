#pragma once
#include<cstdint>
#include "../../../../Common/IState.h"
class ActorBase;

//ブレイク攻撃：ブレイク中の敵へ高速移動してから攻撃（専用アニメができるまではFINISHを流用）
class SwordsMan_BreakAttack :
    public IState<ActorBase>
{
public:
    //進入
    void Enter(ActorBase* owner) override;
    //入力受付
    void HandleInput(ActorBase* owner) override;
    //更新
    void Update(ActorBase* owner) override;
    //離脱
    void Exit(ActorBase* owner) override;
private:
    // ===== 調整用 =====
    static constexpr float DASH_SPEED = 40.0f;      // 高速移動（1フレームの移動量）
    static constexpr int   DASH_MAX_FRAMES = 20;    // 届かなくてもこのフレームで攻撃開始
    static constexpr float APPROACH_DIST = 30.0f;   // 敵の体からどれだけ離れて止まるか
    static constexpr float SEARCH_RANGE = 300.0f;   // 対象を探す距離

    uint32_t targetId_ = 0xffffffff;
    bool isAttacking_ = false;
};
