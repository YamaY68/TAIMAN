#include "StageBoundary.h"
#include<cmath>
#include"../../ActorBase.h"
#include"../../../Manager/ActorManager/ActorManager.h"

void StageBoundary::Apply(const ActorManager& actorManager)
{
	for (const auto& actor : actorManager.GetActors())
	{
		if (!actor) continue;
		ENTITY_KIND kind = actor->GetKind();
		if (kind != ENTITY_KIND::PLAYER && kind != ENTITY_KIND::ENEMY) continue;

		VECTOR& pos = actor->GetTransform().pos;
		float dx = pos.x - CENTER_X;
		float dz = pos.z - CENTER_Z;
		float dist = std::sqrt(dx * dx + dz * dz);
		if (dist <= RADIUS) continue;

		// ‰~‚Ìã‚Ü‚Å–ß‚·i‚‚³‚Í‚»‚Ì‚Ü‚Üj
		float k = RADIUS / dist;
		pos.x = CENTER_X + dx * k;
		pos.z = CENTER_Z + dz * k;
	}
}
