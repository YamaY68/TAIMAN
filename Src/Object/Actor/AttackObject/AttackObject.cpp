#include "AttackObject.h"
#include<cmath>
#include"../../Manager/ActorManager/ActorManager.h"
#include"../../../Manager/Scene/SceneManager.h"
#include"../../Common/AnimationController.h"
#include"../Damage/DamageInfo.h"
#include"../Damage/IDamageable.h"
#include"../Charactor/CharactorBase.h"
#include"../../../Manager/Effect/EffectManager.h"
#include"../../../Manager/Event/EventManager.h"
#include"../../../Manager/Event/Events.h"
#include"../../../Manager/Sound/SoundManager.h"

namespace
{
	constexpr float PARRY_SHAKE_SEC = 0.15f;	// パリィの揺れの長さ（秒）
	constexpr float PARRY_SHAKE_POWER = 3.0f;	// パリィの揺れの強さ
	constexpr float PARRY_FLASH_FRAMES = 5.0f;	// 画面が白く光るフレーム数
	constexpr float PARRY_WAVE_SCALE = 0.6f;	// 衝撃波の大きさ（倍率）
}

AttackObject::AttackObject(EntityID ownerID, IActorWorld* world, const AttackParam& param, ColliderLayer layer)
: ownerID_(ownerID), world_(world), param_(param), layer_(layer)
{
	// 同じ組の攻撃があればそのリストを使う（無ければ自分だけのリスト）
	hitList_ = param_.sharedHitList ? param_.sharedHitList : std::make_shared<std::vector<EntityID>>();
	bodyType_ = BodyType::STATIC;
}

void AttackObject::SubInit(void)
{
	if (ActorBase* owner = GetOwner())
	{
		const Transform& t = owner->GetTransform();
		dir_ = t.GetForward();
		// 攻撃の向きを、出した時の前方向にする（付いていくエフェクトの向きに使う）
		transform_.quaRot = Quaternion::Euler(0.0, atan2f(dir_.x, dir_.z), 0.0);
		transform_.pos = VAdd(t.pos, 
			VAdd(VScale(dir_, param_.forwardOffset),VGet(0.0f, param_.height, 0.0f))
		);
		// 斬撃（攻撃した人に少しの間付いていく。向きは攻撃した人の前、傾きは攻撃ごと）
		if (param_.slashEffect != EFFECT::NONE)
		{
			if (param_.slashFollowSelf)
			{
				// 飛ぶ斬撃：攻撃そのものに付いていく
				EffectManager::GetInstance().PlayFollow(param_.slashEffect, GetEntityID(),
					VGet(0.0f, 0.0f, 0.0f), 1.0f, "", param_.slashRoll);
			}
			else
			{
				EffectManager::GetInstance().PlayFollow(param_.slashEffect, ownerID_,
					VGet(0.0f, param_.height, 0.0f), 1.0f, "", param_.slashRoll);
			}
		}
	}
	else
	{
		isDead_ = true;
	}
}

void AttackObject::SubUpdate(void)
{
if (isDead_) return;
    UpdatePosition();
	UpdateLifeTime();
}

void AttackObject::SubDraw(void)
{
	// コライダーの描画はActorBase::DrawDebug3Dで行う
}

void AttackObject::InitCollider(void)
{
    Collider c;
    c.shape = CollisionShape::SPHERE;
    c.sphere.radius = param_.radius;
    c.layer = layer_;
    // 自陣営の攻撃は味方に当たらない
    switch (layer_)
    {
    case ColliderLayer::PLAYER_ATTACK:
        c.mask = ColliderFilter::MakeMask({ ColliderLayer::ENEMY });
        break;
    case ColliderLayer::ENEMY_ATTACK:
        c.mask = ColliderFilter::MakeMask({ ColliderLayer::PLAYER });
        break;
    default:
        c.mask = ColliderFilter::MakeMask({ ColliderLayer::ACTOR, ColliderLayer::PLAYER, ColliderLayer::ENEMY });
        break;
    }
    c.isTrigger = true;
    c.isDebug = true;
    c.debugColor = GetColor(255, 128, 0);
    AddCollider(c);
}

void AttackObject::OnHit(const HitContext& context)
{
	if (isDead_ || !context.otherActor || !context.otherCollider) return;
    EntityID id = context.otherActor->GetEntityID();
    if (id == ownerID_) return;
    auto contains = [](const std::vector<EntityID>& v, EntityID e)
        { return std::find(v.begin(), v.end(), e) != v.end(); };

    switch (context.otherCollider->layer)
    {
    case ColliderLayer::COUNTER:
    {
        // 被弾済み・回避済みの攻撃では成立しない
        if (contains(damagedList_, id) || contains(evadedList_, id)) return;
        auto* c = dynamic_cast<CharactorBase*>(context.otherActor);
        if (!c) return;
        switch (c->OnCounterSensor())
        {
        case CharactorBase::CounterResult::JUST_EVADE:
            evadedList_.push_back(id);
            if (!contains(*hitList_, id)) { hitList_->push_back(id); ownHitCount_++; }	// 回避された攻撃は以後当たらない
            break;
        case CharactorBase::CounterResult::PARRY:
            if (!contains(*hitList_, id)) { hitList_->push_back(id); ownHitCount_++; }
            if (auto* owner = dynamic_cast<CharactorBase*>(GetOwner())) owner->OnAttackParried();
            PlayParryFx(GetHitPos(context.otherActor));
            isDead_ = true;
            break;
        default:
            break;
        }
        return;
    }
    case ColliderLayer::PLAYER:
    case ColliderLayer::ENEMY:
        break;	// 本体：以下の通常ダメージ処理
    default:
        return;	// センサー等
    }

    if (contains(*hitList_, id)) return;	// 自分か、同じ組の攻撃がもう当たっている
    if (param_.maxHitCount >= 0 && ownHitCount_ >= param_.maxHitCount) return;

    hitList_->push_back(id);
    ownHitCount_++;
	auto* target = dynamic_cast<IDamageable*>(context.otherActor);
	if (!target) return;                        // ダメージを受けないもの（ステージなど）

	DamageInfo info;
	info.damage = param_.damage;
	info.attackerId = ownerID_;
	info.hitDir = dir_;
	info.postureDamage = param_.postureDamage;
	info.opensPostureWindow = param_.opensPostureWindow;
	info.isBreakAttack = param_.isBreakAttack;

	switch (target->TakeDamage(info))
	{
	case DamageResult::PARRIED:	// 本体判定が先に処理された場合の保険
		if (auto* owner = dynamic_cast<CharactorBase*>(GetOwner()))
		{
			owner->OnAttackParried();
		}
		if (auto* c = dynamic_cast<CharactorBase*>(context.otherActor))
		{
			c->OnParrySucceeded();
		}
		PlayParryFx(GetHitPos(context.otherActor));
		isDead_ = true;
		break;
	case DamageResult::HIT:
		damagedList_.push_back(id);
		// プレイヤーの攻撃が当たった音（弱い閃光なら弱、それ以外は強。プレイヤーの被弾音は PlayerBase）
		if (layer_ == ColliderLayer::PLAYER_ATTACK)
		{
			SoundManager::PlaySE(param_.hitEffect == EFFECT::HIT ? SE::HIT_LIGHT : SE::HIT_HEAVY);
		}
		// ヒットの閃光（種類は攻撃ごとの hitEffect）
		EffectManager::GetInstance().Play(param_.hitEffect, GetHitPos(context.otherActor));
		if (auto* owner = dynamic_cast<CharactorBase*>(GetOwner()))
		{
			owner->OnAttackHit();
		}
		ShakeOnHit(1.0f);
		break;
	case DamageResult::GUARDED:	// ガードで防がれた（ダメージなし）
		damagedList_.push_back(id);
		EffectManager::GetInstance().Play(EFFECT::GUARD, GetHitPos(context.otherActor));
		SoundManager::PlaySE(SE::GUARD);
		ShakeOnHit(0.5f);	// ガードされた時は半分
		break;
	case DamageResult::IGNORED:
		break;
	}
}

void AttackObject::ShakeOnHit(float rate) const
{
	if (param_.hitShakeSec <= 0.0f || param_.hitShakePower <= 0.0f) return;
	CameraShakeEvent ev;
	ev.sec_ = param_.hitShakeSec;
	ev.power_ = param_.hitShakePower * rate;
	EventManager::GetInstance().Publish(ev);
}

void AttackObject::PlayParryFx(const VECTOR& pos) const
{
	auto& fx = EffectManager::GetInstance();
	fx.Play(EFFECT::PARRY, pos);						// 閃光（子で青白い粒も出る）
	fx.Play(EFFECT::SHOCKWAVE, pos, PARRY_WAVE_SCALE);	// 小さい衝撃波
	fx.StartScreenFlash(PARRY_FLASH_FRAMES);
	CameraShakeEvent ev;
	ev.sec_ = PARRY_SHAKE_SEC;
	ev.power_ = PARRY_SHAKE_POWER;
	EventManager::GetInstance().Publish(ev);
}

VECTOR AttackObject::GetHitPos(ActorBase* other) const
{
	VECTOR targetPos = other->GetTransform().pos;
	return VScale(VAdd(transform_.pos, VGet(targetPos.x, transform_.pos.y, targetPos.z)), 0.5f);
}

ActorBase* AttackObject::GetOwner(void) const
{
	if (!world_ || ownerID_ == INAVALID_ENTITY_ID) return nullptr;
	return world_->GetActor(ownerID_);
}

void AttackObject::UpdatePosition(void)
{
	if (param_.folowrOwner)
	{
		ActorBase* owner = GetOwner();
		if (!owner) {
			isDead_ = true; return;
		}
		const Transform& t = owner->GetTransform();
		transform_.pos = VAdd(t.pos, VAdd(VScale(t.GetForward(), param_.forwardOffset),
			VGet(0.0f, param_.height, 0.0f)));
	}
	else {
		transform_.pos = VAdd(transform_.pos, VScale(dir_, param_.speed));
	}
}

void AttackObject::UpdateLifeTime(void)
{
	if (param_.folowrOwner && param_.endRate >= 0.0f)
	{
		ActorBase* owner = GetOwner();
		AnimationController* anim = owner ? owner->GetAnimationController() : nullptr;
		if (!anim || anim->GetPlayType() != param_.animType || anim->GetProgressRate() >= param_.endRate)
		{
			isDead_ = true;
		}
		return;
	}
	timer_ += SceneManager::GetInstance().GetDeltaTime();
	if (timer_ >= param_.lifeTime)isDead_ = true;
}
