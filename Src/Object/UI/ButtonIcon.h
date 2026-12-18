#pragma once

// 画面に出す攻撃ボタンの共通部品（コンボ表・ラッシュ表示で使う）
// コントローラーがつながっていれば丸いボタン（弱 X / 強 A）、なければ四角いキー（弱 J / 強 H）
namespace ButtonIcon
{
	// コントローラーがつながっているか（0.5 秒ごとに調べ直す）
	bool IsPadConnected(void);

	// ボタンを1つ描く（x, y は中心、radius は丸の半径＝四角の一辺の半分）
	void Draw(float x, float y, float radius, bool isLight, unsigned int fill, unsigned int text, int fontSize);

	// 文字を x, y を中心にして描く（ふちなしの字。大きさごとにフォントを作って使い回す）
	void DrawLabel(float x, float y, const char* label, unsigned int color, int fontSize);
}
