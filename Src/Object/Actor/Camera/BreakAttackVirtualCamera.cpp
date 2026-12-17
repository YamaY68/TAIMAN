#include "BreakAttackVirtualCamera.h"
#include<cmath>

namespace
{
	constexpr float PI = 3.14159265f;
	constexpr float DEG = PI / 180.0f;

	// -π～π に収める
	float WrapAngle(float a)
	{
		while (a > PI) a -= PI * 2.0f;
		while (a < -PI) a += PI * 2.0f;
		return a;
	}
	// なめらかに 0～1
	float Smooth(float t)
	{
		t = (t < 0.0f) ? 0.0f : (t > 1.0f ? 1.0f : t);
		return t * t * (3.0f - 2.0f * t);
	}
	float Lerp(float a, float b, float t) { return a + (b - a) * t; }
	VECTOR LerpV(const VECTOR& a, const VECTOR& b, float t) { return VAdd(a, VScale(VSub(b, a), t)); }

	// 中心（プレイヤーと敵の真ん中の上）
	VECTOR Pivot(const VECTOR& p, const VECTOR& e, float height)
	{
		VECTOR pivot = VScale(VAdd(p, e), 0.5f);
		pivot.y += height;
		return pivot;
	}
	// プレイヤーの後ろ（0°）の向き：敵→プレイヤー
	float PlayerSideYaw(const VECTOR& p, const VECTOR& e)
	{
		VECTOR toPlayer = VSub(p, e);
		return atan2f(toPlayer.x, toPlayer.z);
	}
}

void BreakAttackVirtualCamera::Start(const CameraState& from)
{
	from_ = from;
	state_ = from;
	state_.kind_ = CAMERA_KIND::EVENT;
	hasFocus_ = false;
	stage1_ = 0.0f;
	stage2_ = 0.0f;
	stage3_ = 0.0f;
	SetActive(true);
}

void BreakAttackVirtualCamera::SetFocus(const VECTOR& playerPos, const VECTOR& enemyPos, float stage1, float stage2, float stage3)
{
	playerPos_ = playerPos;
	enemyPos_ = enemyPos;
	stage1_ = stage1;
	stage2_ = stage2;
	stage3_ = stage3;
	if (hasFocus_) return;

	// 最初の1回：今のカメラの位置を、中心から見た角度・距離・高さに直す
	hasFocus_ = true;
	const VECTOR pivot = Pivot(playerPos_, enemyPos_, PIVOT_HEIGHT);
	const VECTOR off = VSub(from_.position, pivot);
	startDist_ = sqrtf(off.x * off.x + off.z * off.z);
	startHeight_ = off.y;

	// 回る向き：今いる側（0°から見て右か左か）。最後まで変えない
	const float rel = WrapAngle(atan2f(off.x, off.z) - PlayerSideYaw(playerPos_, enemyPos_));
	turnSign_ = (rel >= 0.0f) ? 1.0f : -1.0f;
	startAngle_ = fabsf(rel);
}

void BreakAttackVirtualCamera::Update(void)
{
	if (!hasFocus_)
	{
		state_ = from_;	// 位置をもらうまでは始まりのまま
		state_.kind_ = CAMERA_KIND::EVENT;
		return;
	}

	const VECTOR pivot = Pivot(playerPos_, enemyPos_, PIVOT_HEIGHT);
	const float a = Smooth(stage1_);
	const float b = Smooth(stage2_);
	const float c = Smooth(stage3_);

	// 角度：始まり → STAGE1 → STAGE2 → 360°
	const float angle = Lerp(Lerp(Lerp(startAngle_, STAGE1_DEG * DEG, a), STAGE2_DEG * DEG, b), PI * 2.0f, c);
	const float yaw = PlayerSideYaw(playerPos_, enemyPos_) + turnSign_ * angle;

	// 距離・高さ：溜めで寄せ、3段階目で始まりの値へ戻す
	const float dist = Lerp(Lerp(startDist_, DIST, a), startDist_, c);
	const float height = Lerp(Lerp(startHeight_, HEIGHT, a), startHeight_, c);
	state_.position = VAdd(pivot, VGet(sinf(yaw) * dist, height, cosf(yaw) * dist));

	// 見る所：中点 → プレイヤー → 敵
	const VECTOR mid = VAdd(pivot, VGet(0.0f, CHEST_HEIGHT - PIVOT_HEIGHT, 0.0f));
	const VECTOR playerChest = VAdd(playerPos_, VGet(0.0f, CHEST_HEIGHT, 0.0f));
	const VECTOR enemyChest = VAdd(enemyPos_, VGet(0.0f, CHEST_HEIGHT, 0.0f));
	state_.target = LerpV(LerpV(LerpV(from_.target, mid, a), playerChest, b), enemyChest, c);

	// 画角：溜めで寄せ、3段階目で始まりの値へ戻す
	state_.fovRad = Lerp(Lerp(from_.fovRad, FOV_CHARGE_DEG * DEG, a), from_.fovRad, c);
	state_.nearClip = from_.nearClip;
	state_.farClip = from_.farClip;
	state_.upVector = VGet(0.0f, 1.0f, 0.0f);
	state_.kind_ = CAMERA_KIND::EVENT;

	VECTOR dir = VSub(state_.target, state_.position);
	if (VSquareSize(dir) > 0.0001f) state_.rotation = Quaternion::LookRotation(dir);
}
