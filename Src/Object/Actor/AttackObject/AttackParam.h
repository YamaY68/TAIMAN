#pragma once
#include<memory>
#include<vector>
#include<cstdint>
#include"../../../Manager/Effect/EffectType.h"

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
	float postureDamage = 0.0f;		// 体幹を削る量（0なら敵側の既定値）
	bool opensPostureWindow = false;// 体幹が削れる窓を開く契機になるか（通常コンボのフィニッシュなど）
	bool isBreakAttack = false;		// ブレイク攻撃か（ブレイク中の敵に当たると大きく怯ませる）
	EFFECT hitEffect = EFFECT::HIT;	// 当たった時に出すエフェクト（NONE なら出さない）
	EFFECT slashEffect = EFFECT::NONE;	// 攻撃が出た時の斬撃（NONE なら出さない）
	float slashRoll = 0.0f;			// 斬撃の傾き（度。前方向を軸に回す。0：水平、90：縦）
	bool slashFollowSelf = false;	// 斬撃を攻撃そのものに付けるか（飛ぶ斬撃。false なら攻撃した人に付く）
	float hitShakeSec = 0.0f;		// 当たった時に画面を揺らす秒数（0：揺らさない。ガードされた時は半分の強さ）
	float hitShakePower = 0.0f;		// 当たった時の揺れの強さ
	// 同じ組の攻撃（本体と飛ぶ斬撃）で当たった相手を共有する。同じ相手にはどちらか片方しか当たらない（null：自分だけ）
	std::shared_ptr<std::vector<uint32_t>> sharedHitList;
};