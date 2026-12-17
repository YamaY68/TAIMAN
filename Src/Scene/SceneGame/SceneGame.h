#pragma once
#include "../SceneBase.h"
#include<ShaderKit/ShaderKit.h>
#include<vector>
#include<memory>

class ActorManager;
class CollisionManager;
class FactoryManager;
class TimeManager;
class CameraManager;
class GameModeBase;
class IEventHandler;

class DebugFreeVirtualCamera;
class PlayerFollowVirtualCamera;

class SceneGame :
    public SceneBase
{
public:
    SceneGame(void);
    ~SceneGame(void);

	void SubLoad(void)override;
	void SubInit(void)override;
	void SubUpdate(void)override;
	bool SubPrepare3D(VECTOR& camPos)override;
	void SubDraw3D(void)override;
	bool SubGetShadowCenter(VECTOR& center)override;
#ifdef _DEBUG
	void SubDrawDebug3D(void)override;
#endif
	void SubDraw(void)override;
	void SubRelease(void)override;
	SCENE_ID GetSceneID(void)const override { return SCENE_ID::GAME; }

	void ChangeMode(std::unique_ptr<GameModeBase>nextMode);

	ActorManager* GetActorManager(void) const { return actorManager_.get(); }
	CollisionManager* GetCollisionManager(void) const { return collisionManager_.get(); }
	FactoryManager* GetFactoryManager(void) const { return factoryManager_.get(); }
	TimeManager* GetTimeManager(void) const { return timeManager_.get(); }
	CameraManager* GetCameraManager(void) const { return cameraManager_.get(); }

private:
	std::unique_ptr<ActorManager>     actorManager_;
	std::unique_ptr<CollisionManager> collisionManager_;
	std::unique_ptr<FactoryManager>   factoryManager_;
	std::unique_ptr<TimeManager>      timeManager_;
	std::unique_ptr<CameraManager>    cameraManager_;

	// 現在動作中のゲームモード（無双 / ボス）
	std::unique_ptr<GameModeBase>     currentMode_;

	std::unique_ptr< DebugFreeVirtualCamera>debugCamera_;
	std::unique_ptr<PlayerFollowVirtualCamera>followCamera_;

	std::vector<std::unique_ptr<IEventHandler>>eventHandlers_;

	//決着してリザルト（ポーズ画面）を出したか
	bool isResultShown_ = false;
	sk::LightSettings prevLight_;	// ゲーム前の光（SubRelease で戻す）

	//操作方法の表示（TABで切替。リトライしても状態を保つ）
	static inline bool isShowControls_ = true;
	void DrawControls(void);
};

