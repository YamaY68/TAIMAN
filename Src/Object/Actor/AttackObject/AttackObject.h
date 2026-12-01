#pragma once
#include<vector>
#include"../ActorBase.h"

struct AttackParam
{
	float radius = 20.0f; // 攻撃範囲の半径
	float forwardOffset = 10.0f; // 攻撃範囲の前方オフセット
	float height = 20.0f; // 攻撃範囲の高さ
	float lifeTime = 1.0f; // 攻撃オブジェクトの寿命
	float speed = 0.0f; // 攻撃オブジェクトの移動速度;
	bool folowrOwner = false; // 攻撃オブジェクトが所有者を追従するかどうか
	int maxHitCount = 1; // 攻撃オブジェクトがヒットできる最大回数
};
class ActorManager;

class AttackObject :
    public ActorBase
{
public:
	AttackObject(EntityID ownerID, ActorManager* actorMng, const AttackParam& param, ColliderLayer layer);
	bool IsDead(void)const { return isDead_; }

protected:
	void SubInit(void) override;
	void SubUpdate(void) override;
	void SubDraw(void)override;
	void InitCollider(void) override;
	void OnHit(const HitContext& context) override;

private:
	ActorBase* GetOwner(void)const;
	void UpdatePosition(void);
	EntityID ownerID_ = 0xffffffff; 
	ActorManager* actorManager_ = nullptr;
	AttackParam param_;
	ColliderLayer layer_;
	float timer_ = 0.0f;
	VECTOR dir_ = VGet(0, 0, 0);
	std::vector<EntityID>hitList_;
	bool isDead_ = false;
};

