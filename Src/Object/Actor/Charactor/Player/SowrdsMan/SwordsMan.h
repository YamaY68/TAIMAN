#pragma once
#include"../PlayerBase.h"
#include"../../../Collider/HitContext.h"
#include"../../../Camera/BreakAttackVirtualCamera.h"
#include"../../../../UI/ButtonPrompt.h"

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
    //3Dの描画（体と剣を分けて登録。剣は溜めで光る）
    void Draw3D(void)override;

    //ブレイク攻撃の演出カメラ（ステートから呼ぶ）
    void StartBreakCamera(void);                        //今のカメラの状態から始める
    void UpdateBreakCamera(const VECTOR& enemyPos);     //毎フレーム（Notify の Charge と Attack から進み具合を計算）
    void StopBreakCamera(void);                         //止めて、フォローカメラの向きを今の絵に合わせる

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

    //剣の光る強さ（今のアニメに Notify "Charge" がある時だけ。0～SWORD_GLOW_MAX）
    float GetSwordGlow(void)const;
    static constexpr const char* SWORD_FRAME_NAME = "Paladin_J_Nordstrom";	// 剣のメッシュ（名前が入れ替わっている）
    static constexpr float SWORD_GLOW_MAX = 3.0f;	// 溜め切った時の剣の光る強さ
    int swordFrame_ = -1;
    static constexpr const char* SWORD_JOINT_NAME = "mixamorig:Sword_joint";	// 剣の付け根の骨（点光源を置く）
    static constexpr float SWORD_LIGHT_INTENSITY = 20.0f;	// 溜め切った時の点光源の強さ
    static constexpr float SWORD_LIGHT_RANGE = 250.0f;		// 点光源の届く範囲
    int swordJointFrame_ = -1;

    //溜め（Charge）の間、剣に向かって集まる粒を出す
    void UpdateCharacter(void)override;
    //強攻撃の間は怯まない（ダメージは受ける）
    bool IsSuperArmor(void)const override;
    static constexpr float CHARGE_MOTE_PER_FRAME = 1.5f;	// 溜めの粒を 1フレームに出す数
    static constexpr float CHARGE_MOTE_DIST = 60.0f;		// 粒を出す、剣からの距離（＝速さ × 出ているフレーム）
    float chargeMoteTimer_ = 0.0f;

    //ブレイク攻撃が当たる瞬間の演出（揺れ・白い光・衝撃波）
    void PlayBreakImpact(const AttackParam& param);
    static constexpr float IMPACT_SHAKE_SEC = 0.35f;     // 揺れる秒数
    static constexpr float IMPACT_SHAKE_POWER = 6.0f;    // 揺れの強さ
    static constexpr float IMPACT_FLASH_FRAMES = 8.0f;   // 白い光が消えるまで（フレーム）

    std::unique_ptr<BreakAttackVirtualCamera> breakCamera_ = nullptr;

    // プレイヤーの横へ出すボタン（ラッシュの連打・ブレイク攻撃）
    ButtonPrompt rushPrompt_{ true, "連打!" };
    ButtonPrompt breakPrompt_{ false, "ブレイク!" };
};