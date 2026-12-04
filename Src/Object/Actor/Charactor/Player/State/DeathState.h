#pragma once
#include "../../../Common/IState.h"

class ActorBase;

//死亡：操作不可。死亡アニメ終了でActorDeathEndEventを通知
class DeathState : public IState<ActorBase>
{
public:
    //進入
    void Enter(ActorBase* owner) override;
    //入力受付（操作不可）
    void HandleInput(ActorBase* owner) override {}
    //更新
    void Update(ActorBase* owner) override;
    //離脱
    void Exit(ActorBase* owner) override;
private:
    bool notified_ = false;
};
