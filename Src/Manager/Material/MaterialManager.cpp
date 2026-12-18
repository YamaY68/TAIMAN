#include "MaterialManager.h"
#include<DxLib.h>
#include"../Sky/SkyPreset.h"

MaterialManager* MaterialManager::instance_ = nullptr;

namespace
{
	// GBufferPS / UnlitPS の cbMaterial と同じ並び（16バイト）
	struct ColorParams
	{
		sk::Float4 color;
	};

	// ボスの刃のマスク（BossGlowPS の t6）
	constexpr const char* BOSS_GLOW_MASK = "Data/Model/Enemy/TestEnemy/BladeMask.png";
	constexpr int BOSS_GLOW_MASK_SLOT = 6;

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
		{ "StdModelVS", "StagePS.cso",   sk::RenderPass::Opaque, { 1.0f, 1.0f, 1.0f, 1.0f }, false, true  },	// STAGE（接線を画面上の変化から求める。床の mv1 は接線が 0 のため）
		{ "StdModelVS", "SkyPS.cso",     sk::RenderPass::Opaque, { 1.0f, 1.0f, 1.0f, 1.0f }, false, false },	// SKYDOME（空は霧を受けない。color は使わない）
		{ "StdModelVS", "GBufferPS.cso", sk::RenderPass::Opaque, { 1.4f, 1.4f, 1.4f, 1.0f }, true,  false },	// PLAYER（明るさはここの 1.4 で調整）
		{ "StdModelVS", "SwordGlowPS.cso", sk::RenderPass::Opaque, { 1.4f, 1.4f, 1.4f, 1.0f }, true,  false },	// PLAYER_SWORD（PLAYER と同じ色。光る量は Submit で渡す）
		{ "StdModelVS", "CloudPS.cso",   sk::RenderPass::Transparent, { 1.0f, 1.0f, 1.0f, 1.0f }, false, false },	// CLOUD（アルファで重ねる。color は使わない）
		{ "StdModelVS", "BossGlowPS.cso", sk::RenderPass::Opaque, { 1.0f, 1.0f, 1.0f, 1.0f }, true,  false },	// BOSS（STANDARD と同じ色。刃の光る量は Submit で渡す）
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
		if (d.pass == sk::RenderPass::Transparent) m.SetBlendMode(DX_BLENDMODE_ALPHA);
		if (!d.receiveFog) m.SetSurfaceId(noFogId);
		materials_[i] = &m;
	}

	// 空と雲は SkyPS / CloudPS 用の値（SkyEventHandler が来るまでの初期値。ゲーム以外の画面でもこれ）
	const SkyShaderParams& sky = GetSkyPreset(SKY_TYPE::DUSK).shader;
	materials_[(int)MATERIAL::SKYDOME]->SetPSParams(sky);
	materials_[(int)MATERIAL::CLOUD]->SetPSParams(sky);

	// ボスの刃のマスク（無ければ刃は光らないだけ。消さずにゲームの終わりまで持つ）
	int mask = LoadGraph(BOSS_GLOW_MASK);
	if (mask != -1) materials_[(int)MATERIAL::BOSS]->SetTexture(BOSS_GLOW_MASK_SLOT, mask);
}

const sk::Material& MaterialManager::Get(MATERIAL type) const
{
	return *materials_[(int)type];
}

sk::Material& MaterialManager::GetEditable(MATERIAL type)
{
	return *materials_[(int)type];
}
