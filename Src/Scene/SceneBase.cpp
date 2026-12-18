#include "SceneBase.h"
#include"../Manager/Resource/ResourceManager.h"
#include"../Manager/Scene/SceneManager.h"
#include"../Manager/Input/KeyManager.h"
#include"../Application.h"
#include"../Manager/Sound/SoundManager.h"

SceneBase::SceneBase(void)
	: resMng_(ResourceManager::GetInstance())
	, sceneMng_(SceneManager::GetInstance())
{
}


void SceneBase::Load(void)
{
	SubLoad();
}

void SceneBase::Init(void)
{
	SubInit();
	InitUI();
	InitSE();
}

void SceneBase::Update(void)
{
	if (SceneManager::GetInstance().GetSceneID() != SCENE_ID::PAUSE){
		if (KeyManager::GetInstance().GetInfo(KEY_TYPE::PAUSE).down){
			SoundManager::PlaySE(SE::UI_PAUSE);
			SceneManager::GetInstance().PushScene(SCENE_ID::PAUSE);
			return;
		}
	}
 	SubUpdate();
}

void SceneBase::DrawUI(void)
{
	SubDraw();
#ifdef _DEBUG
	if(isDebugDraw_){
		DebugDraw();
	}
#endif
}

void SceneBase::Release(void)
{
	SubRelease();
}