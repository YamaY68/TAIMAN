#include "ComboGuide.h"
#include<DxLib.h>
#include<cmath>
#include<cstring>
#include"../../Application.h"

namespace
{
	constexpr int CHECK_PAD_FRAME = 30;		// コントローラーを調べる間隔（フレーム）

	constexpr int COMBO_NUM = 4;			// 弱・強の段数（列1～列4。列5 が Finish）

	// ---- 配置（ピクセル） ----
	constexpr float MARGIN = 20.0f;			// 画面の左の端からの距離（縦は画面の真ん中）
	constexpr float PAD = 30.0f;			// 板の端から最初の丸の中心まで
	constexpr float STEP = 56.0f;			// 列の間隔
	constexpr float ROW_GAP = 50.0f;		// 上の段（弱）と下の段（強）の間隔
	constexpr float RADIUS = 14.0f;			// 丸の半径（キーの四角は一辺 28）
	constexpr float FINISH_W = 84.0f;		// Finish の札の横幅
	constexpr float FINISH_H = 28.0f;		// Finish の札の高さ
	// Finish の中心：列4 から STEP ぶん右で、札の左端が丸の左端と同じ位置に来るようにずらす
	constexpr float FINISH_SHIFT = FINISH_W * 0.5f - RADIUS;
	constexpr float PANEL_W = PAD + STEP * COMBO_NUM + FINISH_SHIFT + FINISH_W * 0.5f + 16.0f;
	constexpr float PANEL_H = 32.0f * 2.0f + ROW_GAP;
	constexpr int PANEL_ALPHA = 150;		// 板の濃さ
	const char* LABEL_FONT = "Arial";		// ボタンの文字のフォント（無ければ標準フォント）
	constexpr int LABEL_SIZE = 16;			// ボタンの文字の大きさ
	constexpr int LABEL_THICK = 7;			// ボタンの文字の太さ（0～9）

	// ---- 色 ----
	constexpr unsigned int NORMAL_COLOR = 0xffffff;	// ふだん（白）
	constexpr unsigned int ACTIVE_COLOR = 0x2a7fff;	// 今出している攻撃（青）
	constexpr unsigned int NORMAL_TEXT = 0x202020;	// 白の上の文字
	constexpr unsigned int ACTIVE_TEXT = 0xffffff;	// 青の上の文字
	constexpr unsigned int LINE_COLOR = 0xffffff;

	// 攻撃の番号（FindActive の戻り値）を visited_ のビットにする
	unsigned int ToBit(int active)
	{
		if (active >= 0 && active < COMBO_NUM) return 1u << active;					// 弱
		if (active >= 10 && active < 10 + COMBO_NUM) return 1u << (COMBO_NUM + active - 10);	// 強
		if (active == 20) return 1u << (COMBO_NUM * 2);								// Finish
		return 0u;
	}

	// 今のステート名から青くする所を決める（MSVC の typeid 名は "class SwordsMan_LightAttack1" など）
	// 戻り値：弱は 0～3、強は 10～13、Finish は 20、なしは -1
	int FindActive(const char* name)
	{
		if (name == nullptr) return -1;
		const char* light[COMBO_NUM] = { "LightAttack1", "LightAttack2", "LightAttack3", "LightAttack4" };
		const char* heavy[COMBO_NUM] = { "HeavyAttack1", "HeavyAttack2", "HeavyAttack3", "HeavyAttack4" };
		for (int i = 0; i < COMBO_NUM; i++)
		{
			if (std::strstr(name, light[i])) return i;
			if (std::strstr(name, heavy[i])) return 10 + i;
		}
		if (std::strstr(name, "FinishAttack")) return 20;
		return -1;
	}

	// 矢印（線と先の2本）。始まりと終わりは丸の縁から gap 離す
	void DrawArrow(float x0, float y0, float x1, float y1, float gap0, float gap1)
	{
		const float dx = x1 - x0, dy = y1 - y0;
		const float len = std::sqrt(dx * dx + dy * dy);
		if (len <= gap0 + gap1) return;
		const float ux = dx / len, uy = dy / len;
		const float sx = x0 + ux * gap0, sy = y0 + uy * gap0;
		const float ex = x1 - ux * gap1, ey = y1 - uy * gap1;
		DrawLineAA(sx, sy, ex, ey, LINE_COLOR, 2.0f);
		constexpr float HEAD = 6.0f;
		DrawLineAA(ex, ey, ex - ux * HEAD - uy * HEAD, ey - uy * HEAD + ux * HEAD, LINE_COLOR, 2.0f);
		DrawLineAA(ex, ey, ex - ux * HEAD + uy * HEAD, ey - uy * HEAD - ux * HEAD, LINE_COLOR, 2.0f);
	}
}

ComboGuide::~ComboGuide(void)
{
	if (font_ != -1 && DxLib_IsInit()) DeleteFontToHandle(font_);
	font_ = -1;
}

void ComboGuide::DrawLabel(float x, float y, const char* text, unsigned int color) const
{
	if (font_ == -1)
	{
		font_ = CreateFontToHandle(LABEL_FONT, LABEL_SIZE, LABEL_THICK, DX_FONTTYPE_ANTIALIASING_8X8);
	}
	const int len = static_cast<int>(std::strlen(text));
	if (font_ != -1)
	{
		const int w = GetDrawStringWidthToHandle(text, len, font_);
		DrawStringToHandle((int)(x - w * 0.5f), (int)(y - LABEL_SIZE * 0.5f), text, color, font_);
	}
	else
	{
		const int w = GetDrawStringWidth(text, len);
		DrawString((int)(x - w * 0.5f), (int)(y - 8.0f), text, color);
	}
}

void ComboGuide::Draw(const char* stateName, bool inCombo)
{
	// ---- コントローラーがつながっているか（抜き差しに合わせて切り替える） ----
	if (--checkTimer_ <= 0)
	{
		usePad_ = GetJoypadNum() > 0;
		checkTimer_ = CHECK_PAD_FRAME;
	}

	// ---- 一度出した攻撃を覚える（コンボが終わったら忘れる） ----
	const int now = FindActive(stateName);
	const bool isStart = (now == 0 || now == 10);		// 弱1・強1 は新しいコンボの始まり
	const bool alive = inCombo || now != -1;			// 攻撃中も続いている扱い
	if (!alive || (isStart && now != lastActive_)) visited_ = 0;
	visited_ |= ToBit(now);
	lastActive_ = now;

	const float left = MARGIN;												// 画面の左
	const float top = ((float)Application::SCREEN_HEIGHT - PANEL_H) * 0.5f;	// 縦は真ん中
	const float lightY = top + 32.0f;		// 上の段（弱）の中心
	const float heavyY = lightY + ROW_GAP;	// 下の段（強）の中心
	const float finishX = left + PAD + STEP * COMBO_NUM + FINISH_SHIFT;
	auto isOn = [this](int id) { return (visited_ & ToBit(id)) != 0u; };
	constexpr float GAP = RADIUS + 4.0f;

	int prevBlend, prevParam;
	GetDrawBlendMode(&prevBlend, &prevParam);

	// ---- 半透明の黒い板 ----
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, PANEL_ALPHA);
	DrawRoundRectAA(left, top, left + PANEL_W, top + PANEL_H, 10.0f, 10.0f, 16, 0x000000, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// ---- 矢印：弱 → 次の弱（弱4 → Finish）、弱 → 次の列の強 ----
	for (int i = 0; i < COMBO_NUM; i++)
	{
		const float x = left + PAD + STEP * i;
		const bool toFinish = (i == COMBO_NUM - 1);
		if (toFinish) DrawArrow(x, lightY, finishX, lightY, GAP, FINISH_W * 0.5f + 4.0f);
		else          DrawArrow(x, lightY, x + STEP, lightY, GAP, GAP);
		if (!toFinish)
		{
			DrawArrow(x, lightY, x + STEP, heavyY, GAP, GAP);
		}
	}

	// ---- 列1～列4：上に弱、下に強 ----
	for (int i = 0; i < COMBO_NUM; i++)
	{
		const float x = left + PAD + STEP * i;
		DrawButton(x, lightY, true, isOn(i));
		DrawButton(x, heavyY, false, isOn(10 + i));
	}

	// ---- 列5：Finish ----
	DrawFinish(finishX, lightY, isOn(20));

	SetDrawBlendMode(prevBlend, prevParam);
}

void ComboGuide::DrawButton(float x, float y, bool isLight, bool isActive) const
{
	const unsigned int fill = isActive ? ACTIVE_COLOR : NORMAL_COLOR;
	const unsigned int text = isActive ? ACTIVE_TEXT : NORMAL_TEXT;

	const char* label = nullptr;
	if (usePad_)
	{
		// コントローラー：丸いボタン
		DrawCircleAA(x, y, RADIUS, 32, fill, TRUE);
		label = isLight ? "X" : "A";
	}
	else
	{
		// キーボード：角丸の四角いキー
		DrawRoundRectAA(x - RADIUS, y - RADIUS, x + RADIUS, y + RADIUS, 5.0f, 5.0f, 8, fill, TRUE);
		label = isLight ? "J" : "H";
	}

	DrawLabel(x, y, label, text);
}

void ComboGuide::DrawFinish(float x, float y, bool isActive) const
{
	const unsigned int fill = isActive ? ACTIVE_COLOR : NORMAL_COLOR;
	const unsigned int text = isActive ? ACTIVE_TEXT : NORMAL_TEXT;
	const float hw = FINISH_W * 0.5f, hh = FINISH_H * 0.5f;
	DrawRoundRectAA(x - hw, y - hh, x + hw, y + hh, hh, hh, 16, fill, TRUE);
	DrawLabel(x, y, "Finish", text);
}
