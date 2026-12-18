#include "SkyEventHandler.h"
#include<algorithm>
#include"../EventManager.h"
#include"../Events.h"
#include"../../Material/MaterialManager.h"
#include"../../Scene/SceneManager.h"
#include"../../Effect/EffectManager.h"

void SkyEventHandler::Init(GameContext* context)
{
	current_ = GetSkyPreset(START_SKY);
	to_ = current_;
	timer_ = 0.0f;
	duration_ = 0.0f;
	Apply(current_);

	EventManager::GetInstance().Subscribe<SkyChangeEvent>(this, [this](const SkyChangeEvent& e) {
		Change(e.type_, e.sec_);
		});
}

void SkyEventHandler::Update(void)
{
	if (duration_ <= 0.0f) return;

	// 時間はスローの影響を受けない（実時間）
	timer_ += SceneManager::GetInstance().GetDeltaTime();
	float t = (std::min)(timer_ / duration_, 1.0f);
	t = t * t * (3.0f - 2.0f * t);		// 始めと終わりをゆっくり
	current_ = LerpSkyPreset(from_, to_, t);
	Apply(current_);

	if (timer_ >= duration_) duration_ = 0.0f;
}

void SkyEventHandler::Release(void)
{
	EventManager::GetInstance().Unsubscribe(this);
}

void SkyEventHandler::Change(SKY_TYPE type, float sec)
{
	from_ = current_;		// 移っている途中でも、今の色から始める
	to_ = GetSkyPreset(type);
	timer_ = 0.0f;
	duration_ = sec;
	if (sec <= 0.0f)
	{
		current_ = to_;
		duration_ = 0.0f;
		Apply(current_);
	}
}

void SkyEventHandler::Apply(const SkyPreset& p)
{
	// 空と雲は1つずつしかないので、共有マテリアルを直接書き換える（MaterialManager の例外）
	MaterialManager& mm = MaterialManager::GetInstance();
	mm.GetEditable(MATERIAL::SKYDOME).SetPSParams(p.shader);
	mm.GetEditable(MATERIAL::CLOUD).SetPSParams(p.shader);

	sk::Renderer& r = SceneManager::GetInstance().GetRenderer();
	r.Fog().color = p.fog;
	r.Light().color = p.light;
	r.Light().ambient = p.ambient;

	// フォグの濃さと、床から湧くもやの量も空に合わせる
	sk::FogSettings& fog = r.Fog();
	fog.start = p.fogStart;
	fog.end = p.fogEnd;
	fog.maxAmount = p.fogMax;
	fog.heightTop = p.fogHeightTop;
	fog.heightAmount = p.fogHeightAmount;
	EffectManager::GetInstance().SetAmbientRate(p.miasmaPerSec);
}
