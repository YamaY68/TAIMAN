#pragma once
#include<vector>
#include"../ActorBase.h"


class ActorManager;

class AttackObject :
    public ActorBase
{
public:
	AttackObject(EntityID ownerId, IActorWorld* world, const AttackParam& param, ColliderLayer layer);
		bool IsDead(void)const { return isDead_; }
protected:
	void SubInit(void) override;
	void SubUpdate(void) override;
	void SubDraw(void)override;
	void InitCollider(void) override;
	void OnHit(const HitContext& context) override;

private:
	ActorBase* GetOwner(void)const;
	// エフェクトを出す位置（攻撃の位置と相手の中間。高さは攻撃の高さ）
	VECTOR GetHitPos(ActorBase* other) const;
	//当たった時に画面を揺らす（rate：強さの倍率。ガードされた時は半分）
	void ShakeOnHit(float rate) const;
	//パリィされた時の演出（閃光＋粒・小さい衝撃波・揺れ・画面の白フラッシュ）
	void PlayParryFx(const VECTOR& pos) const;
	void UpdatePosition(void);
	void UpdateLifeTime(void);
	EntityID ownerID_ = 0xffffffff; 
	IActorWorld* world_;  
	AttackParam param_;
	ColliderLayer layer_;
	float timer_ = 0.0f;
	VECTOR dir_ = VGet(0, 0, 0);
	std::vector<EntityID>hitList_;
	std::vector<EntityID>damagedList_;	//実際にダメージを与えた相手
	std::vector<EntityID>evadedList_;	//ジャスト回避された相手
	bool isDead_ = false;
};

