#pragma once
#include<memory>
#include "GameModeBase.h"
#include"../../../Object/Actor/Camera/EventPathVirtualCamera.h"

class BossBase;
class PlayerBase;

class GameModeBoss : public GameModeBase
{
public:
	GameModeBoss(SceneGame* game);
	~GameModeBoss(void) override = default;

	void Enter(void) override;
	void Update(void) override;
	void Exit(void) override;
	bool IsCleared(void) const override;
	bool IsFinished(void) const override;

	void CreateActor(void) override;
	void RegisterEvent(void)override;
private:
	enum class RESULT { NONE, CLEAR, FAILED };
	RESULT result_ = RESULT::NONE;

	// ===== 登場演出 =====
	// WAIT：ボスとプレイヤーが出るのを待つ → INTRO：登場カメラ → RETURN：いつものカメラへ戻る → FIGHT：戦闘
	enum class PHASE { WAIT, INTRO, RETURN, FIGHT };
	PHASE phase_ = PHASE::WAIT;
	static constexpr int INTRO_CAM_PRIORITY = 60;		// ブレイク攻撃のカメラ（50）より上
	static constexpr float INTRO_SEC = 5.0f;			// 登場カメラの長さ（秒）
	static constexpr float INTRO_START_DIST = 180.0f;	// 始まり：ボスの前（プレイヤー側）への距離
	static constexpr float INTRO_START_HEIGHT = 60.0f;	// 始まり：高さ（低い所から見上げる）
	static constexpr float INTRO_END_DIST = 380.0f;		// 終わり：距離（引いていく）
	static constexpr float INTRO_END_HEIGHT = 150.0f;	// 終わり：高さ
	static constexpr float INTRO_LOOK_HEIGHT = 110.0f;	// 見る所の高さ（ボスの足元から）
	std::unique_ptr<EventPathVirtualCamera> introCam_;
	void StartIntro(BossBase* boss, PlayerBase* player);
};