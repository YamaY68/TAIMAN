#include "ButtonPrompt.h"
#include<cmath>
#include<DxLib.h>
#include"ButtonIcon.h"
#include"../../Common/GameFont.h"
#include"../../Manager/Input/KeyManager.h"
#include"../../Application.h"
namespace
{
	// ---- 位置（画面に対する割合。プレイヤーは画面の真ん中あたりに映るので、その右横） ----
	constexpr float POS_X_RATE = 0.63f;		// 横（0.5 が真ん中）
	constexpr float POS_Y_RATE = 0.55f;		// 縦（0.5 が真ん中）

	// ---- ボタン ----
	constexpr float RADIUS = 22.0f;			// ボタンの半径
	constexpr int FONT_SIZE_LABEL = 24;		// ボタンの文字の大きさ
	constexpr unsigned int NORMAL_COLOR = 0xffffff;	// ふだん（白）
	constexpr unsigned int PRESS_COLOR = 0x2a7fff;	// 押した瞬間（青）
	constexpr unsigned int NORMAL_TEXT = 0x202020;
	constexpr unsigned int PRESS_TEXT = 0xffffff;

	// ---- 押したとき ----
	constexpr int POP_FRAMES = 8;			// 大きくなってから戻るまで
	constexpr float POP_SCALE = 1.35f;		// 押した瞬間の大きさ
	constexpr int BLUE_FRAMES = 6;			// 青くなっている長さ
	constexpr int RING_FRAMES = 14;			// 輪が広がって消えるまで
	constexpr float RING_SPREAD = 3.0f;		// 輪が1フレームに広がる量（ピクセル）

	// ---- 押していないとき ----
	constexpr float IDLE_SCALE = 0.06f;		// 拡大縮小の幅
	constexpr float IDLE_SPEED = 0.2f;		// 拡大縮小の速さ

	// ---- 残り時間のゲージ ----
	constexpr float GAUGE_GAP = 8.0f;		// ボタンの縁からゲージまで
	constexpr float GAUGE_THICK = 4.0f;		// ゲージの太さ
	constexpr int GAUGE_SEG = 40;			// 1周を分ける数
	constexpr float GAUGE_LOW = 0.3f;		// これより少ないと赤くする
	constexpr unsigned int GAUGE_COLOR = 0xffffff;
	constexpr unsigned int GAUGE_LOW_COLOR = 0xff4040;

	constexpr float PI2 = 6.28318530718f;
	constexpr int DISABLED_ALPHA = 110;		// 押せないときの濃さ
}

ButtonPrompt::ButtonPrompt(bool isLight, const char* caption)
	: isLight_(isLight)
	, caption_(caption)
{
}

void ButtonPrompt::Reset(void)
{
	popFrame_ = 1000;
	for (int& age : ringAge_) age = 1000;
}

void ButtonPrompt::Draw(float remainRate, bool enabled, const char* caption)
{
	frame_++;

	// ---- 押したか（強のボタンは、弱を押してもブレイク攻撃などが出るので両方見る） ----
	auto& key = KeyManager::GetInstance();
	const bool push = key.GetInfo(KeyManager::KEY_TYPE::LIGHTATTACK).down
		|| (!isLight_ && key.GetInfo(KeyManager::KEY_TYPE::HEAVYATTACK).down);
	if (enabled && push)
	{
		popFrame_ = 0;
		ringAge_[nextRing_] = 0;
		nextRing_ = (nextRing_ + 1) % RING_NUM;
	}

	// ---- 画面の位置（真ん中の右。プレイヤーの横） ----
	const float x = Application::SCREEN_WIDTH * POS_X_RATE;
	const float y = Application::SCREEN_HEIGHT * POS_Y_RATE;

	// ---- 大きさ：押した直後はポンと大きく、それ以外はゆっくり拡大縮小 ----
	float scale = 1.0f + IDLE_SCALE * std::sin(frame_ * IDLE_SPEED);
	if (popFrame_ < POP_FRAMES)
	{
		const float t = 1.0f - (float)popFrame_ / POP_FRAMES;
		scale = 1.0f + (POP_SCALE - 1.0f) * t * t;
	}
	const bool pressed = popFrame_ < BLUE_FRAMES;

	{
		int prevBlend, prevParam;
		GetDrawBlendMode(&prevBlend, &prevParam);
		// 押せないときは全体を薄く（ゲージとボタンと一言）
		const int baseBlend = enabled ? DX_BLENDMODE_NOBLEND : DX_BLENDMODE_ALPHA;
		const int baseParam = enabled ? 0 : DISABLED_ALPHA;

		// ---- 広がる輪 ----
		for (int age : ringAge_)
		{
			if (age >= RING_FRAMES) continue;
			const float rate = (float)age / RING_FRAMES;
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, (int)(200 * (1.0f - rate)));
			DrawCircleAA(x, y, RADIUS + age * RING_SPREAD, 32, 0xffffff, FALSE, 3.0f);
		}

		// ---- 残り時間のゲージ（上から時計回りに減る） ----
		const float gaugeR = RADIUS * scale + GAUGE_GAP;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 90);
		DrawCircleAA(x, y, gaugeR, GAUGE_SEG, 0x000000, FALSE, GAUGE_THICK);
		SetDrawBlendMode(baseBlend, baseParam);
		const unsigned int gaugeColor = remainRate < GAUGE_LOW ? GAUGE_LOW_COLOR : GAUGE_COLOR;
		const int seg = (int)(GAUGE_SEG * remainRate + 0.5f);
		for (int i = 0; i < seg; i++)
		{
			const float a0 = PI2 * i / GAUGE_SEG - PI2 * 0.25f;
			const float a1 = PI2 * (i + 1) / GAUGE_SEG - PI2 * 0.25f;
			DrawLineAA(x + std::cos(a0) * gaugeR, y + std::sin(a0) * gaugeR,
				x + std::cos(a1) * gaugeR, y + std::sin(a1) * gaugeR, gaugeColor, GAUGE_THICK);
		}

		// ---- ボタン ----
		ButtonIcon::Draw(x, y, RADIUS * scale, isLight_,
			pressed ? PRESS_COLOR : NORMAL_COLOR, pressed ? PRESS_TEXT : NORMAL_TEXT, FONT_SIZE_LABEL);

		// ---- 一言（「連打!」など） ----
		GameFont::DrawCenter((int)x, (int)(y + gaugeR + 6.0f), caption ? caption : caption_, 0xffffff, FONT_SIZE::SMALL);

		SetDrawBlendMode(prevBlend, prevParam);
	}

	// ---- 時間を進める ----
	if (popFrame_ < 1000) popFrame_++;
	for (int& age : ringAge_)
	{
		if (age < 1000) age++;
	}
}
