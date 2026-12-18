#include "TestFactory.h"
#include"../../Actor/ActorBase.h"
#include"../../Actor/Charactor/Player/SowrdsMan/SwordsMan.h"
#include"../../Actor/Stage/Floor/Floor.h"
#include"../../Actor/Stage/SkyDome/SkyDome.h"
#include"../../Actor/Stage/CloudDome/CloudDome.h"
#include"../../Actor/Stage/Ruins/Ruins.h"
#include"../../Actor/Camera/CameraManager.h"
#include"../../Actor/Charactor/Enemy/TestEnemy/TestEnemy.h"
#include"../../Actor/Charactor/Enemy/Boss/TestBoss/TestBoss.h"

TestFactory::TestFactory(CameraManager* cameraManager)
{
	cameraManager_ = cameraManager;
}

TestFactory::~TestFactory(void)
{
}

std::vector<std::unique_ptr<ActorBase>> TestFactory::Create(void)
{
	std::vector<std::unique_ptr<ActorBase>>actors;
	actors.push_back(std::make_unique<Floor>());
	actors.push_back(std::make_unique<Ruins>());
	actors.push_back(std::make_unique<SkyDome>());
	actors.push_back(std::make_unique<CloudDome>());
	actors.push_back(std::make_unique<SwordsMan>(cameraManager_));
	//actors.push_back(std::make_unique<TestEnemy>());
	actors.push_back(std::make_unique<TestBoss>());
	return actors;
}
