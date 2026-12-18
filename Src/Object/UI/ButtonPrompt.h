#pragma once

// プレイヤーの横（画面の真ん中の右）に出すボタン表示（ラッシュの連打・ブレイク攻撃で使う）
// ・押すたびにポンと大きくなり、一瞬青くなって、白い輪が広がる
// ・押していない間はゆっくり拡大縮小し、下に一言（「連打!」など）を出す
// ・ボタンを囲む輪のゲージで、時間切れまでの残りを見せる
class ButtonPrompt
{
public:
	// isLight：弱攻撃ボタンを出すなら true、強攻撃ボタンなら false（強のときは弱を押しても反応する）
	// caption：ボタンの下に出す一言
	ButtonPrompt(bool isLight, const char* caption);

	// remainRate：時間切れまでの残り（0～1）
	// enabled：false のときは薄く出して押しても反応しない（例：ブレイク中だが遠い）
	// caption：nullptr なら作ったときの一言、それ以外はこのフレームだけ差し替える
	void Draw(float remainRate, bool enabled = true, const char* caption = nullptr);
	// 出さないときに呼ぶ（次に出すときを最初の状態から始める）
	void Reset(void);

private:
	static constexpr int RING_NUM = 4;		// 同時に広がる輪の数

	bool isLight_;
	const char* caption_;
	int frame_ = 0;						// 拡大縮小用
	int popFrame_ = 1000;				// 押してからのフレーム
	int ringAge_[RING_NUM] = { 1000, 1000, 1000, 1000 };	// 広がる輪の経過フレーム
	int nextRing_ = 0;
};
