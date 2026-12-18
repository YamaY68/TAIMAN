#include "CloudDome.h"
#include"../../../../Manager/Resource/ResourceManager.h"
#include"../../../../Manager/Scene/SceneManager.h"
#include<cmath>
#include<DxLib.h>

CloudDome::CloudDome(void)
{
}

void CloudDome::SubLoad(void)
{
	// 空と同じドームのモデルを、少し小さくして使う
	transform_.modelId = ResourceManager::GetInstance().LoadModelDuplicate(SRC::SKYDOME);
	transform_.scl = VGet(SCALE, SCALE, SCALE);
}

void CloudDome::SubInit(void)
{
}

void CloudDome::SubUpdate(void)
{
	rot_ = std::fmod(rot_ + ROT_SPEED * DX_PI_F / 180.0f, DX_TWO_PI_F);
	transform_.Update();
}

void CloudDome::SubDraw(void)
{
}

void CloudDome::SubRelease(void)
{
}

void CloudDome::Draw3D(void)
{
	if (transform_.modelId == -1 || material_ == nullptr) return;
	// g_instance.z：雲を回す角度（CloudPS）
	SceneManager::GetInstance().GetRenderer().Submit(transform_.modelId, *material_, { 0.0f, 0.0f, rot_, 0.0f });
}
