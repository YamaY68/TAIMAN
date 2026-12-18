#include "DeathState.h"
#include "../PlayerBase.h"
#include "../../../../Common/AnimationController.h"
#include "../../../../../Manager/Event/EventManager.h"
#include "../../../../../Manager/Event/Events.h"
#include"../../../../../Manager/Sound/SoundManager.h"

void DeathState::Enter(ActorBase* owner)
{
    SoundManager::PlaySE(SE::PLAYER_DEATH);
    isLoop_ = false;
    stateFrame_ = 0;
    notified_ = false;
    auto* anim = owner->GetAnimationController();
    if (anim && anim->Has((int)PlayerBase::ANIMATION_TYPE::DEATH))
    {
        anim->Play((int)PlayerBase::ANIMATION_TYPE::DEATH, false, true);
    }
}

void DeathState::Update(ActorBase* owner)
{
    owner->GetMoveMent().SetInputMovePow(VGet(0.0f, 0.0f, 0.0f));

    // 死亡アニメ終了（未登録なら即終了扱い）で一度だけ通知
    auto* anim = owner->GetAnimationController();
    const bool end = !anim || !anim->Has((int)PlayerBase::ANIMATION_TYPE::DEATH) || anim->IsEnd();
    if (end && !notified_)
    {
        notified_ = true;
        ActorDeathEndEvent ev;
        ev.id_ = owner->GetEntityID();
        ev.kind_ = ENTITY_KIND::PLAYER;
        EventManager::GetInstance().Enqueue(ev);
    }
}

void DeathState::Exit(ActorBase* owner)
{
    stateFrame_ = 0;
}
