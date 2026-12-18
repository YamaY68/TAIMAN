#include "GameFont.h"
#include<DxLib.h>
#include<cstring>

int GameFont::handles_[static_cast<int>(FONT_SIZE::MAX)] = { -1, -1, -1 };
bool GameFont::added_ = false;

namespace
{
	// ttf を差し替えたらここの2つを変える（FONT_NAME はファイル名ではなくフォント名）
	const char* FONT_FILE = "Data/Font/YujiSyuku-Regular.ttf";
	const char* FONT_NAME = "Yuji Syuku";

	// 並びは FONT_SIZE と同じ順
	constexpr int SIZES[static_cast<int>(FONT_SIZE::MAX)] = { 20, 28, 48 };
	constexpr int THICK = 6;		// 太さ（0～9。ttf 側の太さが優先されることもある）
	constexpr int EDGE = 2;			// ふちの太さ
}

void GameFont::Load(void)
{
	// このゲームの中だけで使えるように登録する（Windows にはインストールしない）
	added_ = AddFontResourceExA(FONT_FILE, FR_PRIVATE, nullptr) > 0;

	for (int i = 0; i < static_cast<int>(FONT_SIZE::MAX); i++)
	{
		// 読めなかったときは標準フォントで同じ大きさのものを作る
		handles_[i] = CreateFontToHandle(added_ ? FONT_NAME : nullptr, SIZES[i], THICK,
			DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, EDGE);
	}
}

void GameFont::Release(void)
{
	for (int& h : handles_)
	{
		if (h != -1) DeleteFontToHandle(h);
		h = -1;
	}
	if (added_)
	{
		RemoveFontResourceExA(FONT_FILE, FR_PRIVATE, nullptr);
		added_ = false;
	}
}

int GameFont::GetHandle(FONT_SIZE size)
{
	return handles_[static_cast<int>(size)];
}

int GameFont::GetWidth(const char* text, FONT_SIZE size)
{
	const int h = GetHandle(size);
	const int len = static_cast<int>(strlen(text));
	return (h != -1) ? GetDrawStringWidthToHandle(text, len, h) : GetDrawStringWidth(text, len);
}

void GameFont::Draw(int x, int y, const char* text, unsigned int color, FONT_SIZE size)
{
	const int h = GetHandle(size);
	if (h != -1) DrawStringToHandle(x, y, text, color, h);
	else DrawString(x, y, text, color);
}

void GameFont::DrawCenter(int cx, int y, const char* text, unsigned int color, FONT_SIZE size)
{
	Draw(cx - GetWidth(text, size) / 2, y, text, color, size);
}
