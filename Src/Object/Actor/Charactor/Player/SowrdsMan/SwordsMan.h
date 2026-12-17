#pragma once
#include"../PlayerBase.h"
#include"../../../Collider/HitContext.h"

class SwordsMan :
    public PlayerBase
{
public:
    //コンストラクタ
    SwordsMan(CameraManager*cameramanager);
    //デストラクタ
    ~SwordsMan(void)override;
    //読み込み
    void SubLoad(void)override;
    //初期化
    void SubInit(void)override;
    //描画
    void SubDraw(void)override;
    //解放
    void SubRelease(void)override;

    //ブレイク攻撃の固定ダメージ
    static constexpr int BREAK_ATTACK_DAMAGE = 50;
private:
    //Notifyから攻撃を生成する直前（ラッシュ・ブレイク攻撃でパラメータを上書き）
    void OnBeforeSpawnAttack(AttackParam& param, const AnimNotify& n) override;
    void OnAttackSpawned(const AttackParam& param) override;
    void InitCollider(void)override;
    void LoadAnimation(void)override;
    void InitAnimation(void)override;
    void CreateAttack(void)override;
    void RequestAttack(void)override;

};