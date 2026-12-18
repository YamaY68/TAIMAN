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
		INTRO,		// 登場の威嚇（Intro.mv1）
	};

	TestBoss(void);
	~TestBoss(void) override;

	void SubLoad(void) override;
	void SubInit(void) override;
	void SubDraw(void) override;
	void SubRelease(void) override;
	void InitCollider(void) override;

	void Draw3D(void) override;
	// 登場で流す威嚇
	int GetIntroAnim(void)const override { return (int)BOSS_ANIM::INTRO; }

protected:
	MATERIAL GetMaterialType(void) const override { return MATERIAL::BOSS; }
	void EnemyUpdate(void) override;
	// 第2段階：横斬り・振り下ろしの判定が出たら赤黒い斬撃を飛ばす
	void OnAttackSpawned(const AttackParam& param) override;

private:
	// 第2段階の刃のオーラ（左手の先の刃に沿って CLAW_AURA を出す）
	static constexpr int AURA_INTERVAL = 2;			// 出す間隔（フレーム）
	static constexpr int AURA_COUNT = 2;			// 1回に出す数
	static constexpr float BLADE_LEN_RATE = 1.6f;	// 刃の長さ（前腕の長さに対する倍率）
	int auraTimer_ = 0;
	int handFrame_ = -1;		// mixamorig:LeftHand
	int foreArmFrame_ = -1;		// mixamorig:LeftForeArm
	void UpdateBladeAura(void);

	// 第2段階の刃の光（BossGlowPS。プレイヤーの剣の光と同じ作り）
	static constexpr float BLADE_GLOW_MAX = 3.0f;			// 光る強さ
	static constexpr float BLADE_GLOW_FADE_IN = 60.0f;		// 第2段階に入ってから光り切るまで（フレーム）
	static constexpr float BLADE_GLOW_PULSE = 0.25f;		// 脈打つ幅（0：一定）
	static constexpr float BLADE_LIGHT_INTENSITY = 15.0f;	// 周りを赤く照らす点光源の強さ
	static constexpr float BLADE_LIGHT_RANGE = 220.0f;		// 点光源の届く範囲
	float bladeGlowFrame_ = 0.0f;	// 第2段階に入ってからのフレーム
	float GetBladeGlow(void) const;

	// 強化中（刃の光・オーラ・斬撃）か：第2段階か、最初から強化する難易度
	bool IsEnraged(void) const;

	void LoadAnimation(void)override;
	void InitAnimation(void)override;
	void CreateState(void)override;
};
