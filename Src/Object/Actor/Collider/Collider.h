#pragma once
#include<cstdint>
#include<DxLib.h>
#include<initializer_list>

static constexpr VECTOR ZERO = { 0.0f,0.0f,0.0f };


enum class ColliderLayer :uint8_t
{
	IDLE=0,
	STAGE,
	ACTOR,
	PLAYER_ATTACK,
	ENEMY_ATTACK,
	PLAYER,		//プレイヤー本体
	ENEMY,		//敵本体
	COUNTER,	//ジャスト回避・パリィ共通センサー

	MAX,
};

enum class CollisionShape :uint8_t
{
	IDLE=0,
	SPHERE,
	CAPSULE,
	CUBE,

	MAX,
};

namespace ColliderFilter
{
	inline uint32_t LayerBit(ColliderLayer layer)
	{
		if (layer == ColliderLayer::IDLE)return 0;
		return 1 << static_cast<uint32_t>(layer);
	}

	inline uint32_t MakeMask(std::initializer_list<ColliderLayer>layers)
	{
		uint32_t mask = 0;
		for (auto layer : layers)
		{
			mask |= LayerBit(layer);
		}
		return mask;
	}
	inline bool CheckMask(uint32_t maskA, ColliderLayer layerB, uint32_t maskB, ColliderLayer layerA)
	{
		if (layerA == ColliderLayer::IDLE || layerB == ColliderLayer::IDLE)return false;
		return (maskA & LayerBit(layerB)) != 0 || (maskB & LayerBit(layerA)) != 0;
	}
}

struct Collider
{
	ColliderLayer layer = ColliderLayer::IDLE;
	uint32_t mask = 0;
	bool isActive = true;
	bool isTrigger = false;
	VECTOR offset = ZERO;
	bool isDebug = false;
	int debugColor = GetColor(255, 0, 0);
	float penetrationRatio = 1;
	const VECTOR* parentPos_ = nullptr;

	CollisionShape shape = CollisionShape::IDLE;
	union
	{
		struct { float radius; }sphere;
		struct { VECTOR halfSize; }box;
		struct { float radius; VECTOR localTop; VECTOR localDown; }capsule;
	};

	VECTOR GetWorldPos(void)const { return VAdd(*parentPos_, offset); }
	void DrawDebug(void)const
	{
#ifdef _DEBUG
		if (!isDebug || !isActive)return;
		VECTOR pos = GetWorldPos();
		switch (shape)
		{
		case CollisionShape::IDLE:
			break;
		case CollisionShape::SPHERE:
			DrawSphere3D(pos, sphere.radius, 16, debugColor, debugColor, false);
			break;
		case CollisionShape::CUBE:
			DrawCube3D(VAdd(pos, box.halfSize), VSub(pos, box.halfSize), debugColor, debugColor, false);
			break;
		case CollisionShape::CAPSULE:
			DrawCapsule3D(
				VAdd(pos, capsule.localDown),
				VAdd(pos, capsule.localTop), 
				capsule.radius, 16, debugColor, debugColor, false);
			break;
		case CollisionShape::MAX:
			break;
		default:
			break;
		}
#endif
	}

};