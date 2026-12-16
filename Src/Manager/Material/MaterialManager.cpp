#include "MaterialManager.h"

MaterialManager* MaterialManager::instance_ = nullptr;

namespace
{
	// GBufferPS / UnlitPS の cbMaterial と同じ並び（16バイト）
	struct ColorParams
	{
		sk::Float4 color;
	};

	// 種類ごとの設定（並びは MATERIAL と同じ順）
	struct MaterialDef
	{
		const char* vs;
		const char* ps;
		sk::RenderPass pass;
		sk::Float4 color;
		bool castShadow;
	};
	const MaterialDef TABLE[(int)MATERIAL::MAX] =
	{
		{ "StdModelVS", "GBufferPS.cso", sk::RenderPass::Opaque, { 1.0f, 1.0f, 1.0f, 1.0f }, true  },	// STANDARD
		{ "StdModelVS", "GBufferPS.cso", sk::RenderPass::Opaque, { 1.0f, 1.0f, 1.0f, 1.0f }, false },	// STAGE
		{ "StdModelVS", "UnlitPS.cso",   sk::RenderPass::Opaque, { 1.0f, 1.0f, 1.0f, 1.0f }, false },	// SKYDOME
		{ "StdModelVS", "GBufferPS.cso", sk::RenderPass::Opaque, { 1.4f, 1.4f, 1.4f, 1.0f }, true  },	// PLAYER（明るさはここの 1.4 で調整）
	};
}

void MaterialManager::CreateInstance(sk::Renderer& renderer)
{
	if (instance_ == nullptr) instance_ = new MaterialManager(renderer);
}

MaterialManager& MaterialManager::GetInstance(void)
{
	return *instance_;
}

void MaterialManager::DeleteInstance(void)
{
	delete instance_;
	instance_ = nullptr;
}

MaterialManager::MaterialManager(sk::Renderer& renderer)
{
	// 全種類をここで作る（ロード中の非同期読み込みでシェーダーを読まないように）
	for (int i = 0; i < (int)MATERIAL::MAX; i++)
	{
		const MaterialDef& d = TABLE[i];
		sk::Material& m = renderer.CreateMaterial(d.vs, d.ps, d.pass);
		m.SetPSParams(ColorParams{ d.color });
		m.SetCastShadow(d.castShadow);
		materials_[i] = &m;
	}
}

const sk::Material& MaterialManager::Get(MATERIAL type) const
{
	return *materials_[(int)type];
}
