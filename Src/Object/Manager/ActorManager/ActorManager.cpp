#include "ActorManager.h"
#include"../../../Manager/Collision/CollisionManager.h"
#include"../../Actor/ActorBase.h"


ActorManager::ActorManager(void)
{
	actors_.resize(MAX_ACTORS);
	freeEntityIDs_.clear();
	freeEntityIDs_.reserve(MAX_ACTORS);
	for (size_t i = 0; i < MAX_ACTORS; ++i)
	{
		freeEntityIDs_.push_back(static_cast<EntityID>(MAX_ACTORS - 1 - i));
	}
}

ActorManager::~ActorManager(void)
{
}

void ActorManager::Update(float timeScale)
{
	for (auto& actor : actors_)
	{
		if (actor)
		{
			// 時間倍率を無視するアクター（ラッシュ中のプレイヤーなど）は等速
			actor->Update(actor->IsIgnoreTimeScale() ? 1.0f : timeScale);
		}
	}
	}
void ActorManager::PostUpdate(void)
{
	for (auto& actor : actors_)
	{
		if (actor)
		{
			actor->PostUpdate();
		}
	}

	for (auto& actor : actors_)
	{
		if (actor && actor->IsDead()) DestroyActor(actor->GetEntityID());
	}
	ProcessPendingDestroys();
	ProcessPendingSpawn();
	}
void ActorManager::Draw3D(void)
{
	for (auto& actor : actors_)
	{
		if (actor) actor->Draw3D();
	}
}
void ActorManager::DrawUI(void)
{
	for (auto& actor : actors_)
	{
		if (actor) actor->DrawUI();
	}
}
#ifdef _DEBUG
void ActorManager::DrawDebug3D(void)
{
	for (auto& actor : actors_)
	{
		if (actor) actor->DrawDebug3D();
	}
}
#endif
void ActorManager::Release(void)
{
	freeEntityIDs_.clear();
	freeEntityIDs_.reserve(MAX_ACTORS);

	for (size_t i = 0; i < MAX_ACTORS; ++i)
	{
		if (actors_[i])
		{
			if (colMng_)
			{
				colMng_->UnregisterActor(static_cast<uint32_t>(i));
			}
			actors_[i]->Release();
			actors_[i].reset();
		}
		freeEntityIDs_.push_back(static_cast<EntityID>(MAX_ACTORS - 1 - i));
	}

	pendingDestroys_.clear();
	activeEntityCount_ = 0;
}

std::vector<EntityID> ActorManager::RegisterActors(std::vector<std::unique_ptr<ActorBase>> newActors)
{
	std::vector<EntityID> registeredIDs;
	registeredIDs.reserve(newActors.size());

	for (auto& actor : newActors)
	{
		if (!actor) continue;
		EntityID id = RegisterActor(std::move(actor));
		if (id != INAVALID_ENTITY_ID)
		{
			registeredIDs.push_back(id);
		}
	}
	return registeredIDs;
}

EntityID ActorManager::RegisterActor(std::unique_ptr<ActorBase> newActor)
{
	if (!newActor || freeEntityIDs_.empty())return INAVALID_ENTITY_ID;
	EntityID id = freeEntityIDs_.back();
	freeEntityIDs_.pop_back();
	actors_[id] = std::move(newActor);
	actors_[id]->SetEntityID(id); 
	actors_[id]->SetWorld(this);
	actors_[id]->Load();
	actors_[id]->Init();
	if (colMng_)colMng_->RegisterActor(actors_[id].get(), id);
	++activeEntityCount_;
	return id;
}

void ActorManager::DestroyActor(EntityID id)
{
	if (id < MAX_ACTORS && actors_[id])
	{
		if (std::find(pendingDestroys_.begin(), pendingDestroys_.end(), id) == pendingDestroys_.end())
		{
			pendingDestroys_.push_back(id);
		}
	}
}

ActorBase* ActorManager::FindActorByKind(ENTITY_KIND kind) const
{
	for (const auto& actor : actors_)
	{
		// 生存しており、Kindが一致する最初のアクターを返す
		if (actor && actor->GetEntityKind() == kind)
		{
			return actor.get();
		}
	}
	return nullptr;
}

std::vector<ActorBase*> ActorManager::FindActorsByKind(ENTITY_KIND kind) const
{
	std::vector<ActorBase*> result;
	if (activeEntityCount_ > 0)
	{
		result.reserve(activeEntityCount_); 
	}

	for (const auto& actor : actors_)
	{
		if (actor && actor->GetEntityKind() == kind)
		{
			result.push_back(actor.get());
		}
	}
	return result;
}


ActorBase* ActorManager::FindNearestActor(ENTITY_KIND kind, const VECTOR& pos, float maxDistance) const
{
	return FindNearestActorIf(kind, pos, maxDistance, nullptr);
}

ActorBase* ActorManager::FindNearestActorIf(ENTITY_KIND kind, const VECTOR& pos, float maxDistance, const std::function<bool(ActorBase*)>& pred) const
{
	ActorBase* nearest = nullptr;
	float nearestSq = maxDistance * maxDistance;
	for (const auto& actor : actors_)
	{
		if (!actor || !actor->IsActive() || actor->IsDead())continue;
		if (actor->GetEntityKind() != kind)continue;
		if (pred && !pred(actor.get()))continue;
		VECTOR v = VSub(actor->GetTransform().pos, pos);
		v.y = 0.0f;
		const float distSq = VDot(v, v);
		if (distSq <= nearestSq)
		{
			nearestSq = distSq;
			nearest = actor.get();
		}
	}
	return nearest;
}

ActorBase* ActorManager::FindNextLockonEnemy(const VECTOR& playerPos, float maxDistance, EntityID currentTargetId)
{
	std::vector<ActorBase*>enemies;
	const float maxDistsSq = maxDistance * maxDistance;
	for (auto& actor : actors_)
	{
		if (!actor || !actor->IsActive())continue;
		if (actor->GetEntityKind() != ENTITY_KIND::ENEMY)continue;
		VECTOR toEnemy = VSub(actor->GetTransform().pos, playerPos);
		toEnemy.y = 0.0f;
		float distSq = VDot(toEnemy, toEnemy);
		if (distSq <= maxDistsSq && distSq >= 1.0f)
		{
			enemies.push_back(actor.get());
		}
	}
	std::sort(enemies.begin(), enemies.end(),
		[](const ActorBase* a, const ActorBase* b) {
			return a->GetEntityID() < b->GetEntityID(); });
	if (enemies.empty())return nullptr;
	int currentIndex = -1;
	for (int i = 0; i < static_cast<int>(enemies.size()); ++i)
	{
		if (enemies[i]->GetEntityID() == currentTargetId)
		{
			currentIndex = i;
			break;
		}
	}
	int nextIndex = 0;
	if (currentIndex != -1)
	{
		nextIndex = (currentIndex + 1) % enemies.size();
	}
	return enemies[nextIndex];
}

void ActorManager::ProcessPendingDestroys(void)
{
	for (EntityID id : pendingDestroys_)
	{
		if (actors_[id])
		{
			if (colMng_)
			{
				colMng_->UnregisterActor(id);
			}
			actors_[id]->Release();
			actors_[id].reset();

			freeEntityIDs_.push_back(id);
			--activeEntityCount_;
		}
	}
	pendingDestroys_.clear();
}

void ActorManager::ProcessPendingSpawn(void)
{
	auto spawns = std::move(pendingSpawns_);
	pendingSpawns_.clear();
	for (auto& a : spawns)RegisterActor(std::move(a));
}
