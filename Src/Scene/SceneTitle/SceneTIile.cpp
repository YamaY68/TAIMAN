#include "SceneTIile.h"
#include"../../Manager/Input/KeyManager.h"
#include"../../Manager/Scene/SceneManager.h"
SceneTitle::SceneTitle(void)
{
}

SceneTitle::~SceneTitle(void)
{
}

void SceneTitle::SubLoad(void)
{
}

void SceneTitle::SubInit(void)
{
}

void SceneTitle::SubUpdate(void)
{
	if (KeyManager::GetInstance().GetInfo(KEY_TYPE::SPACE).down)
	{
		SceneManager::GetInstance().ChangeScene(SCENE_ID::SELECT);
		return;
	}
}

void SceneTitle::SubDraw(void)
{
#ifdef _DEBUG
	DrawString(0, 0, "title", 0xffffff);
#endif
}

void SceneTitle::SubRelease(void)
{
}
