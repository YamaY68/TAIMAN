#include "SceneSelect.h"
#include<DxLib.h>
#include"../../Manager/Input/KeyManager.h"
#include"../../Manager/Scene/SceneManager.h"
#include"../../Application.h"
#include"../../Common/GameFont.h"
#include"../../Manager/Sound/SoundManager.h"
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
	// ---- 富士山と湖（ピクセル） ----
	constexpr float MT_BASE_Y = 640.0f;		// 裾野の高さ
	constexpr float MT_HEIGHT = 150.0f;		// 裾野から山頂まで（山頂は約490px）
	constexpr float MT_HALF_W = 330.0f;		// 山の横幅の半分
	constexpr float MT_OFFSET_X = -200.0f;	// 山頂を太陽（月）から左にずらす量（太陽が山の右側に来る）
	constexpr float MT_TOP_FLAT = 0.05f;	// 山頂の平らな所（横幅に対する割合）
	constexpr float MT_CURVE = 1.7f;		// 裾野の反り（大きいほど裾が広がる）
	constexpr int MT_SEG = 24;				// 山の線を分ける数（左右あわせて）
	constexpr float SNOW_RATE = 0.3f; 		// 雪のある所（山頂からの高さの割合）
	constexpr float SNOW_JAG = 6.0f;		// 雪の下の端のギザギザ

	// ---- 雲海（奥 → 手前の3段） ----
	struct CloudLayer
	{
		float topY;		// もこもこの上の端（ピクセル）
		float radius;	// かたまりの半径
		float speed;	// 横に流れる速さ（ピクセル/秒）
		float light;	// 明るさ（0：cloudDark ～ 1：cloudLit）
	};
	constexpr int CLOUD_LAYERS = 3;
	constexpr CloudLayer CLOUD[CLOUD_LAYERS] =
	{
		{ 590.0f, 40.0f,  6.0f, 0.45f },	// 奥
		{ 615.0f, 50.0f, 10.0f, 0.65f },	// 中
		{ 645.0f, 60.0f, 14.0f, 0.85f },	// 手前
	};
	constexpr float CLOUD_STEP = 1.3f;		// かたまりの間隔（半径に対する倍率）
	constexpr float CLOUD_JITTER = 0.4f;	// かたまりを下にずらす量のばらつき（半径に対する倍率）

	constexpr int TEXT_OFFSET_Y = 50;		// 文字をまとめて画面中央から下げる量（ピクセル）

	// ---- 選択欄の下に敷く薄いグレーの板 ----
	constexpr int PANEL_PAD_X = 80;			// 文字の左端からの余白（矢印の分を含む）
	constexpr int PANEL_W = 420;			// 板の最小の横幅（文字が長ければ広げる）
	constexpr int PANEL_PAD_R = 40;			// 一番長い文字の右端からの余白
	constexpr int PANEL_PAD_Y = 24;			// 上下の余白
	constexpr int PANEL_ALPHA = 110;		// 板の濃さ（0～255）
	constexpr unsigned int PANEL_COLOR = 0xb4b4b4;
	constexpr int PANEL_ITEM_H = 48;		// 一番下の項目の文字の高さ（FONT_SIZE::LARGE）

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

	unsigned int ToColorInt(const sk::Float4& c)
	{
		return GetColor(ToByte(c.x), ToByte(c.y), ToByte(c.z));
	}

	// 0～1 の決まった乱数（同じ i, j なら毎回同じ値）
	float Hash01(int i, int j)
	{
		const float v = std::sin(i * 12.9898f + j * 78.233f) * 43758.5453f;
		return v - std::floor(v);
	}

	sk::Float4 Scale(const sk::Float4& c, float s)
	{
		return { c.x * s, c.y * s, c.z * s, c.w };
	}

	sk::Float4 Mix(const sk::Float4& a, const sk::Float4& b, float t)
	{
		return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t };
	}

	// 縦に色が変わる四角（上の2点と下の2点）を三角形2つで足す
	void AddQuad(VERTEX2D* v, int& n, float xl, float yl, float xr, float yr, float xlB, float ylB, float xrB, float yrB,
		COLOR_U8 top, COLOR_U8 bottom)
	{
		const float p[6][2] = { { xl, yl }, { xr, yr }, { xlB, ylB }, { xr, yr }, { xrB, yrB }, { xlB, ylB } };
		const bool isTop[6] = { true, true, false, true, false, false };
		for (int k = 0; k < 6; k++)
		{
			VERTEX2D& q = v[n++];
			q.pos = VGet(p[k][0], p[k][1], 0.0f);
			q.rhw = 1.0f;
			q.dif = isTop[k] ? top : bottom;
			q.u = 0.0f;
			q.v = 0.0f;
		}
	}

	// 富士山の山の線の高さ（u：-1 左の裾 ～ 0 山頂 ～ 1 右の裾）
	float MountainY(float u)
	{
		const float a = (std::max)(std::fabs(u) - MT_TOP_FLAT, 0.0f) / (1.0f - MT_TOP_FLAT);
		return MT_BASE_Y - MT_HEIGHT * std::pow(1.0f - a, MT_CURVE);
	}

	// 雪の下の端（ギザギザ）
	float SnowY(float u)
	{
		return MT_BASE_Y - MT_HEIGHT * (1.0f - SNOW_RATE) + SNOW_JAG * std::sin(u * 37.0f) * std::sin(u * 11.0f + 1.3f);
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
	SoundManager::PlayBGM(BGM::SELECT);
}

void SceneSelect::SubUpdate(void)
{
	using KEY_TYPE = KEY::KEY_TYPE;
	KEY& key = KEY::GetInstance();
	const int n = (int)DIFFICULTY::MAX;

	if (key.GetInfo(KEY_TYPE::UP).down)   { selectedIndex_ = (selectedIndex_ + n - 1) % n; SoundManager::PlaySE(SE::UI_CURSOR); }
	if (key.GetInfo(KEY_TYPE::DOWN).down) { selectedIndex_ = (selectedIndex_ + 1) % n; SoundManager::PlaySE(SE::UI_CURSOR); }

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
		SoundManager::PlaySE(SE::UI_DECIDE);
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

	// 選択欄の下に薄いグレーの板を敷く（見出しから最後の項目まで）
	{
		const float px = (float)(left - PANEL_PAD_X);
		const float py = (float)(y - ITEM_HEIGHT - PANEL_PAD_Y);
		const float bottom = (float)(y + (n - 1) * ITEM_HEIGHT + PANEL_ITEM_H + PANEL_PAD_Y);
		// 横幅は見出しと項目（選択中は矢印の分ずれる）の長い方に合わせる
		int textRight = left + GameFont::GetWidth("難易度を選んでください", FONT_SIZE::MEDIUM);
		for (int i = 0; i < n; i++)
		{
			const int r = left + INDENT + GameFont::GetWidth(ITEMS[i].label, FONT_SIZE::LARGE);
			if (r > textRight) textRight = r;
		}
		const float pw = (float)((textRight + PANEL_PAD_R) - (left - PANEL_PAD_X));
		const float panelW = pw > PANEL_W ? pw : (float)PANEL_W;
		int prevBlend, prevParam;
		GetDrawBlendMode(&prevBlend, &prevParam);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, PANEL_ALPHA);
		DrawRoundRectAA(px, py, px + panelW, bottom, 12.0f, 12.0f, 16, PANEL_COLOR, TRUE);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, PANEL_ALPHA + 60);
		DrawRoundRectAA(px, py, px + panelW, bottom, 12.0f, 12.0f, 16, 0xffffff, FALSE, 2.0f);
		SetDrawBlendMode(prevBlend, prevParam);
	}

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

	DrawScenery(sky, sunX);
}

void SceneSelect::DrawScenery(const SkyShaderParams& sky, float sunX)
{
	const float sw = (float)Application::SCREEN_WIDTH;
	const float sh = (float)Application::SCREEN_HEIGHT;

	// ---- 色（空の色から作るので、空と一緒に変わる） ----
	const sk::Float4& upper = sky.sky[3];						// 天頂寄りの色（昼：青、夕方：紫、夜：紺）
	const sk::Float4& horizon = sky.sky[0];
	const COLOR_U8 mtTop = ToColor(Scale(upper, 0.65f));		// 山（上）
	const COLOR_U8 mtBottom = ToColor(Scale(upper, 0.40f));		// 山（裾）
	const float light = 0.35f + 0.65f * (std::max)(horizon.x, (std::max)(horizon.y, horizon.z));
	const sk::Float4 snow = Scale(Mix({ 1.0f, 1.0f, 1.0f, 1.0f }, horizon, 0.3f), light);
	const COLOR_U8 snowTop = ToColor(snow);
	const COLOR_U8 snowBottom = ToColor(Scale(snow, 0.85f));

	constexpr int MAX_V = MT_SEG * 6 * 2;
	VERTEX2D v[MAX_V];
	int n = 0;

	// ---- 富士山と雪（太陽の真下ではなく少し左） ----
	const float mtX = sunX + MT_OFFSET_X;
	for (int i = 0; i < MT_SEG; i++)
	{
		const float u0 = -1.0f + 2.0f * (float)i / MT_SEG;
		const float u1 = -1.0f + 2.0f * (float)(i + 1) / MT_SEG;
		const float x0 = mtX + u0 * MT_HALF_W;
		const float x1 = mtX + u1 * MT_HALF_W;
		const float y0 = MountainY(u0);
		const float y1 = MountainY(u1);
		AddQuad(v, n, x0, y0, x1, y1, x0, MT_BASE_Y, x1, MT_BASE_Y, mtTop, mtBottom);

		// 雪：山の線から雪の下の端まで（山の線の方が下なら幅0）
		const float s0 = (std::max)(SnowY(u0), y0);
		const float s1 = (std::max)(SnowY(u1), y1);
		AddQuad(v, n, x0, y0, x1, y1, x0, s0, x1, s1, snowTop, snowBottom);
	}

	DrawPrimitive2D(v, n, DX_PRIMTYPE_TRIANGLELIST, DX_NONE_GRAPH, FALSE);

	// ---- 雲海（奥 → 手前。丸いかたまりを並べて上の端をもこもこにし、下は塗りつぶす） ----
	int prevBlend, prevParam;
	GetDrawBlendMode(&prevBlend, &prevParam);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	for (int layer = 0; layer < CLOUD_LAYERS; layer++)
	{
		const CloudLayer& c = CLOUD[layer];
		const unsigned int color = ToColorInt(Mix(sky.cloudDark, sky.cloudLit, c.light));
		const float step = c.radius * CLOUD_STEP;
		const int count = (int)(sw / step) + 3;
		const float loop = step * count;					// 並び1周の長さ
		const float scroll = std::fmod(time_ * c.speed, loop);

		for (int i = 0; i < count; i++)
		{
			// 右へ流し、1周したら左の外から戻す
			const float x = std::fmod(i * step + scroll, loop) - step;
			const float r = c.radius * (0.85f + 0.3f * Hash01(i, layer + 10));
			const float y = c.topY + c.radius + c.radius * CLOUD_JITTER * Hash01(i, layer);
			DrawCircleAA(x, y, r, 32, color, TRUE);
		}
		DrawBoxAA(0.0f, c.topY + c.radius, sw, sh, color, TRUE);
	}
	SetDrawBlendMode(prevBlend, prevParam);
}

void SceneSelect::SubRelease(void)
{
}
