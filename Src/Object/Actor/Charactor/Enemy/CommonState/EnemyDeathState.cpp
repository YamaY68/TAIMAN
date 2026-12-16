#include "EnemyDeathState.h"
#include"../../../../Common/AnimationController.h"
#include"../../../../../Manager/Event/EventManager.h"
#include"../../../../../Manager/Event/Events.h"

void EnemyDeathState::OnEnter(EnemyBase* enemy)
{
	isLoop_ = false;
	canFlinch_ = false;
	auto* anim = enemy->GetAnimationController();
	if (anim && anim->Has((int)EnemyBase::ANIMATION_TYPE::DEATH))
	{
		anim->Play((int)EnemyBase::ANIMATION_TYPE::DEATH, false, true);
	}
}

void EnemyDeathState::OnUpdate(EnemyBase* enemy)
{
	// 死亡アニメ終了（未登録なら即終了扱い）で一度だけ通知
	auto* anim = enemy->GetAnimationController();
	const bool end = !anim || !anim->Has((int)EnemyBase::ANIMATION_TYPE::DEATH) || anim->IsEnd();
	if (end && !enemy->IsDead())
	{
		ActorDeathEndEvent ev;
		ev.id_ = enemy->GetEntityID();
		ev.kind_ = ENTITY_KIND::ENEMY;
		EventManager::GetInstance().Enqueue(ev);
		enemy->FinishDeath();	// PostUpdateで除去
	}
}
