#include "ButtonIcon.h"
#include<DxLib.h>
#include<cstring>
#include<map>

namespace
{
	constexpr int CHECK_PAD_MS = 500;		// コントローラーを調べ直す間隔（ミリ秒）

	const char* LABEL_FONT = "Arial";		// ボタンの文字のフォント（無ければ標準フォント）
	constexpr int LABEL_THICK = 7;			// ボタンの文字の太さ（0～9）

	// 大きさごとのフォント（DxLib_End でまとめて消えるので、ここでは消さない）
	std::map<int, int>& Fonts(void)
	{
		static std::map<int, int> fonts;
		return fonts;
	}

	int GetFont(int size)
	{
		auto& fonts = Fonts();
		auto it = fonts.find(size);
		if (it != fonts.end()) return it->second;
		const int handle = CreateFontToHandle(LABEL_FONT, size, LABEL_THICK, DX_FONTTYPE_ANTIALIASING_8X8);
		fonts[size] = handle;
		return handle;
	}
}

bool ButtonIcon::IsPadConnected(void)
{
	static int lastCheck = -CHECK_PAD_MS;
	static bool connected = false;
	const int now = GetNowCount();
	if (now - lastCheck >= CHECK_PAD_MS)
	{
		connected = GetJoypadNum() > 0;
		lastCheck = now;
	}
	return connected;
}

void ButtonIcon::Draw(float x, float y, float radius, bool isLight, unsigned int fill, unsigned int text, int fontSize)
{
	const char* label = nullptr;
	if (IsPadConnected())
	{
		// コントローラー：丸いボタン
		DrawCircleAA(x, y, radius, 32, fill, TRUE);
		label = isLight ? "X" : "A";
	}
	else
	{
		// キーボード：角丸の四角いキー
		const float corner = radius * 0.36f;
		DrawRoundRectAA(x - radius, y - radius, x + radius, y + radius, corner, corner, 8, fill, TRUE);
		label = isLight ? "J" : "H";
	}
	DrawLabel(x, y, label, text, fontSize);
}

void ButtonIcon::DrawLabel(float x, float y, const char* label, unsigned int color, int fontSize)
{
	const int len = static_cast<int>(std::strlen(label));
	const int font = GetFont(fontSize);
	if (font != -1)
	{
		const int w = GetDrawStringWidthToHandle(label, len, font);
		DrawStringToHandle((int)(x - w * 0.5f), (int)(y - fontSize * 0.5f), label, color, font);
	}
	else
	{
		const int w = GetDrawStringWidth(label, len);
		DrawString((int)(x - w * 0.5f), (int)(y - 8.0f), label, color);
	}
}
