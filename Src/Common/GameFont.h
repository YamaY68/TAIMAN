#pragma once

// 画面に出す文字（タイトル・難易度選択・ポーズ）用のフォント
// デバッグ表示は DxLib の標準フォントのまま

enum class FONT_SIZE
{
	SMALL,		// 説明文
	MEDIUM,		// メニュー・PRESS SPACE
	LARGE,		// 難易度名・見出し
	MAX,
};

class GameFont
{
public:
	// DxLib_Init の後に呼ぶ／DxLib_End の前に呼ぶ
	static void Load(void);
	static void Release(void);

	static int GetHandle(FONT_SIZE size);
	static int GetWidth(const char* text, FONT_SIZE size);

	static void Draw(int x, int y, const char* text, unsigned int color, FONT_SIZE size);
	// x を文字の横の真ん中にして描く
	static void DrawCenter(int cx, int y, const char* text, unsigned int color, FONT_SIZE size);

private:
	static int handles_[static_cast<int>(FONT_SIZE::MAX)];
	static bool added_;
};
