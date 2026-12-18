#pragma once
#include<DxLib.h>
#include<cstdint>
#include"../../Object/Actor/EntityKind.h"
#include"../Sky/SkyType.h"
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

//画面を揺らす（攻撃が当たった時など。今の揺れより弱ければ無視）
struct CameraShakeEvent
{
	float sec_ = 0.0f;
	float power_ = 0.0f;
};

//空を変える（ボスの段階など。sec 秒かけて移る。0 ですぐ）
struct SkyChangeEvent
{
	SKY_TYPE type_ = SKY_TYPE::DUSK;
	float sec_ = 0.0f;
};

//死亡アニメーション終了（Enqueueで通知）
struct ActorDeathEndEvent
{
	EntityID id_ = 0xffffffff;
	ENTITY_KIND kind_ = ENTITY_KIND::NONE;
};
