#pragma once

struct AttackParam
{
	float radius = 20.0f; // 攻撃範囲の半径
	float forwardOffset = 10.0f; // 攻撃範囲の前方オフセット
	float height = 20.0f; // 攻撃範囲の高さ
	float lifeTime = 1.0f; // 攻撃オブジェクトの寿命
	float speed = 0.0f; // 攻撃オブジェクトの移動速度;
	bool folowrOwner = false; // 攻撃オブジェクトが所有者を追従するかどうか
	int maxHitCount = 1; // 攻撃オブジェクトがヒットできる最大回数
	int damage = 0; // 攻撃オブジェクトが与えるダメージ量
	float endRate = -1.0f;
	int animType = -1;
};