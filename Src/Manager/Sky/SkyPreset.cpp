#include "SkyPreset.h"

namespace
{
	// 並びは SKY_TYPE と同じ順
	const SkyPreset TABLE[(int)SKY_TYPE::MAX] =
	{
		// ---- DAY（青空） ----
		{
			{
				{ { 0.85f, 0.90f, 0.95f, 0.0f },	// 地平線：白っぽい水色
				  { 0.70f, 0.82f, 0.95f, 0.0f },
				  { 0.50f, 0.70f, 0.95f, 0.0f },
				  { 0.35f, 0.58f, 0.92f, 0.0f },
				  { 0.20f, 0.42f, 0.85f, 0.0f } },	// 天頂：青
				{ 0.60f, 0.65f, 0.70f, 0.0f },		// 下
				{ 1.30f, 1.25f, 1.10f, 0.025f },	// 太陽
				{ 1.00f, 0.90f, 0.70f, 0.35f },		// 周りの光（昼は弱め）
				{ 0.70f, 0.74f, 0.82f, 0.8f },		// 雲（影側）、縁の光
				{ 1.00f, 1.00f, 1.00f, 0.85f },		// 雲（日向）、不透明度
				{ 0.60f, 0.0f, 1.0f, 0.0f },		// 太陽の高さ、星、雲の量
			},
			{ 0.62f, 0.70f, 0.80f },	// 霧
			{ 1.20f, 1.15f, 1.05f },	// 光
			{ 0.50f, 0.55f, 0.60f },	// 環境光
			300.0f, 2500.0f, 0.4f,		// フォグ：遠くだけ薄く
			150.0f, 0.3f,				// 床の霧も薄く
			0.0f,						// もやは出さない
		},
		// ---- DUSK（夕方。今までの値） ----
		{
			{
				{ { 1.00f, 0.55f, 0.32f, 0.0f },	// 地平線：オレンジ
				  { 0.98f, 0.42f, 0.42f, 0.0f },	// ピンク
				  { 0.80f, 0.30f, 0.52f, 0.0f },	// マゼンタ
				  { 0.45f, 0.22f, 0.50f, 0.0f },	// 紫
				  { 0.10f, 0.08f, 0.24f, 0.0f } },	// 天頂：紺
				{ 0.35f, 0.18f, 0.30f, 0.0f },
				{ 1.20f, 1.10f, 0.90f, 0.025f },
				{ 1.00f, 0.65f, 0.35f, 1.0f },
				{ 0.28f, 0.14f, 0.30f, 2.5f },
				{ 1.00f, 0.62f, 0.50f, 0.9f },
				{ 0.10f, 0.0f, 1.0f, 0.0f },
			},
			{ 0.30f, 0.15f, 0.25f },
			{ 1.25f, 0.95f, 0.80f },
			{ 0.45f, 0.38f, 0.50f },
			100.0f, 1200.0f, 0.9f,		// フォグ（今までの値）
			150.0f, 0.75f,
			35.0f,						// もや
		},
		// ---- NIGHT（夜。月と星） ----
		{
			{
				{ { 0.10f, 0.12f, 0.22f, 0.0f },	// 地平線：少し明るい紺
				  { 0.07f, 0.09f, 0.20f, 0.0f },
				  { 0.05f, 0.07f, 0.17f, 0.0f },
				  { 0.03f, 0.05f, 0.13f, 0.0f },
				  { 0.01f, 0.02f, 0.07f, 0.0f } },	// 天頂：ほぼ黒
				{ 0.05f, 0.06f, 0.10f, 0.0f },
				{ 0.90f, 0.95f, 1.10f, 0.015f },	// 月（青白く小さい）
				{ 0.35f, 0.45f, 0.70f, 0.5f },
				{ 0.05f, 0.06f, 0.10f, 1.5f },
				{ 0.35f, 0.40f, 0.55f, 0.8f },
				{ 0.35f, 1.0f, 0.8f, 0.0f },		// 月は少し高め、星あり、雲は少なめ
			},
			{ 0.12f, 0.16f, 0.28f },	// 霧（月明かりの青）
			{ 0.45f, 0.55f, 0.80f },	// 月の光
			{ 0.30f, 0.33f, 0.45f },	// キャラが暗くなりすぎないように
			50.0f, 700.0f, 0.95f,		// フォグ：近くから濃く
			250.0f, 0.9f,				// 床の霧：腰の高さまで
			35.0f,						// もや
		},
	};

	float Lerp1(float a, float b, float t)
	{
		return a + (b - a) * t;
	}

	sk::Float3 Lerp3(const sk::Float3& a, const sk::Float3& b, float t)
	{
		return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t };
	}

	sk::Float4 Lerp4(const sk::Float4& a, const sk::Float4& b, float t)
	{
		return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t };
	}
}

const SkyPreset& GetSkyPreset(SKY_TYPE type)
{
	int i = (int)type;
	if (i < 0 || i >= (int)SKY_TYPE::MAX) i = (int)SKY_TYPE::DUSK;
	return TABLE[i];
}

SkyPreset LerpSkyPreset(const SkyPreset& a, const SkyPreset& b, float t)
{
	SkyPreset r;
	for (int i = 0; i < 5; i++) r.shader.sky[i] = Lerp4(a.shader.sky[i], b.shader.sky[i], t);
	r.shader.below = Lerp4(a.shader.below, b.shader.below, t);
	r.shader.sunDisk = Lerp4(a.shader.sunDisk, b.shader.sunDisk, t);
	r.shader.sunGlow = Lerp4(a.shader.sunGlow, b.shader.sunGlow, t);
	r.shader.cloudDark = Lerp4(a.shader.cloudDark, b.shader.cloudDark, t);
	r.shader.cloudLit = Lerp4(a.shader.cloudLit, b.shader.cloudLit, t);
	r.shader.misc = Lerp4(a.shader.misc, b.shader.misc, t);
	r.fog = Lerp3(a.fog, b.fog, t);
	r.light = Lerp3(a.light, b.light, t);
	r.ambient = Lerp3(a.ambient, b.ambient, t);
	r.fogStart = Lerp1(a.fogStart, b.fogStart, t);
	r.fogEnd = Lerp1(a.fogEnd, b.fogEnd, t);
	r.fogMax = Lerp1(a.fogMax, b.fogMax, t);
	r.fogHeightTop = Lerp1(a.fogHeightTop, b.fogHeightTop, t);
	r.fogHeightAmount = Lerp1(a.fogHeightAmount, b.fogHeightAmount, t);
	r.miasmaPerSec = Lerp1(a.miasmaPerSec, b.miasmaPerSec, t);
	return r;
}
