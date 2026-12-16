#include "HitState.h"
#include "CommonStates.h"
#include "../PlayerBase.h"
#include "../../../../Common/AnimationController.h"
#include "../../../../../Manager/Input/KeyManager.h"

void HitState::Enter(ActorBase* owner)
{
    isLoop_ = false;
    stateFrame_ = 0;
    knockback_ = KNOCKBACK_SPEED * (isGuardHit_ ? GUARD_KNOCKBACK_RATE : 1.0f);
    if (auto* anim = owner->GetAnimationController())
    {
        anim->Play((int)PlayerBase::ANIMATION_TYPE::HIT, false, true);
    }
}

void HitState::HandleInput(ActorBase* owner)
{
    if (stateFrame_ < (isGuardHit_ ? GUARD_CANCEL_FRAME : EVADE_CANCEL_FRAME)) return;
    auto* player = dynamic_cast<PlayerBase*>(owner);
    if (!player) return;

    // 回避キャンセル（入力方向があればその方向、なければ後方へ）
    if (KEY::GetInstance().GetInfo(KEY::KEY_TYPE::EVADE).down)
    {
        VECTOR dir = player->CalculateCameraRelativeMoveDir();
        if (VSquareSize(dir) < 0.0001f) dir = VScale(player->GetTransform().GetForward(), -1.0f);
        if (auto* evade = player->GetState<EvadeState>()) evade->SetEvadeDirection(dir);
        player->ChangeState<EvadeState>();
        return;
    }

    // 攻撃キャンセル（ガードで受けた被弾のみ）
    if (!isGuardHit_) return;
    if (KEY::GetInstance().GetInfo(KEY::KEY_TYPE::LIGHTATTACK).down)
    {
        player->SetAttackType(true);
        player->RequestAttack();
    }
    else if (KEY::GetInstance().GetInfo(KEY::KEY_TYPE::HEAVYATTACK).down)
    {
        player->SetAttackType(false);
        player->RequestAttack();
    }
}

void HitState::Update(ActorBase* owner)
{
    // ノックバック（攻撃の向きへ押され、減衰）
    auto* player = dynamic_cast<PlayerBase*>(owner);
    if (player && knockback_ > 0.1f)
    {
        owner->GetMoveMent().SetInputMovePow(VScale(player->GetKnockbackDir(), knockback_));
        knockback_ *= KNOCKBACK_DECAY;
    }

    if (auto* anim = owner->GetAnimationController())
    {
        if (anim->IsEnd())
        {
            owner->ChangeState<IdleState>();
        }
    }
}

void HitState::Exit(ActorBase* owner)
{
    stateFrame_ = 0;
    isGuardHit_ = false;
    // 被弾後の短い無敵（回避キャンセル時も付与。回避自体も無敵）
    if (auto* player = dynamic_cast<PlayerBase*>(owner))
    {
        player->StartPostHitInvincible();
    }
}
