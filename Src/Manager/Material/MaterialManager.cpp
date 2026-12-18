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
		bool receiveFog;	// フォグを受けるか（キャラは受けない。空間だけにかける）
	};
	const MaterialDef TABLE[(int)MATERIAL::MAX] =
	{
		{ "StdModelVS", "GBufferPS.cso", sk::RenderPass::Opaque, { 1.0f, 1.0f, 1.0f, 1.0f }, true,  false },	// STANDARD
		{ "StdModelVS", "StageDebugPS.cso", sk::RenderPass::Opaque, { 1.0f, 1.0f, 1.0f, 1.0f }, false, true  },	// STAGE（一時的：法線マップの確認用。戻すときは GBufferPS.cso）
		{ "StdModelVS", "UnlitPS.cso",   sk::RenderPass::Opaque, { 0.3f, 0.08f, 0.08f, 1.0f }, false, true  },	// SKYDOME（フォグに合わせて暗い赤）
		{ "StdModelVS", "GBufferPS.cso", sk::RenderPass::Opaque, { 1.4f, 1.4f, 1.4f, 1.0f }, true,  false },	// PLAYER（明るさはここの 1.4 で調整）
		{ "StdModelVS", "SwordGlowPS.cso", sk::RenderPass::Opaque, { 1.4f, 1.4f, 1.4f, 1.0f }, true,  false },	// PLAYER_SWORD（PLAYER と同じ色。光る量は Submit で渡す）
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
	// フォグを受けない質感（光沢などは標準と同じ）
	sk::Surface noFog;
	noFog.fog = 0.0f;
	int noFogId = renderer.AddSurface(noFog);

	// 全種類をここで作る（ロード中の非同期読み込みでシェーダーを読まないように）
	for (int i = 0; i < (int)MATERIAL::MAX; i++)
	{
		const MaterialDef& d = TABLE[i];
		sk::Material& m = renderer.CreateMaterial(d.vs, d.ps, d.pass);
		m.SetPSParams(ColorParams{ d.color });
		m.SetCastShadow(d.castShadow);
		if (!d.receiveFog) m.SetSurfaceId(noFogId);
		materials_[i] = &m;
	}
}

const sk::Material& MaterialManager::Get(MATERIAL type) const
{
	return *materials_[(int)type];
}
