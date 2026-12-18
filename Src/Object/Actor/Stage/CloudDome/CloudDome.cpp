#include "CloudDome.h"
#include"../../../../Manager/Resource/ResourceManager.h"
#include"../../../../Manager/Scene/SceneManager.h"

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
	windX_ += WIND_X;
	windZ_ += WIND_Z;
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
	// g_instance.xy：雲を風でずらす量（CloudPS）
	SceneManager::GetInstance().GetRenderer().Submit(transform_.modelId, *material_, { windX_, windZ_, 0.0f, 0.0f });
}
