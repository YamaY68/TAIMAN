#include "SceneSelect.h"
#include<DxLib.h>
#include"../../Manager/Input/KeyManager.h"
#include"../../Manager/Scene/SceneManager.h"
#include"../../Application.h"
#include"../../Common/GameFont.h"
#include<algorithm>
#include<cmath>

namespace
{
	// 並びは DIFFICULTY と同じ順
	struct DifficultyItem
	{
		const char* label;
	};
	const DifficultyItem ITEMS[(int)DIFFICULTY::MAX] =
	{
		{ "かんたん" },
		{ "ふつう" },
		{ "むずかしい" },
	};

	// 並びは DIFFICULTY と同じ順（かんたん＝昼、ふつう＝夕方、むずかしい＝夜）
	constexpr SKY_TYPE SKY_OF[(int)DIFFICULTY::MAX] = { SKY_TYPE::DAY, SKY_TYPE::DUSK, SKY_TYPE::NIGHT };

	constexpr float SKY_CHANGE_SEC = 0.4f;	// 空が切り替わるまでの秒数
	constexpr float SUN_X = 0.82f;			// 太陽（月）の横位置（画面に対する割合）
	// 太陽（月）の高さ（画面の上からの割合）。並びは SKY_TYPE と同じ順で、昼→夕方→夜と下がる
	constexpr float SUN_Y[(int)SKY_TYPE::MAX] = { 0.25f, 0.45f, 0.65f };
	constexpr float SUN_SIZE = 2400.0f;		// 円の大きさ（sunDisk.w）をピクセルにする倍率
	constexpr int GLOW_RING = 24;			// 周りの光を重ねる数
	constexpr float GLOW_SIZE = 4.0f; 		// 周りの光の広がり（円の半径に対する倍率）
	constexpr float STAR_AREA = 0.7f;		// 星を置く範囲（画面の上から）
	constexpr int TEXT_OFFSET_Y = 100;		// 文字をまとめて画面中央から下げる量（ピクセル）

	int ToByte(float v)
	{
		return (int)((std::min)((std::max)(v, 0.0f), 1.0f) * 255.0f);
	}

	// 最初と最後をゆっくりにする（0～1）
	float Smooth(float t)
	{
		return t * t * (3.0f - 2.0f * t);
	}

	COLOR_U8 ToColor(const sk::Float4& c, float a = 1.0f)
	{
		return GetColorU8(ToByte(c.x), ToByte(c.y), ToByte(c.z), ToByte(a));
	}
}

SceneSelect::SceneSelect(void)
{
}

SceneSelect::~SceneSelect(void)
{
}

void SceneSelect::SubLoad(void)
{
}

void SceneSelect::SubInit(void)
{
	// 前に選んだ難易度から始める
	selectedIndex_ = (int)GameSettings::GetDifficulty();

	// 最初は切り替えなしでその空から
	skyTo_ = SKY_OF[selectedIndex_];
	skyFrom_ = GetSkyPreset(skyTo_);
	sunYFrom_ = SUN_Y[(int)skyTo_];
	skyBlend_ = 1.0f;
	time_ = 0.0f;

	for (int i = 0; i < STAR_NUM; i++)
	{
		starX_[i] = (float)GetRand(1000) / 1000.0f;
		starY_[i] = (float)GetRand(1000) / 1000.0f * STAR_AREA;
	}
}

void SceneSelect::SubUpdate(void)
{
	using KEY_TYPE = KEY::KEY_TYPE;
	KEY& key = KEY::GetInstance();
	const int n = (int)DIFFICULTY::MAX;

	if (key.GetInfo(KEY_TYPE::UP).down)   selectedIndex_ = (selectedIndex_ + n - 1) % n;
	if (key.GetInfo(KEY_TYPE::DOWN).down) selectedIndex_ = (selectedIndex_ + 1) % n;

	// 選んでいる難易度の空へ切り替える（途中で変えても今の色からつなぐ）
	const float dt = SceneManager::GetInstance().GetDeltaTime();
	time_ += dt;
	if (SKY_OF[selectedIndex_] != skyTo_)
	{
		const float t = Smooth(skyBlend_);		// 今見えている所から始める
		skyFrom_ = LerpSkyPreset(skyFrom_, GetSkyPreset(skyTo_), t);
		sunYFrom_ += (SUN_Y[(int)skyTo_] - sunYFrom_) * t;
		skyTo_ = SKY_OF[selectedIndex_];
		skyBlend_ = 0.0f;
	}
	skyBlend_ = (std::min)(skyBlend_ + dt / SKY_CHANGE_SEC, 1.0f);

	if (key.GetInfo(KEY_TYPE::ENTER).down || key.GetInfo(KEY_TYPE::SPACE).down)
	{
		GameSettings::SetDifficulty((DIFFICULTY)selectedIndex_);
		SceneManager::GetInstance().ChangeScene(SCENE_ID::GAME);
	}
}

void SceneSelect::SubDraw(void)
{
	constexpr int ITEM_HEIGHT = 80;
	constexpr int INDENT = 60;		// 矢印（LARGE）が入る幅
	constexpr unsigned int ITEM_COLOR = 0xffffff;
	constexpr unsigned int SELECTED_COLOR = 0xff6600;
	constexpr unsigned int INDICATOR_COLOR = 0xff0000;

	DrawSky();

	const int n = (int)DIFFICULTY::MAX;
	const int left = Application::SCREEN_WIDTH / 2 - 100;
	int y = Application::SCREEN_HEIGHT / 2 - (n * ITEM_HEIGHT) / 2 + TEXT_OFFSET_Y;

	GameFont::Draw(left, y - ITEM_HEIGHT, "難易度を選んでください", ITEM_COLOR, FONT_SIZE::MEDIUM);

	for (int i = 0; i < n; i++)
	{
		int x = left;
		unsigned int color = ITEM_COLOR;
		if (i == selectedIndex_)
		{
			GameFont::Draw(x - INDENT, y, "→", INDICATOR_COLOR, FONT_SIZE::LARGE);
			x += INDENT;
			color = SELECTED_COLOR;
		}
		GameFont::Draw(x, y, ITEMS[i].label, color, FONT_SIZE::LARGE);
		y += ITEM_HEIGHT;
	}
}

void SceneSelect::DrawSky(void)
{
	const float sw = (float)Application::SCREEN_WIDTH;
	const float sh = (float)Application::SCREEN_HEIGHT;

	// なめらかに混ぜる（最初と最後をゆっくり）
	const float t = Smooth(skyBlend_);
	const SkyShaderParams sky = LerpSkyPreset(skyFrom_, GetSkyPreset(skyTo_), t).shader;

	// ---- 空のグラデーション（下＝地平線 → 上＝天頂の5色） ----
	constexpr int BANDS = 4;
	VERTEX2D v[BANDS * 6];
	for (int i = 0; i < BANDS; i++)
	{
		const float yBottom = sh * (1.0f - (float)i / BANDS);
		const float yTop = sh * (1.0f - (float)(i + 1) / BANDS);
		const COLOR_U8 cBottom = ToColor(sky.sky[i]);
		const COLOR_U8 cTop = ToColor(sky.sky[i + 1]);
		const float pos[6][2] = { { 0, yTop }, { sw, yTop }, { 0, yBottom }, { sw, yTop }, { sw, yBottom }, { 0, yBottom } };
		for (int k = 0; k < 6; k++)
		{
			VERTEX2D& p = v[i * 6 + k];
			p.pos = VGet(pos[k][0], pos[k][1], 0.0f);
			p.rhw = 1.0f;
			p.dif = (pos[k][1] == yTop) ? cTop : cBottom;
			p.u = 0.0f;
			p.v = 0.0f;
		}
	}
	DrawPrimitive2D(v, BANDS * 6, DX_PRIMTYPE_TRIANGLELIST, DX_NONE_GRAPH, FALSE);

	int prevBlend, prevParam;
	GetDrawBlendMode(&prevBlend, &prevParam);

	// ---- 星（夜だけ。ゆっくりまたたく） ----
	const float starAmount = sky.misc.y;
	if (starAmount > 0.01f)
	{
		for (int i = 0; i < STAR_NUM; i++)
		{
			const float twinkle = 0.6f + 0.4f * std::sin(time_ * 2.0f + i * 1.7f);
			SetDrawBlendMode(DX_BLENDMODE_ADD, ToByte(starAmount * twinkle));
			DrawCircleAA(starX_[i] * sw, starY_[i] * sh, (i % 5 == 0) ? 1.6f : 1.0f, 8, 0xffffff, TRUE);
		}
	}

	// ---- 太陽（月）：高さは難易度ごとの SUN_Y へなめらかに動かす ----
	const float sunX = sw * SUN_X;
	const float sunY = sh * (sunYFrom_ + (SUN_Y[(int)skyTo_] - sunYFrom_) * t);
	const float radius = sky.sunDisk.w * SUN_SIZE;

	// 周りの光（大きい円から薄く重ねる）
	const unsigned int glowColor = GetColor(ToByte(sky.sunGlow.x), ToByte(sky.sunGlow.y), ToByte(sky.sunGlow.z));
	for (int i = GLOW_RING; i >= 1; i--)
	{
		const float r = radius * (1.0f + GLOW_SIZE * (float)i / GLOW_RING);
		SetDrawBlendMode(DX_BLENDMODE_ADD, ToByte(sky.sunGlow.w * 0.03f));
		DrawCircleAA(sunX, sunY, r, 48, glowColor, TRUE);
	}

	// 円
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	DrawCircleAA(sunX, sunY, radius, 48,
		GetColor(ToByte(sky.sunDisk.x), ToByte(sky.sunDisk.y), ToByte(sky.sunDisk.z)), TRUE);

	SetDrawBlendMode(prevBlend, prevParam);
}

void SceneSelect::SubRelease(void)
{
}
