#pragma once
#include<memory>
#include<cstdint>
class ActorBase;
using EntityID = uint32_t;

class IActorWorld
{
public:
	virtual ~IActorWorld(void) = default;
	virtual void Spawn(std::unique_ptr<ActorBase>actor) = 0;
	virtual ActorBase* GetActor(EntityID id) = 0;
};