#pragma once
#include<DxLib.h>
#include<cstdint>
#include"../../Object/Actor/EntityKind.h"
using EntityID = uint32_t;

struct LockonToggleEvent
{
	VECTOR playerPos_;
};

struct LockonChangeTargetEvent
{
	VECTOR playerPos_;
	EntityID currentTargetId_ = 0xffffffff;
};

struct BulletTimeEvent
{
	float timeScale_;
	float duration_;
};

//バレットタイムの残り時間を延長（ラッシュ開始時など）
struct BulletTimeExtendEvent
{
	float duration_;
};

//バレットタイムを即時終了（ラッシュ終了時など）
struct BulletTimeEndEvent
{
};

//死亡アニメーション終了（Enqueueで通知）
struct ActorDeathEndEvent
{
	EntityID id_ = 0xffffffff;
	ENTITY_KIND kind_ = ENTITY_KIND::NONE;
};
