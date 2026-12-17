#pragma once
#include "VirtualCameraBase.h"

// ブレイク攻撃の演出カメラ
// プレイヤーと敵の中点を中心に回る。角度は「プレイヤーの後ろ 0°、敵の後ろ 180°」
// ・1段階目（溜め）：始まりの角度 → STAGE1_DEG（真横より少し敵側）。中点を見る
// ・2段階目（振り下ろし）：→ STAGE2_DEG（敵の後ろを少し過ぎた所）。プレイヤーを見る
// ・3段階目（通常へ戻る）：→ 360°（プレイヤーの後ろ）。敵を見る。距離・高さ・画角は始まりの値へ
// ・自分では何も探さない。位置と進み具合は毎フレーム SetFocus でもらう
class BreakAttackVirtualCamera :
    public VirtualCameraBase
{
public:
    BreakAttackVirtualCamera(int priority = 50) :VirtualCameraBase(priority) { SetActive(false); }

    // 今のカメラの状態から始める
    void Start(const CameraState& from);
    // 毎フレーム：プレイヤー・敵の位置と、3段階の進み具合（どれも 0～1）
    void SetFocus(const VECTOR& playerPos, const VECTOR& enemyPos, float stage1, float stage2, float stage3);
    // 止める（CameraManager が元のカメラへ補間して戻す）
    void Stop(void) { SetActive(false); }

    void Update(void)override;

private:
    // ===== 調整用 =====
    static constexpr float PIVOT_HEIGHT = 60.0f;    // 回る中心の高さ（プレイヤーと敵の真ん中から）
    static constexpr float CHEST_HEIGHT = 50.0f;    // 見る所の高さ（足元から）
    static constexpr float DIST = 220.0f;           // 溜め～振り下ろしの、中心からの距離
    static constexpr float HEIGHT = 40.0f;          // 溜め～振り下ろしの高さ（中心から。少し低め）
    static constexpr float FOV_CHARGE_DEG = 45.0f;  // 溜めで寄る画角
    static constexpr float STAGE1_DEG = 100.0f;     // 溜めで回る角度（プレイヤーの後ろ 0°、敵の後ろ 180°）
    static constexpr float STAGE2_DEG = 200.0f;     // 振り下ろしで回る角度
    // 3段階目は 360°（プレイヤーの後ろへ戻る）

    CameraState from_;
    VECTOR playerPos_ = { 0.0f, 0.0f, 0.0f };
    VECTOR enemyPos_ = { 0.0f, 0.0f, 0.0f };
    float stage1_ = 0.0f;
    float stage2_ = 0.0f;
    float stage3_ = 0.0f;
    bool hasFocus_ = false;
    float startAngle_ = 0.0f;   // 始まりのカメラの角度（0～180°、turnSign_ の向きで測る）
    float startDist_ = 0.0f;
    float startHeight_ = 0.0f;
    float turnSign_ = 1.0f;     // 回る向き（今いる側。最後まで変えない）
};
