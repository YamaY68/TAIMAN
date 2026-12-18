#include "CameraManager.h"
#include<cstdint>
#include<cmath>
CameraManager::CameraManager(void)
{
}

CameraManager::~CameraManager(void)
{
}

void CameraManager::ApplyDxLib(void)
{
    VECTOR finalPos = VAdd(currentState_.position, shakeOffset_);
    VECTOR finalTarget = VAdd(currentState_.target, shakeOffset_);

    SetCameraNearFar(currentState_.nearClip, currentState_.farClip);
    SetupCamera_Perspective(currentState_.fovRad);

    VECTOR upVector = currentState_.rotation.GetUp();

    SetCameraPositionAndTargetAndUpVec(
        finalPos,
        finalTarget,
        upVector
    );
    Effekseer_Sync3DSetting();
}

void CameraManager::AddCamera(VirtualCameraBase* cam)
{
    cameras_.push_back(cam);
}

void CameraManager::RemoveCamera(VirtualCameraBase* cam)
{
    std::erase(cameras_, cam);
    if (currentCamera_ == cam) currentCamera_ = nullptr;
    if (prevCamera_ == cam) prevCamera_ = nullptr;
}

// CameraManager.cpp

void CameraManager::Update(void)
{
    constexpr float DELTA_TIME = 1.0f / 60.0f;

    for (auto* cam : cameras_)
    {
        if (cam && cam->IsActive())
        {
            cam->Update();
        }
    }

    VirtualCameraBase* targetCam = FindHighestPriorityCamera();
    if (!targetCam) return;

    // CameraManager.cpp の Update() 内

    if (targetCam != currentCamera_)
    {
        if (currentCamera_ != nullptr && !cutNextSwitch_)
        {
            // 遷移前の状態として直前フレームの確定ステートを保持
            blendStartState_ = currentState_;
            isBlending_ = true;
            blendTime = 0.0f;
        }
        currentCamera_ = targetCam;
        cutNextSwitch_ = false;
    }

    if (isBlending_)
    {
        blendTime += DELTA_TIME;
        float t = blendTime / blendDuration_;

        if (t >= 1.0f)
        {
            currentState_ = currentCamera_->GetState();
            isBlending_ = false;
        }
        else
        {
            float smoothT = t * t * (3.0f - 2.0f * t);
            // blendStartState_ から currentCamera_ の現在状態へ補間
            currentState_ = CameraState::Lerp(blendStartState_, currentCamera_->GetState(), smoothT);
        }
    }
    else
    {
        currentState_ = currentCamera_->GetState();
    }

    // ステージの縁の遺跡に埋まらないように（シェイクはこの後に足す）
    KeepInsideStage(currentState_);

    // カメラシェイク処理
    shakeOffset_ = { 0.0f, 0.0f, 0.0f };
    if (shakeTime_ < shakeDuration_)
    {
        shakeTime_ += DELTA_TIME;
        float progress = 1.0f - (shakeTime_ / shakeDuration_);
        float currentMag = shakeMagnitude_ * progress;

        shakeOffset_.x = ((rand() % 200 - 100) / 100.0f) * currentMag;
        shakeOffset_.y = ((rand() % 200 - 100) / 100.0f) * currentMag;
        shakeOffset_.z = ((rand() % 200 - 100) / 100.0f) * currentMag;
    }
}

void CameraManager::Shake(float duration, float magnitude)
{
    // 今の揺れの残り（だんだん弱くなる分も含めて）より弱ければ上書きしない
    if (shakeTime_ < shakeDuration_)
    {
        const float remain = shakeMagnitude_ * (1.0f - shakeTime_ / shakeDuration_);
        if (magnitude < remain) return;
    }
    shakeDuration_ = duration;
    shakeTime_ = 0.0f;
    shakeMagnitude_ = magnitude;
}

VirtualCameraBase* CameraManager::FindCameraByKind(CAMERA_KIND kind)
{
    for (auto* cam : cameras_)
    {
        if (cam->GetState().kind_ == kind)
        {
            return cam;
        }
    }
    return nullptr;
}

VirtualCameraBase* CameraManager::FindHighestPriorityCamera(void)
{
    VirtualCameraBase* best = nullptr;
    int highestPriority = -99999;

    for (auto* cam : cameras_)
    {
        if (cam && cam->IsActive())
        {
            if (cam->GetPriority() > highestPriority)
            {
                highestPriority = cam->GetPriority();
                best = cam;
            }
        }
    }
    return best;
}

void CameraManager::KeepInsideStage(CameraState& state) const
{
    const VECTOR p = state.position;
    const float r2 = CAMERA_RADIUS * CAMERA_RADIUS;
    if (p.x * p.x + p.z * p.z <= r2) return;

    const VECTOR t = state.target;
    if (t.x * t.x + t.z * t.z < r2)
    {
        // 注視点に向かって前へずらし、円と交わる所に置く（|p + s(t - p)| = R を s で解く）
        const float dx = t.x - p.x;
        const float dz = t.z - p.z;
        const float a = dx * dx + dz * dz;
        const float b = 2.0f * (p.x * dx + p.z * dz);
        const float c = p.x * p.x + p.z * p.z - r2;
        const float d = b * b - 4.0f * a * c;
        if (a > 0.0001f && d >= 0.0f)
        {
            const float s = (-b - std::sqrt(d)) / (2.0f * a);
            if (s >= 0.0f && s <= 1.0f)
            {
                state.position = VAdd(p, VScale(VSub(t, p), s));
                return;
            }
        }
    }

    // 注視点も外にあるとき：円の上に戻す（高さはそのまま）
    const float k = CAMERA_RADIUS / std::sqrt(p.x * p.x + p.z * p.z);
    state.position.x = p.x * k;
    state.position.z = p.z * k;
}
