#pragma once
#include "../CharactorBase.h"

class EnemyBase :
    public CharactorBase
{
public:
    enum class ANIMAITON_TYPE
    {
        NONE=-1,
        IDLE,
        WALK,

    };

    EnemyBase(void);
    virtual ~EnemyBase(void);
    //
    void SubLoad(void)override;
    //初期化
    void SubInit(void)override;
    //更新
    void SubUpdate(void)final;
    //描画
    void SubDraw(void)override;
    //解放
    void SubRelease(void)override;

protected:
    virtual void InitState(void) {}
    //自分の攻撃のレイヤー
    ColliderLayer GetAttackLayer(void)const override { return ColliderLayer::ENEMY_ATTACK; }
};

