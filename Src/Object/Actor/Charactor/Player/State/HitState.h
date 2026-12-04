#pragma once
#include "../../../Common/IState.h"

class ActorBase;

//被弾：怯み（無敵）。一定フレーム後に回避キャンセル可（ガードで受けた被弾は攻撃キャンセルも可）、終了で待機へ
class HitState : public IState<ActorBase>
{
public:
    //ガードで受けた被弾か（ChangeState前に設定）
    void SetGuardHit(bool flag) { isGuardHit_ = flag; }
    //進入
    void Enter(ActorBase* owner) override;
    //入力受付
    void HandleInput(ActorBase* owner) override;
    //更新
    void Update(ActorBase* owner) override;
    //離脱
    void Exit(ActorBase* owner) override;
private:
    static constexpr int   EVADE_CANCEL_FRAME = 20;     //回避キャンセル受付開始フレーム
    static constexpr float KNOCKBACK_SPEED = 8.0f;      //ノックバック初速
    static constexpr float KNOCKBACK_DECAY = 0.85f;     //ノックバック減衰率（毎フレーム）
    static constexpr int   GUARD_CANCEL_FRAME = 10;     //ガードで受けた被弾のキャンセル受付開始フレーム
    static constexpr float GUARD_KNOCKBACK_RATE = 0.5f; //ガードで受けた被弾のノックバック倍率
    float knockback_ = 0.0f;
    bool isGuardHit_ = false;
};
