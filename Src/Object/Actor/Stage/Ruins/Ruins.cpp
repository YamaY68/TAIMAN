#include "Ruins.h"
#include"../../../../Manager/Resource/ResourceManager.h"

Ruins::Ruins(void)
{
}

void Ruins::SubLoad(void)
{
	transform_.modelId = ResourceManager::GetInstance().LoadModelDuplicate(SRC::RUINS);
}

void Ruins::SubInit(void)
{
	// モデルの 1 がゲームの 100 で作ってあるので、拡大なし・中心に置く
	transform_.scl = VGet(1.0f, 1.0f, 1.0f);
	transform_.pos = VGet(0.0f, 0.0f, 0.0f);
	transform_.Update();
}

void Ruins::SubUpdate(void)
{
}

void Ruins::SubDraw(void)
{
}

void Ruins::SubRelease(void)
{
}
