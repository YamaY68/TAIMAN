#pragma once
#include "../BossBase.h"

//テスト用ボス（モデルとアニメはTestEnemyのものを流用）
class TestBoss :
	public BossBase
{
public:
	//ボス固有の攻撃アニメ（EnemyBase::ANIMATION_TYPE::EX_START以降を使う）
	enum class BOSS_ANIM
	{
		THRUST = (int)EnemyBase::ANIMATION_TYPE::EX_START,
		HORIZON,
		OVERHAND,
		JUMP_ATTACK,
	};

	TestBoss(void);
	~TestBoss(void) override;

	void SubLoad(void) override;
	void SubInit(void) override;
	void SubDraw(void) override;
	void SubRelease(void) override;
	void InitCollider(void) override;

private:
	void LoadAnimation(void)override;
	void InitAnimation(void)override;
	void CreateState(void)override;
};
