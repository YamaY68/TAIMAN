#pragma once
#include<memory>
#include<cstdint>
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
};