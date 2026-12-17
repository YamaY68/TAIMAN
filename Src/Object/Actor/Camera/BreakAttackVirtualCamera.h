#pragma once
#include "VirtualCameraBase.h"

// ブレイク攻撃の演出カメラ
// ・今のカメラから始めて、プレイヤーと敵の真ん中を中心に「敵側からプレイヤーを見る」位置へ回り込む（turnIn）
// ・そこから同じ向きにもう半回転して「プレイヤーの後ろから敵を見る」位置へ（halfTurn）
// ・自分では何も探さない。位置と進み具合は毎フレーム SetFocus でもらう
class BreakAttackVirtualCamera :
    public VirtualCameraBase
{
public:
    BreakAttackVirtualCamera(int priority = 50) :VirtualCameraBase(priority) { SetActive(false); }

    // 今のカメラの状態から始める
    void Start(const CameraState& from);
    // 毎フレーム：プレイヤー・敵の位置と進み具合（turnIn：敵側へ回り込む、halfTurn：もう半回転。どちらも 0～1）
    void SetFocus(const VECTOR& playerPos, const VECTOR& enemyPos, float turnIn, float halfTurn);
    // 止める（CameraManager が元のカメラへ補間して戻す）
    void Stop(void) { SetActive(false); }

    void Update(void)override;

private:
    // ===== 調整用 =====
    static constexpr float PIVOT_HEIGHT = 60.0f;    // 回る中心の高さ（プレイヤーと敵の真ん中から）
    static constexpr float CHEST_HEIGHT = 50.0f;    // 見る所の高さ（足元から）
    static constexpr float DIST = 220.0f;           // 回り込んだ後の中心からの距離
    static constexpr float HEIGHT = 40.0f;          // 回り込んだ後の高さ（中心から。少し低め）
    static constexpr float SIDE_OFFSET_DEG = 25.0f; // 敵の真後ろからずらす角度（敵の体でプレイヤーが隠れないように）
    static constexpr float FOV_CHARGE_DEG = 45.0f;  // 溜めで寄る画角
    static constexpr float FOV_ATTACK_DEG = 55.0f;  // 半回転で戻す画角

    CameraState from_;
    VECTOR playerPos_ = { 0.0f, 0.0f, 0.0f };
    VECTOR enemyPos_ = { 0.0f, 0.0f, 0.0f };
    float turnIn_ = 0.0f;
    float halfTurn_ = 0.0f;
    bool hasFocus_ = false;
    float startYaw_ = 0.0f;     // 最初に位置をもらった時の、中心から見たカメラの向き
    float startDist_ = 0.0f;
    float startHeight_ = 0.0f;
    float turnSign_ = 1.0f;     // 回る向き（回り込みと半回転で同じ）
};
