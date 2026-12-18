#include "ComboGuide.h"
#include<DxLib.h>
#include<cmath>
#include<cstring>
#include"ButtonIcon.h"

namespace
{
	constexpr int COMBO_NUM = 4;			// 弱・強の段数（列1～列4。列5 が Finish）

	// ---- 配置（ピクセル） ----
	constexpr float POS_X = 20.0f;			// 板の左上（HP バーの左端にそろえる）
	constexpr float POS_Y = 40.0f;			// 板の上の端（HP バー y=20・高さ 6 のすぐ下）
	// 表全体の大きさ（下の寸法すべてに掛ける）。板の横幅が HP バー（300）より小さくなるように 0.8
	constexpr float UI_SCALE = 0.8f;
	constexpr float PAD = 30.0f * UI_SCALE;			// 板の端から最初の丸の中心まで
	constexpr float STEP = 56.0f * UI_SCALE;		// 列の間隔
	constexpr float ROW_GAP = 50.0f * UI_SCALE;		// 上の段（弱）と下の段（強）の間隔
	constexpr float RADIUS = 14.0f * UI_SCALE;		// 丸の半径
	constexpr float FINISH_W = 84.0f * UI_SCALE;	// Finish の札の横幅
	constexpr float FINISH_H = 28.0f * UI_SCALE;	// Finish の札の高さ
	constexpr float TOP_PAD = 32.0f * UI_SCALE;		// 板の上の端から上の段の中心まで
	constexpr float RIGHT_PAD = 16.0f * UI_SCALE;	// Finish の右の余白
	constexpr float ARROW_GAP = 4.0f * UI_SCALE;	// 矢印と丸のすき間
	constexpr float ARROW_HEAD = 6.0f * UI_SCALE;	// 矢印の先の長さ
	constexpr float CORNER = 10.0f * UI_SCALE;		// 板の角の丸み
	// Finish の中心：列4 から STEP ぶん右で、札の左端が丸の左端と同じ位置に来るようにずらす
	constexpr float FINISH_SHIFT = FINISH_W * 0.5f - RADIUS;
	constexpr float PANEL_W = PAD + STEP * COMBO_NUM + FINISH_SHIFT + FINISH_W * 0.5f + RIGHT_PAD;	// 約272
	constexpr float PANEL_H = TOP_PAD * 2.0f + ROW_GAP;
	constexpr int PANEL_ALPHA = 150;		// 板の濃さ
	constexpr int LABEL_SIZE = 13;			// ボタンの文字の大きさ（16 × UI_SCALE）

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
		constexpr float HEAD = ARROW_HEAD;
		DrawLineAA(ex, ey, ex - ux * HEAD - uy * HEAD, ey - uy * HEAD + ux * HEAD, LINE_COLOR, 2.0f);
		DrawLineAA(ex, ey, ex - ux * HEAD + uy * HEAD, ey - uy * HEAD - ux * HEAD, LINE_COLOR, 2.0f);
	}
}

void ComboGuide::Draw(const char* stateName, bool inCombo)
{
	// ---- 一度出した攻撃を覚える（コンボが終わったら忘れる） ----
	const int now = FindActive(stateName);
	const bool isStart = (now == 0 || now == 10);		// 弱1・強1 は新しいコンボの始まり
	const bool alive = inCombo || now != -1;			// 攻撃中も続いている扱い
	if (!alive || (isStart && now != lastActive_)) visited_ = 0;
	visited_ |= ToBit(now);
	lastActive_ = now;

	const float left = POS_X;		// 左上の HP バーの下
	const float top = POS_Y;
	const float lightY = top + TOP_PAD;		// 上の段（弱）の中心
	const float heavyY = lightY + ROW_GAP;	// 下の段（強）の中心
	const float finishX = left + PAD + STEP * COMBO_NUM + FINISH_SHIFT;
	auto isOn = [this](int id) { return (visited_ & ToBit(id)) != 0u; };
	constexpr float GAP = RADIUS + ARROW_GAP;

	int prevBlend, prevParam;
	GetDrawBlendMode(&prevBlend, &prevParam);

	// ---- 半透明の黒い板 ----
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, PANEL_ALPHA);
	DrawRoundRectAA(left, top, left + PANEL_W, top + PANEL_H, CORNER, CORNER, 16, 0x000000, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// ---- 矢印：弱 → 次の弱（弱4 → Finish）、弱 → 次の列の強 ----
	for (int i = 0; i < COMBO_NUM; i++)
	{
		const float x = left + PAD + STEP * i;
		const bool toFinish = (i == COMBO_NUM - 1);
		if (toFinish) DrawArrow(x, lightY, finishX, lightY, GAP, FINISH_W * 0.5f + ARROW_GAP);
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

	ButtonIcon::Draw(x, y, RADIUS, isLight, fill, text, LABEL_SIZE);
}

void ComboGuide::DrawFinish(float x, float y, bool isActive) const
{
	const unsigned int fill = isActive ? ACTIVE_COLOR : NORMAL_COLOR;
	const unsigned int text = isActive ? ACTIVE_TEXT : NORMAL_TEXT;
	const float hw = FINISH_W * 0.5f, hh = FINISH_H * 0.5f;
	DrawRoundRectAA(x - hw, y - hh, x + hw, y + hh, hh, hh, 16, fill, TRUE);
	ButtonIcon::DrawLabel(x, y, "Finish", text, LABEL_SIZE);
}
