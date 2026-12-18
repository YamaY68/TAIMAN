#pragma once
#include<cstdint>
#include<DxLib.h>
#include "../../../../Common/IState.h"
class ActorBase;

//ブレイク攻撃：ブレイク中の敵へ高速移動してから攻撃（専用アニメ BreakAttack）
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
    static constexpr float DASH_SPEED = 40.0f;      // 高速移動の最低速度（1フレームの移動量）
    static constexpr int   DASH_ARRIVE_FRAMES = 15; // 遠くてもこのフレーム数で着くように速度を上げる
    static constexpr int   DASH_MAX_FRAMES = 20;    // 届かなくてもこのフレームで攻撃開始
    static constexpr float APPROACH_DIST = 30.0f;   // 敵の体からどれだけ離れて止まるか
    static constexpr float SEARCH_RANGE = 5000.0f;  // 対象を探す距離（実質無制限）
    static constexpr float BULLET_SCALE = 0.1f;         // 演出中の周りの速さ
    static constexpr float BULLET_MAX_FRAMES = 600.0f;  // 保険の上限（通常は Exit で解除）

    uint32_t targetId_ = 0xffffffff;
    float dashSpeed_ = DASH_SPEED;  // Enter で距離から決める突進速度
    bool isAttacking_ = false;
    bool isDirecting_ = false;  // バレットタイム・無敵・演出カメラを掛けたか
    VECTOR lastEnemyPos_ = { 0.0f, 0.0f, 0.0f };  // 敵が見つからないフレームはこの位置でカメラを動かす
};
