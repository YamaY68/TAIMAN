#pragma once
#include<vector>
#include<memory>
#include<EffekseerForDXLib.h>
#include"VirtualCameraBase.h"


class CameraManager
{
public:
	CameraManager(void);
	~CameraManager(void);

	void Update(void);
	void ApplyDxLib(void);

	void AddCamera(VirtualCameraBase* cam);
	void RemoveCamera(VirtualCameraBase* cam);

	void Shake(float duration, float magnitude);

	const CameraState& GetCurrentState(void) const { return currentState_; }
	const CameraState& GetState(void) const { return currentState_; }
	float GetCameraYaw(void) const
	{
		VECTOR forward = VSub(currentState_.target, currentState_.position);
		return atan2f(forward.x, forward.z);
	}
	VECTOR GetCameraForwardXZ(void) const
	{
		VECTOR forward = VSub(currentState_.target, currentState_.position);
		forward.y = 0.0f;
		if (VSquareSize(forward) > 0.0001f)
		{
			return VNorm(forward);
		}
		return VGet(0.0f, 0.0f, 1.0f);
	}
	VirtualCameraBase* FindCameraByKind(CAMERA_KIND kind);
	//前のカメラから補間して戻している最中か
	bool IsBlending(void)const { return isBlending_; }
	//次にカメラが切り替わる時は補間せずにすぐ切り替える（登場演出の始まりなど）
	void CutNextSwitch(void) { cutNextSwitch_ = true; }
private:
	// カメラを円の内側に留める（ステージの縁の遺跡に埋まらないように。中心 (0,0)、xz だけ見る）
	static constexpr float CAMERA_RADIUS = 1340.0f;
	void KeepInsideStage(CameraState& state) const;

	VirtualCameraBase* FindHighestPriorityCamera(void);

	std::vector<VirtualCameraBase*>cameras_;
	VirtualCameraBase* currentCamera_ = nullptr;
	VirtualCameraBase* prevCamera_ = nullptr;

	CameraState currentState_;
	CameraState blendStartState_; 
	float blendTime = 0.0f;
	float blendDuration_ = 0.5f; // 必要に応じて遷移秒数を調整 (例: 0.5f)
	bool isBlending_ = false;
	bool cutNextSwitch_ = false;	// 次の切り替えは補間しない

	float shakeTime_ = 0.0f;
	float shakeDuration_ = 0.0f;
	float shakeMagnitude_ = 0.0f;
	VECTOR shakeOffset_ = { 0.0f,0.0f,0.0f };

};

