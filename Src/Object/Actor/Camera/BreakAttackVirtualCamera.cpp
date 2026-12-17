#include "BreakAttackVirtualCamera.h"
#include<cmath>

namespace
{
	constexpr float PI = 3.14159265f;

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
}

void BreakAttackVirtualCamera::Start(const CameraState& from)
{
	from_ = from;
	state_ = from;
	state_.kind_ = CAMERA_KIND::EVENT;
	hasFocus_ = false;
	turnIn_ = 0.0f;
	halfTurn_ = 0.0f;
	SetActive(true);
}

void BreakAttackVirtualCamera::SetFocus(const VECTOR& playerPos, const VECTOR& enemyPos, float turnIn, float halfTurn)
{
	playerPos_ = playerPos;
	enemyPos_ = enemyPos;
	turnIn_ = turnIn;
	halfTurn_ = halfTurn;
	if (hasFocus_) return;

	// 最初の1回：今のカメラの位置を、中心から見た向き・距離・高さに直す
	hasFocus_ = true;
	VECTOR pivot = VScale(VAdd(playerPos_, enemyPos_), 0.5f);
	pivot.y += PIVOT_HEIGHT;
	VECTOR off = VSub(from_.position, pivot);
	startYaw_ = atan2f(off.x, off.z);
	startDist_ = sqrtf(off.x * off.x + off.z * off.z);
	startHeight_ = off.y;

	// 回る向き：最初に敵側へ近い方で決め、最後まで変えない（真反対の時に毎フレーム向きが入れ替わらないように）
	VECTOR toEnemy = VSub(enemyPos_, playerPos_);
	const float yawEnemy = atan2f(toEnemy.x, toEnemy.z);
	turnSign_ = (WrapAngle(yawEnemy - startYaw_) >= 0.0f) ? 1.0f : -1.0f;
}

void BreakAttackVirtualCamera::Update(void)
{
	if (!hasFocus_)
	{
		state_ = from_;	// 位置をもらうまでは始まりのまま
		state_.kind_ = CAMERA_KIND::EVENT;
		return;
	}

	VECTOR pivot = VScale(VAdd(playerPos_, enemyPos_), 0.5f);
	pivot.y += PIVOT_HEIGHT;

	// 敵側（敵の後ろから少し横にずらした向き）
	VECTOR toEnemy = VSub(enemyPos_, playerPos_);
	const float yawEnemy = atan2f(toEnemy.x, toEnemy.z) + turnSign_ * SIDE_OFFSET_DEG * PI / 180.0f;

	const float a = Smooth(turnIn_);
	const float b = Smooth(halfTurn_);

	// 回り込みの角度は、決めた向きで測る（0～2π の間で turnSign_ の向き）
	float diff = WrapAngle(yawEnemy - startYaw_);
	if (diff * turnSign_ < 0.0f) diff += turnSign_ * PI * 2.0f;
	// 回り込み（diff）＋ 残り ＝ ちょうど1周。最後は始まりと同じ向きに戻る
	const float rest = turnSign_ * PI * 2.0f - diff;
	const float yaw = startYaw_ + diff * a + rest * b;

	// 距離・高さ・画角：回り込みで寄せ、2段目で始まりの値へ戻す
	const float dist = Lerp(Lerp(startDist_, DIST, a), startDist_, b);
	const float height = Lerp(Lerp(startHeight_, HEIGHT, a), startHeight_, b);

	state_.position = VAdd(pivot, VGet(sinf(yaw) * dist, height, cosf(yaw) * dist));

	const VECTOR playerChest = VAdd(playerPos_, VGet(0.0f, CHEST_HEIGHT, 0.0f));
	const VECTOR enemyChest = VAdd(enemyPos_, VGet(0.0f, CHEST_HEIGHT, 0.0f));
	state_.target = LerpV(LerpV(from_.target, playerChest, a), enemyChest, b);

	const float fovCharge = FOV_CHARGE_DEG * PI / 180.0f;
	state_.fovRad = Lerp(Lerp(from_.fovRad, fovCharge, a), from_.fovRad, b);
	state_.nearClip = from_.nearClip;
	state_.farClip = from_.farClip;
	state_.upVector = VGet(0.0f, 1.0f, 0.0f);
	state_.kind_ = CAMERA_KIND::EVENT;

	VECTOR dir = VSub(state_.target, state_.position);
	if (VSquareSize(dir) > 0.0001f) state_.rotation = Quaternion::LookRotation(dir);
}
