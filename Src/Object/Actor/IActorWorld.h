#pragma once
#include<memory>
#include<cstdint>
#include<functional>
#include<DxLib.h>
#include"EntityKind.h"
class ActorBase;
using EntityID = uint32_t;

class IActorWorld
{
public:
	virtual ~IActorWorld(void) = default;
	virtual void Spawn(std::unique_ptr<ActorBase>actor) = 0;
	virtual ActorBase* GetActor(EntityID id) = 0;
	//指定種別のアクターを1体取得（いなければnullptr）
	virtual ActorBase* FindActorByKind(ENTITY_KIND kind)const = 0;
	//指定種別で一番近いアクターを取得（水平距離、maxDistance以内。いなければnullptr）
	virtual ActorBase* FindNearestActor(ENTITY_KIND kind, const VECTOR& pos, float maxDistance)const = 0;
	//条件(pred)を満たすものの中で一番近いアクターを取得（水平距離、maxDistance以内。いなければnullptr）
	virtual ActorBase* FindNearestActorIf(ENTITY_KIND kind, const VECTOR& pos, float maxDistance, const std::function<bool(ActorBase*)>& pred)const = 0;
};