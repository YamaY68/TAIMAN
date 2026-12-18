#include "RushPrompt.h"
#include<cmath>
#include"ButtonIcon.h"
#include"../../Common/GameFont.h"
#include"../../Manager/Input/KeyManager.h"

namespace
{
	// ---- 位置 ----
	constexpr float CHEST_HEIGHT = 120.0f;	// プレイヤーの足元から胸までの高さ（ワールド）
	constexpr float OFFSET_X = 70.0f;		// 胸の位置から右へ（ピクセル）
	constexpr float OFFSET_Y = -50.0f;		// 胸の位置から上へ（ピクセル）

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
}

void RushPrompt::Reset(void)
{
	popFrame_ = 1000;
	for (int& age : ringAge_) age = 1000;
}

void RushPrompt::Draw(const VECTOR& playerPos, float remainRate)
{
	frame_++;

	// ---- 押したか ----
	if (KeyManager::GetInstance().GetInfo(KeyManager::KEY_TYPE::LIGHTATTACK).down)
	{
		popFrame_ = 0;
		ringAge_[nextRing_] = 0;
		nextRing_ = (nextRing_ + 1) % RING_NUM;
	}

	// ---- 画面の位置（プレイヤーの胸の右上） ----
	const VECTOR screen = ConvWorldPosToScreenPos(VAdd(playerPos, VGet(0.0f, CHEST_HEIGHT, 0.0f)));
	const bool visible = screen.z > 0.0f && screen.z < 1.0f;	// カメラの後ろなら描かない
	const float x = screen.x + OFFSET_X;
	const float y = screen.y + OFFSET_Y;

	// ---- 大きさ：押した直後はポンと大きく、それ以外はゆっくり拡大縮小 ----
	float scale = 1.0f + IDLE_SCALE * std::sin(frame_ * IDLE_SPEED);
	if (popFrame_ < POP_FRAMES)
	{
		const float t = 1.0f - (float)popFrame_ / POP_FRAMES;
		scale = 1.0f + (POP_SCALE - 1.0f) * t * t;
	}
	const bool pressed = popFrame_ < BLUE_FRAMES;

	if (visible)
	{
		int prevBlend, prevParam;
		GetDrawBlendMode(&prevBlend, &prevParam);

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
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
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
		ButtonIcon::Draw(x, y, RADIUS * scale, true,
			pressed ? PRESS_COLOR : NORMAL_COLOR, pressed ? PRESS_TEXT : NORMAL_TEXT, FONT_SIZE_LABEL);

		// ---- 「連打!」 ----
		GameFont::DrawCenter((int)x, (int)(y + gaugeR + 6.0f), "連打!", 0xffffff, FONT_SIZE::SMALL);

		SetDrawBlendMode(prevBlend, prevParam);
	}

	// ---- 時間を進める ----
	if (popFrame_ < 1000) popFrame_++;
	for (int& age : ringAge_)
	{
		if (age < 1000) age++;
	}
}
